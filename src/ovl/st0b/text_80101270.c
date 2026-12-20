/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "bearing.h"
#include "stgreq_ids.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Stg_init_script_pair_cursor_b(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor_c(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor_d(void *, StgTabRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void St0b_free_multi_part_actor_and_child(StgRec *arg0);
void Scene_advance_script_record(void);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
u8 *Scene_spawn_record(u8 *arg0);
extern u8 St0b_boat_arrival_second_spawn_record[];
extern u8 St0b_pool_20_handler_rows[];
extern u8 St0b_pool_40_handler_rows[];
extern u8 St0b_pool_60_handlers[];
extern u8 St0b_effect_kind_handlers[];
extern u8 St0b_pool_C0_handlers[];
extern u8 St0b_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
void St0b_reset_spawn_tracking_and_entry_word(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St0b_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
s32 Sce_flag_test(u32 arg0);
void St0b_step_lake_flag_transition(StgRec *arg0);
void St0b_step_lake_flag_1D_transition(StgRec *arg0);
void Scene_spawn_list(void *);
extern u8 St0b_entry_2_spawn_list[];
void St0b_spawn_list_set_FF_97D4_2(StgRec *arg0);
extern u32 St0b_lake_entry_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
s32 Cd_is_busy(void);
void Pool_apply_flags(s32 a, s32 b);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *arg0);
extern u8 D_800A395C;
extern s16 Fade_timer;
void St0b_load_lake_stage_request_placed(s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void St0b_step_lake_stage_reload_request(StgRec *arg0);
void Stg_draw_color_overlay_a(u8 r, u8 g, u8 b, u16 t);
extern u8 St0b_scene_overlay_level;
void St0b_step_scene_overlay_fade(StgHdlRec *h);
void St0b_cue_mode_2_then_clear_f0D_at_28_32(StgHdlRec *h);
void Pool_defer_class40_free(u8 *arg0);
void St0b_cue_release_actors_and_reload_stage(StgHdlRec *h);
extern u8 St0b_lake_entry_scene_cue_spawn_records[];
void St0b_cue_spawn_five_entries(StgHdlRec *h);
extern u8 St0b_lake_entry_scene_spawn_records[];
void St0b_cue_release_five_and_spawn_three_actors(StgHdlRec *h);
void St0b_cue_clear_f0D_at_0A(StgHdlRec *h);
void St0b_cue_set_two_actor_modes(StgHdlRec *h);
void St0b_cue_child_mode_5(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u32 St0b_boat_arrival_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
extern u8 St0b_boat_arrival_scene_spawn_records[];
extern u32 D_800BC7F0;
extern u8 St0b_boat_arrival_scene_camera_commands[];
extern u8 St0b_boat_arrival_scene_after_load_camera_commands[];
extern u8 St0b_boat_arrival_scene_cues[];
extern u8 St0b_boat_arrival_scene_after_load_cues[];
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Scene_reset_script_counters(void);
void Fade_start_task(u32);
void Cd_enqueue_4_id(u32);
void St0b_load_lake_stage_request(s8 arg0);
s32 Actor_end_check(u8 *);

/* Switch on f05, one step per call. Case 0 calls Pool_apply_flags(0x7E, 0x80) and Camera_init_scene_motion(0, 0,
 * 0), sets state to 0x80, clears the word at +0x0C, points D_800BC7F0 and fA4 at St0b_boat_arrival_scene_camera_commands and
 * St0b_boat_arrival_scene_cues, calls St0b_load_lake_stage_request(4) and Cd_enqueue_6(0x7F). Case 1 waits for
 * Actor_end_check(player) to be nonzero, then sets the player kind to 3, f09 to 0, clears mask 0x03
 * of its f00 and sets mask 0x10 of fBD. Case 2 increments the player f09. Case 3 waits for
 * Cd_is_busy() to be 0, calls Scene_spawn_record on three entries of St0b_boat_arrival_scene_spawn_records (+0, +0x14, +0x28) and
 * Cd_enqueue_4_id(0x2000000C). Case 4 waits for Cd_is_reading() to be nonzero, calls
 * Fade_start_task(2) and Scene_reset_script_counters() and re-points D_800BC7F0 and fA4 at St0b_boat_arrival_scene_after_load_camera_commands and
 * St0b_boat_arrival_scene_after_load_cues. Cases 0 to 4 end by incrementing f05. Case 5 waits for Fade_timer to be 0, then
 * clears f05, f06 and f07, masks state with 1 and increments f04. After the switch it sets mask
 * 0x01 of state when Scene_check_skip_request() is nonzero and calls Camera_step_scene_script and Scene_step_script_record. */
void St0b_step_lake_scene_intro(StgRec *r) {
    PL_WORK *pl;

    pl = (PL_WORK *)Player_work;
    switch (r->f05) {
    case 0:
        Pool_apply_flags(0x7E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        r->state = 0x80;
        STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
        D_800BC7F0 = PS1_A(St0b_boat_arrival_scene_camera_commands);
        ((StgHdlRec *)r)->script_record = PS1_A(St0b_boat_arrival_scene_cues); /* PS1-layout */
        St0b_load_lake_stage_request(4);
        Cd_enqueue_6(0x7F);
        r->f05++;
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3; /* PS1-layout */
            pl->f09 = 0;
            pl->f00 &= 0xFC;
            pl->fBD |= 0x10;
            r->f05++;
        }
        break;
    case 2:
        pl->f09++;
        r->f05++;
        break;
    case 3:
        if (Cd_is_busy() == 0) {
            Scene_spawn_record(St0b_boat_arrival_scene_spawn_records);
            Scene_spawn_record(St0b_boat_arrival_scene_spawn_records + 0x14);
            Scene_spawn_record(St0b_boat_arrival_scene_spawn_records + 0x28);
            Cd_enqueue_4_id(0x2000000C);
            r->f05++;
        }
        break;
    case 4:
        if (Cd_is_reading() != 0) {
            Fade_start_task(2);
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St0b_boat_arrival_scene_after_load_camera_commands);
            ((StgHdlRec *)r)->script_record = PS1_A(St0b_boat_arrival_scene_after_load_cues); /* PS1-layout */
            r->f05++;
        }
        break;
    case 5:
        if (Fade_timer == 0) {
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->state &= 1;
            r->f04++;
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        r->state |= 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}


/* When f08 is 0xFF it calls Fade_start_task(0xA), clears f05 and increments f04. Otherwise it calls
 * the handler at index 1 of the table whose address fA4 holds, then, when (f08 is not 2 and
 * Scene_check_skip_request() is nonzero) or state is 1, calls Fade_start_task(8), clears f05 and increments
 * f04. Both paths end with Camera_step_scene_script and Scene_step_script_record. */
void St0b_step_skippable_boat_arrival_scene(StgRec *r) {
    if (r->f08 == 0xFF) {
        Fade_start_task(0xA);
        r->f05 = 0;
        r->f04 = r->f04 + 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])((StgHdlRec *)r);
        if ((r->f08 != 2 && Scene_check_skip_request() != 0) || r->state == 1) {
            Fade_start_task(8);
            r->f05 = 0;
            r->f04 = r->f04 + 1;
        }
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

void Game_advance_pending_chapter(void);
extern u8 D_800C1B93[]; /* flag byte in Game_work */

/* Finish the Lake Jyun boat arrival once the fade/loading flag Fade_timer clears.
 * Stop the CD, load the next records, then send the player to
 * Lake Jyun entry 2 and advance the pending chapter. */
void St0b_finish_lake_boat_arrival(StgRec *scene) {
    PL_WORK *player;

    if (Fade_timer == 0) {
        switch (scene->f05) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            Pool_apply_flags(0x7E, 0x80);
            scene->f05 = scene->f05 + 1;
            break;
        case 1:
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Actor_work_clear(Player_work);
            scene->f05 = scene->f05 + 1;
            break;
        case 2:
            /* the two stores of 2 come first in the source: cc1 then loads the constant first, as the original does */
            D_800C356C = 2;
            Stage_request_entry = 2;
            Stage_request_stage = 0xB;
            D_800C3560 = -0x200;
            D_800C3562 = -0x101;
            D_800C3564 = -0x300;
            D_800C356A = 0x800;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            ((PL_WORK *)Player_work)->carry = 0;
            D_800C1B93[0] = 0;
            player = (PL_WORK *)Player_work;
            player->f00 |= 3;
            Game_advance_pending_chapter();
            scene->f00 = 0;
            break;
        }
    }
    if (scene->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}

extern s32 D_800BC7D4;
extern s16 St0b_flash_cue_camera_y_offsets[4];
void Stg_draw_color_overlay_b(u8 r, u8 g, u8 b, u16 t);

/* Switch on f10. At 0x1E it clears f0D of the records at f24, f28 and the word at +0x3C, and
 * increments f06. At 0x23, 0x3A and 0x3E it increments f07; at 0x37, 0x3B and 0x3F it clears f07.
 * While f06 is nonzero it sets D_800BC7D4 to the halfword of St0b_flash_cue_camera_y_offsets indexed by the low two
 * bits of the scratchpad halfword at +2, shifted left 16. While f07 is nonzero it calls
 * Stg_draw_color_overlay_b(0x80, 0x80, 0x80, 2). */
void St0b_step_scene_cue_color_flash(StgHdlRec *h) {
    switch (((StgRec *)h)->f10) {
    case 0x1E:
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 0;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
        /* PS1-layout: f38 is a position (StgPos, 8 bytes); the word at 0x3C is the address of an object */
        PS1_P(StgRec, *(u32 *)&((StgRec *)h)->f38.z)->f0D = 0;
        ((StgRec *)h)->f06++;
        break;
    case 0x23:
    case 0x3A:
    case 0x3E:
        ((StgRec *)h)->f07++;
        break;
    case 0x37:
    case 0x3B:
    case 0x3F:
        ((StgRec *)h)->f07 = 0;
        break;
    }
    if (((StgRec *)h)->f06) {
        D_800BC7D4 = St0b_flash_cue_camera_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
    }
    if (((StgRec *)h)->f07) {
        Stg_draw_color_overlay_b(0x80, 0x80, 0x80, 2);
    }
}

extern s16 St0b_jitter_cue_camera_y_offsets[4];

/* Switch on f10: at 0 clears f06 and D_800BC7D4 and sets the record at f24 to f09 = 2, state 0, f0D 0; at 0xB4 counts f06
 * up; at 0xFA clears f06 and D_800BC7D4. While f06 is set, D_800BC7D4 gets a halfword from the table St0b_jitter_cue_camera_y_offsets, indexed by the
 * low two bits of the scratchpad halfword at +2, shifted left 16. */
/* FAKEMATCH(F1, edited body): isolate the enable reset before loading the child address. */
void St0b_step_cued_jitter(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *e;

    switch (rec->f10) {
    case 0:
        do { rec->f06 = 0; } while (0);
        D_800BC7D4 = 0;
        e = PS1_P(StgRec, rec->f24);
        e->f09 = 2;
        e->state = 0;
        e->f0D = 0;
        break;
    case 0xB4:
        rec->f06++;
        break;
    case 0xFA:
        rec->f06 = 0;
        D_800BC7D4 = 0;
        break;
    }
    if (rec->f06) {
        D_800BC7D4 = (u32)(s32)St0b_jitter_cue_camera_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
    }
}

/* When f10 is 0, sets f09 to 2, state to 0 and f0D to 0 in the record whose address f28 holds. */
void St0b_cue_set_actor_mode_2(StgHdlRec *h) {
    StgRec *child;
    StgRec *rec = (StgRec *)h;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f28);
        child->f09 = 2;
        child->state = 0;
        child->f0D = 0;
    }
}

/* When f10 is 0, sets f09 to 2, state to 0 and f0D to 0 in the record whose address the word at
 * +0x3C holds. */
void St0b_step_cue_set_child_mode_2(StgHdlRec *h) {
    StgRec *child;
    StgRec *rec = (StgRec *)h;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, *(u32 *)&rec->f38.z); /* PS1-layout */
        child->f09 = 2;
        child->state = 0;
        child->f0D = 0;
    }
}

/* When f10 is 0, sets f09 to 3, state to 0 and f0D to 0 in the record whose address f24 holds. */
void St0b_cue_set_actor_mode_3(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 3;
        child->state = 0;
        child->f0D = 0;
    }
}

/* When f10 is 0, sets f09 to 4, state to 0 and f0D to 0 in the record whose address f24 holds. */
void St0b_cue_set_actor_mode_4(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 4;
        child->state = 0;
        child->f0D = 0;
    }
}

void Stg_spawn_lake_scene_effects(StgRec *);
extern u8 St0b_boat_arrival_fourth_spawn_record[];

/* When f10 is 0 it calls Pool_defer_class40_free on the records at f24 and f28, Pool_defer_class20_free on the record
 * at the word at +0x3C and Scene_spawn_record(St0b_boat_arrival_fourth_spawn_record), sets f09 of the f24 record to 2 and calls
 * St0b_load_lake_stage_request(5). When f10 is 0x46 it calls Fade_start_task(0xE). It always ends with
 * Stg_spawn_lake_scene_effects(record). */
void St0b_cue_release_actors_request_stage0b_entry5(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, ((StgRec *)h)->f24));
        Pool_defer_class40_free(PS1_P(u8, ((StgRec *)h)->f28));
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.z)); /* PS1-layout */
        Scene_spawn_record(St0b_boat_arrival_fourth_spawn_record);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 2;
        St0b_load_lake_stage_request(5);
    }
    if (((StgRec *)h)->f10 == 0x46) {
        Fade_start_task(0xE);
    }
    Stg_spawn_lake_scene_effects((StgRec *)h);
}

extern u8 St0b_boat_arrival_third_spawn_record[];
extern u8 St0b_boat_arrival_disc_transition_spawn_records[4 * 0x14];
void Pool_defer_class60_free(u8 *rec);

/* Waits for the disc queue, issues request 0x20000010 and waits for its completion. Dispatches
 * the timed scene commands and cleans up the linked records before handing off. */
void Stg_step_lake_disc_transition(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    s32 i;

    switch (r->f05) {
    case 0:
        if (Fade_timer == 0) {
            Cd_enqueue_2(0, 1, 0);
            Pool_defer_class40_free(PS1_P(u8, r->f24));
            Pool_apply_flags(0x7E, 0x80);
            r->state = 0x80;
            Fade_start_task(7);
            Cd_enqueue_6(0x80);
            r->f05++;
        }
        break;
    case 1:
        if ((Cd_is_busy() == 0) && (Fade_timer == 0)) {
            Cd_enqueue_4_id(0x20000010);
            r->f10 = 0;
            r->f05++;
        }
        break;
    case 2:
        if (Cd_is_reading() != 0) {
            if (r->f10 == 0x14) {
                for (i = 0; i < 4; i++) {
                    Scene_spawn_record(St0b_boat_arrival_disc_transition_spawn_records + i * 0x14);
                }
                Scene_spawn_record(St0b_boat_arrival_third_spawn_record);
                Scene_spawn_record(St0b_boat_arrival_third_spawn_record + 0x8C);
                r->state &= 1;
                r->f05++;
            }
        } else {
            r->f10 = 0;
        }
        break;
    case 3:
        if (r->f10 == 0x1F4) {
            r->f05 = 0;
            Scene_advance_script_record();
            for (i = 0; i < 4; i++) {
                Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)r + 0x24 + i * 4))); /* PS1-layout */
            }
            Pool_defer_class20_free(PS1_P(u8, *(u32 *)&r->f38.z)); /* PS1-layout */
            Pool_defer_class60_free(PS1_P(u8, *(u32 *)&r->f38.x)); /* PS1-layout */
            Scene_spawn_record(St0b_boat_arrival_scene_spawn_records);
            St0b_load_lake_stage_request(1);
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        r->state |= 1;
    }
}

/* Switch on f10. At 0x96 it clears f0D of the record at f24; at 0xB4 it calls
 * Scene_spawn_record(St0b_boat_arrival_second_spawn_record). */
void St0b_cue_actor_and_spawn(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    switch (rec->f10) {
    case 0x96:
        PS1_P(StgRec, rec->f24)->f0D = 0;
        return;
    case 0xB4:
        Scene_spawn_record(St0b_boat_arrival_second_spawn_record);
        return;
    }
}

/* When f10 is 0, increments f0D of the record whose address f24 holds. */
void St0b_cue_increment_actor_f0D(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f0D = child->f0D + 1;
    }
}

/* When f10 is 0, calls Pool_defer_class40_free on the records at f24 and f28, Scene_spawn_record on St0b_boat_arrival_third_spawn_record +
 * 0x28, St0b_boat_arrival_third_spawn_record and St0b_boat_arrival_third_spawn_record + 0x8C, then St0b_load_lake_stage_request(5). */
void St0b_step_cue_swap_actors(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, ((StgRec *)h)->f24));
        Pool_defer_class40_free(PS1_P(u8, ((StgRec *)h)->f28));
        Scene_spawn_record(St0b_boat_arrival_third_spawn_record + 0x28);
        Scene_spawn_record(St0b_boat_arrival_third_spawn_record);
        Scene_spawn_record(St0b_boat_arrival_third_spawn_record + 0x8C);
        St0b_load_lake_stage_request(5);
    }
}


/* When f10 is 0, calls Pool_defer_class20_free on the record at the word at +0x3C, Pool_defer_class60_free on the
 * record at +0x38, Pool_defer_class20_free on the f24 record, Scene_spawn_record on St0b_boat_arrival_scene_spawn_records and St0b_boat_arrival_scene_spawn_records +
 * 0x14, then St0b_load_lake_stage_request(1). */
void St0b_cue_release_actors_request_stage0b_entry1(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.z)); /* PS1-layout */
        Pool_defer_class60_free(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.x)); /* PS1-layout */
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f24));
        Scene_spawn_record(St0b_boat_arrival_scene_spawn_records);
        Scene_spawn_record(St0b_boat_arrival_scene_spawn_records + 0x14);
        St0b_load_lake_stage_request(1);
    }
}

/* When f10 is 0, sets f09 of the f24 record to 7 and increments its f0D. When f10 is 0x1E, clears
 * f0D of the f28 record. */
void St0b_cue_set_actor_mode_7_clear_second_f0D(StgHdlRec *h) {
    StgRec *child;

    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 7;
        child = PS1_P(StgRec, ((StgRec *)h)->f24);
        child->f0D = child->f0D + 1;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
    }
}


/* When f10 is 0, calls Pool_defer_class40_free on the records at f24 and f28, Scene_spawn_record on St0b_boat_arrival_third_spawn_record
 * and St0b_boat_arrival_third_spawn_record + 0x8C and on five entries starting at St0b_boat_arrival_third_spawn_record + 0x28 in steps of 0x14, then
 * St0b_load_lake_stage_request(5). */
void St0b_cue_swap_actors_spawn_seven_request_entry5(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    s32 i;
    u8 *base;
    u8 *p;

    if (rec->f10 == 0) {
        i = 0;
        Pool_defer_class40_free(PS1_P(u8, rec->f24));
        base = St0b_boat_arrival_third_spawn_record;
        Pool_defer_class40_free(PS1_P(u8, rec->f28));
        p = base + 0x28;
        Scene_spawn_record(base);
        Scene_spawn_record(base + 0x8C);
        do {
            Scene_spawn_record(p);
            i++;
            p += 0x14;
        } while (i < 5);
        St0b_load_lake_stage_request(5);
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Fills the stage request (Stg_req at Stage_request) for a return to Lake Jyun: mode -1 (as St19_load_stage_request writes
 * it), stage 0xB, the given entry, zero destination, angle and b15, and branch bytes b18/b19 = 0xFF. The lake scene
 * callbacks in this file pass entries 1, 4 and 5. */
void St0b_load_lake_stage_request(s8 entry) {
    Stage_request_stage = 0xB;
    D_800C356C = -1;
    Stage_request_entry = entry;
    D_800C356D = 0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
/* main's Scene_draw_color_overlay is the same code (st0b's other copy is Stg_draw_color_overlay_a).
 * Takes the next primitive slot from the pointer at scratchpad +0x70, makes it a full-screen
 * (0x140 by 0xF0 at 0, 0) TILE coloured r, g, b with the mask 0x02 set in its code byte, then
 * makes a DR_MODE packet from (t << 5) | 0xF in the 0x28 bytes after it, and links both into the
 * ordering table of D_80098934[0] with addPrim. */
void Stg_draw_color_overlay_b(u8 r, u8 g, u8 b, u16 t) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile = PS1_P(TILE, *prim_ptr);
    DR_MODE *dm; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u32 *ot;
    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->y0 = 0;
    tile->x0 = 0;
    tile->w = 0x140;
    tile->h = 0xF0;
    tile->r0 = r;
    tile->g0 = g;
    tile->b0 = b;
    setcode(tile, getcode(tile) | 2);
    dm = PS1_P(DR_MODE, *prim_ptr + 0x28);
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, ((u32)t << 5) | 0xF, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, dm);
}

extern SVECTOR St0b_lake_scene_effect_positions[]; /* 8-byte entries (x, y, z, pad) */

/* Spawns effects (Pool_take_small_effect) by f10. One set of values places an effect near the St0b_lake_scene_effect_positions
 * point f10 / 20 - 1 (x and y jittered by rand()); those values and a second set also place one
 * whose x, y and z each come from a separate rand() & 7 row of the local table tab. */
void Stg_spawn_lake_scene_effects(StgRec *rec) {
    u16 tab[8][4] = {
        { -0xB8, -0x64, -0x1F4, 0x0 },
        { 0x64, -0x2BC, 0xC8, 0x0 },
        { 0xDC, -0x78, -0xA, 0x0 },
        { -0xB4, -0xC8, 0xFA, 0x0 },
        { 0x82, -0x96, -0x12C, 0x0 },
        { -0xDC, -0x1A4, -0xDC, 0x0 },
        { -0xC8, -0x190, -0x12C, 0x0 },
        { -0x29, -0x320, 0x78, 0x0 },
    };
    StgFx *fx;

    switch (rec->f10) {
    case 0x14:
    case 0x1C:
    case 0x24:
    case 0x28:
    case 0x30:
    case 0x38:
    case 0x3C:
    case 0x44:
    case 0x4C:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x41;
            *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
            fx->f0C = 0;
            fx->f0D = 3;
            fx->pos.x = St0b_lake_scene_effect_positions[rec->f10 / 20 - 1].vx + (rand() & 0x1F);
            fx->pos.y = St0b_lake_scene_effect_positions[rec->f10 / 20 - 1].vy + (rand() & 0x1F);
            fx->pos.z = St0b_lake_scene_effect_positions[rec->f10 / 20 - 1].vz - 0x1F;
        }
        /* fallthrough */
    case 0xA:
    case 0x1E:
    case 0x34:
    case 0x46:
    case 0x50:
    case 0x58:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
            fx->f3 = 0x40;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->pos.x = tab[rand() & 7][0];
            fx->pos.y = tab[rand() & 7][1];
            fx->pos.z = tab[rand() & 7][2];
        }
        break;
    }
}

extern u32 St0b_boat_shop_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St0b_boat_shop_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_c(StgRec *obj) {
    PS1_FN(StgFn, St0b_boat_shop_scene_phases[obj->f04])(obj);
}

extern u8 D_800B51B9;
extern s16 St0b_boat_shop_scene_actor_offset;
extern u8 St0b_boat_shop_scene_spawn_record[];
extern u8 St0b_boat_shop_scene_after_fade_camera_commands[];
extern u8 St0b_boat_shop_scene_after_fade_cues[];
extern u8 St0b_boat_shop_scene_camera_commands[];
extern u8 St0b_boat_shop_scene_cues[];

/* Switch on f05. Case 0 waits for Actor_end_check(player) to be nonzero, then sets the player kind
 * to 3, f09 to 0, clears mask 0x02 of its f00, increments f05 and sets St0b_boat_shop_scene_actor_offset to 0x190. Case 1
 * calls Pool_apply_flags(0x56, 0x80), Scene_spawn_record(St0b_boat_shop_scene_spawn_record) (clearing mask 0x20 of byte 6 of the
 * result) and Cd_enqueue_4_id(0x20010008), then increments f05. Case 2 calls Camera_init_scene_motion(0, 0,
 * 0), clears the word at +0x0C, points D_800BC7F0 and fA4 at St0b_boat_shop_scene_camera_commands and St0b_boat_shop_scene_cues, calls
 * Fade_start_task(2), Camera_step_scene_script and Scene_step_script_record, increments f05 and runs on into case 3. Case
 * 3 calls Camera_step_scene_script and Scene_step_script_record and, when Fade_timer is 0, points D_800BC7F0 and fA4 at
 * St0b_boat_shop_scene_after_fade_camera_commands and St0b_boat_shop_scene_after_fade_cues, clears f05, f06 and f07 and increments f04. */
void St0b_step_entry_scene_table_switch(StgRec *r) {
    PL_WORK *pl;
    u8 *obj;

    pl = (PL_WORK *)Player_work;
    switch (r->f05) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 &= 0xFD;
            r->f05++;
            St0b_boat_shop_scene_actor_offset = 0x190;
        }
        break;
    case 1:
        Pool_apply_flags(0x56, 0x80);
        obj = Scene_spawn_record(St0b_boat_shop_scene_spawn_record);
        ((StgRec *)obj)->f06 &= 0xDF;
        Cd_enqueue_4_id(0x20010008);
        r->f05++;
        break;
    case 2:
        Camera_init_scene_motion(0, 0, 0);
        STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
        D_800BC7F0 = PS1_A(St0b_boat_shop_scene_camera_commands);
        ((StgHdlRec *)r)->script_record = PS1_A(St0b_boat_shop_scene_cues); /* PS1-layout */
        Fade_start_task(2);
        Camera_step_scene_script();
        Scene_step_script_record();
        r->f05++;
        /* fallthrough */
    case 3:
        Camera_step_scene_script();
        Scene_step_script_record();
        if (Fade_timer == 0) {
            D_800BC7F0 = PS1_A(St0b_boat_shop_scene_after_fade_camera_commands);
            ((StgHdlRec *)r)->script_record = PS1_A(St0b_boat_shop_scene_after_fade_cues); /* PS1-layout */
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->f04++;
        }
        break;
    }
}

/* When f08 is not 0xFF, calls the handler at index 1 of the table whose address fA4 holds; then,
 * when Scene_check_skip_request() is nonzero and mask 0x80 of state is clear, sets mask 0x01 of state, calls
 * Fade_start_task(0xA), clears f05 and increments f04. When f08 is 0xFF it clears f05 and adds 2 to
 * f04. Both paths end with Camera_step_scene_script and Scene_step_script_record. */
void St0b_scene_step_until_choice(StgRec *r) {
    if (r->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])((StgHdlRec *)r);
        if (Scene_check_skip_request() != 0 && !(r->state & 0x80)) {
            r->state = r->state | 1;
            Fade_start_task(0xA);
            r->f05 = 0;
            r->f04 = r->f04 + 1;
        }
    } else {
        r->f05 = 0;
        r->f04 = r->f04 + 2;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}


/* When f08 is not 0xFF, calls the handler at index 1 of the table whose address fA4 holds. When
 * Fade_timer is 0, increments the byte at +4. Always ends with Camera_step_scene_script and Scene_step_script_record. */
void Stg_scene_run_until_fade_done(StgRec *h) {
    if (((StgHdlRec *)h)->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)h)->script_record)[1])((StgHdlRec *)h);
    }
    if (Fade_timer == 0) {
        ((StgHdlRec *)h)->state = ((StgHdlRec *)h)->state + 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* Finish the scene after the CD cue and restore player control.
 * Request st0d entry 2 and retire the scene controller. */
void St0b_finish_scene_and_request_boat_shop(StgRec *scene) {
    PL_WORK *player;

    switch (scene->f05) {
    case 0:
        scene->f05 = scene->f05 + 1;
        return;
    case 1:
        if (Fade_timer == 0) {
            Pool_apply_flags(0x56, 0x80);
            if (scene->state & 1) {
                Fog_first_setup();
            }
            Scene_advance_script_record();
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            Cd_enqueue_2(0, 1, 0);
            scene->f05 = scene->f05 + 1;
            return;
        }
        return;
    case 2:
        /* the store of 2 comes first in the source: cc1 then loads the constant first, as the original does */
        D_800C356C = 2;
        Stage_request_stage = 0xD;
        D_800C3560 = 0x708;
        D_800C3562 = -0x81;
        Stage_request_entry = 0;
        D_800C3564 = -0x28;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        ((PL_WORK *)Player_work)->carry = 0;
        D_800C1B93[0] = 0;
        player = (PL_WORK *)Player_work;
        player->f00 |= 3;
        Sce_flag_clear(0x1F);
        scene->f00 = 0;
        break;
    }
}

/* Calls Scene_advance_script_record. */
void St0b_advance_scene_script_record_26E4(StgHdlRec *handler) {
    Scene_advance_script_record();
}


/* Ramps the scene offset down while waiting for the time cue, then
 * ramps it back up. Applies the offset in the linked actor heading. */
void St0b_step_scene_offset_ramp(StgHdlRec *handler) {
    StgRec *scene = (StgRec *)handler;
    s32 offset[4];
    StgPosArr delta;
    StgRec *actor;

    actor = PS1_P(StgRec, scene->f24);
    switch (scene->f06) {
    case 0:
        if (St0b_boat_shop_scene_actor_offset < 0xC9) {
            if (scene->f10 >= 0x74) {
                scene->f06 = scene->f06 + 1;
            }
        } else {
            St0b_boat_shop_scene_actor_offset = St0b_boat_shop_scene_actor_offset - 8;
        }
        break;
    case 1:
        if (St0b_boat_shop_scene_actor_offset < 0x3C0) {
            St0b_boat_shop_scene_actor_offset = St0b_boat_shop_scene_actor_offset + 0x10;
        }
        break;
    }
    Offset_rotate_y(offset, actor->f56, St0b_boat_shop_scene_actor_offset, 0, 0);
    Math_round_fixed_to_s16(offset, delta.values);
    actor->pos.x = actor->pos.x + delta.point.x;
    actor->pos.z = actor->pos.z + delta.point.z;
}

/* Maintains the offset while advancing through scene cues. The
 * last phase waits for the cue gate before advancing the script. */
void St0b_step_scene_offset_with_cues(StgHdlRec *handler) {
    s32 offset[4];
    StgPosArr delta;
    StgRec *actor;

    actor = PS1_P(StgRec, ((StgRec *)handler)->f24);
    switch (((StgRec *)handler)->f06) {
    case 0:
    case 1:
        ((StgRec *)handler)->f06 = ((StgRec *)handler)->f06 + 1;
        break;
    case 2:
        Fade_start_task(0xA);
        ((StgRec *)handler)->f06 = ((StgRec *)handler)->f06 + 1;
        break;
    case 3:
        if (Fade_timer == 0) {
            Scene_advance_script_record();
        }
        break;
    }
    Offset_rotate_y(offset, actor->f56, St0b_boat_shop_scene_actor_offset, 0, 0);
    Math_round_fixed_to_s16(offset, delta.values);
    actor->pos.x = actor->pos.x + delta.point.x;
    actor->pos.z = actor->pos.z + delta.point.z;
}

void Actor_anim_tick_b(void *rec);
void Stg_step_model_row_halfword_script_pair_rows_10_12(void *, void *);
extern u32 St0b_variant_script_actor_mode_handlers[];

/* Per-frame update of the variant script actor (state table St0b_variant_script_actor_mode_handlers, entry 0 St0b_init_variant_script_actor); St0b_pool_40_kind_09_subhandlers +0x20. */
/* Calls the handler St0b_variant_script_actor_mode_handlers[f09] with the record, calls Actor_anim_tick_b on it when f0D is 0, then
 * calls Stg_step_model_row_halfword_script_pair_rows_10_12 with the record and the address at +0x4E0. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across dispatch and optional animation for the tail call (refused 2026-10-26, reaffirmed by R2). */
void St0b_variant_script_actor_update(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, St0b_variant_script_actor_mode_handlers[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)h);
    }
    Stg_step_model_row_halfword_script_pair_rows_10_12((StgRec *)h, p);
}

/* Registers the actor and uses the scene variant to select its opening
 * animation and script. Variants 3 and 5 also set its starting position. */
void St0b_init_variant_script_actor(StgRec *rec) {
    StgTabRec *scripts;

    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    scripts = (StgTabRec *)rec->f4E0;
    switch (D_800C4C50) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        Stg_init_script_pair_cursor(rec, scripts, 3);
        rec->f09 = 1;
        break;
    case 3:
        Actor_anim_select_yaw_pose((u8 *)rec, 0xA, 0);
        Stg_init_script_pair_cursor(rec, scripts, 4);
        rec->pos.x = 0x104;
        rec->pos.y = 0x14;
        rec->pos.z = 0xD2;
        rec->f09 = 3;
        break;
    case 5:
        Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        Stg_init_script_pair_cursor(rec, scripts, 7);
        rec->pos.x = 0x104;
        rec->pos.y = 0x14;
        rec->pos.z = 0xD2;
        rec->f09 = 4;
        break;
    }
    rec->state = 0;
    rec->f0D += 1;
}

extern s32 D_800C4C58;

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 8, 0) and Stg_init_script_pair_cursor(rec, tab, 3) (tab is the block
 * at +0x4E0) and increments state. Then, when D_800C4C58 is 0x1E, calls Stg_init_script_pair_cursor(rec, tab,
 * 0). */
void St0b_step_animation_8_script_rows_3_0(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        Stg_init_script_pair_cursor(rec, tab, 3);
        rec->state += 1;
    }
    if (D_800C4C58 == 0x1E) {
        Stg_init_script_pair_cursor(rec, tab, 0);
    }
}

extern s32 D_800C4C58;

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 9, 0) and Stg_init_script_pair_cursor(rec, tab, 1) (tab is the block
 * at +0x4E0) and increments state. Then calls Stg_init_script_pair_cursor with 2 when D_800C4C58 is 0x19 and
 * with 5 when it is 0x91. */
void St0b_step_animation_9_script_rows_1_2_5(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        Stg_init_script_pair_cursor(rec, tab, 1);
        rec->state = rec->state + 1;
    }
    if (D_800C4C58 == 0x19) {
        Stg_init_script_pair_cursor(rec, tab, 2);
    }
    if (D_800C4C58 == 0x91) {
        Stg_init_script_pair_cursor(rec, tab, 5);
    }
}

/* Starts animation 0xA on entry. Sets script row 4 at scene ticks 1 and 0x55
 * and row 6 at ticks 0x48 and 0xAA. Tick 1 also resumes animation stepping. */
void St0b_step_animation_0a_script_cues(StgRec *actor) {
    StgTabRec *scripts = (StgTabRec *)actor->f4E0;

    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
        actor->state += 1;
    }
    switch (D_800C4C58) {
    case 0x1:
        Stg_init_script_pair_cursor(actor, scripts, 4);
        actor->f0D = 0;
        return;
    case 0x55:
        Stg_init_script_pair_cursor(actor, scripts, 4);
        return;
    case 0x48:
    case 0xAA:
        Stg_init_script_pair_cursor(actor, scripts, 6);
        return;
    }
}

extern u8 D_800C4C51;

/* Starts animation 0xB and script row 7 on entry. Scene variant 1 also
 * selects row 8 at tick 0x20 and row 9 at ticks 0x12C and 0x15E. */
void St0b_step_animation_0b_variant_script_cues(StgRec *actor) {
    StgTabRec *scripts = (StgTabRec *)actor->f4E0;

    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0xB, 0);
        Stg_init_script_pair_cursor(actor, scripts, 7);
        actor->state += 1;
    }
    if (D_800C4C51 == 1) {
        switch (D_800C4C58) {
        case 0x20:
            Stg_init_script_pair_cursor(actor, scripts, 8);
            break;
        case 0x12C:
        case 0x15E:
            Stg_init_script_pair_cursor(actor, scripts, 9);
            break;
        }
    }
}

extern u32 St0b_first_model_row_sequences[];
extern u32 St0b_second_model_row_sequences[];

/* Clears the halfwords at +0x4, +0x0, +0xA and +0x6 of table_state, sets the halfwords at +0x8 and +0x2
 * to -1, and stores St0b_first_model_row_sequences[index] into the word at +0xC and St0b_second_model_row_sequences[index] into the word at
 * +0x10. */
void Stg_init_script_pair_cursor(void *unused, StgTabRec *table_state, s32 index) {
    table_state->f04 = 0;
    table_state->f00 = 0;
    table_state->f0A = 0;
    table_state->f06 = 0;
    table_state->f08 = -1;
    table_state->f02 = -1;
    table_state->f0C = St0b_first_model_row_sequences[index];
    table_state->f10 = St0b_second_model_row_sequences[index];
}

void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);

/* Advances two halfword scripts held in the block blk. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * Model_rows_copy_with_delta(rec f88, 0x10000F (0x120011 for the second), Math_pack_divmod_scaled(entry, 0x33, 0x37, 5));
 * f02 and f08 are then updated.
 * Family 332, the first st0b copy (St0b_variant_script_actor_update's +0x4E0 block); _b and st19's copy are the same code. */
void Stg_step_model_row_halfword_script_pair_rows_10_12(void *rec, void *blk) {
    StgTabRec *scripts = (StgTabRec *)blk;
    u32 entry;

    /* NEEDED (formlint plain variants): reread scripts->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2 + 2) == 0x7FFF) {
            scripts->f04 = 0;
        } else {
            scripts->f04 = scripts->f04 + 1;
        }
    }
    entry = *(u16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2);
    scripts->f00 = entry;
    if ((s16)entry != scripts->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x10000F, Math_pack_divmod_scaled((s16)entry, 0x33, 0x37, 5));
    }
    scripts->f02 = scripts->f00;

    /* NEEDED (formlint plain variants): reread scripts->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2 + 2) == 0x7FFF) {
            scripts->f0A = 0;
        } else {
            scripts->f0A = scripts->f0A + 1;
        }
    }
    entry = *(u16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2);
    scripts->f06 = entry;
    if ((s16)entry != scripts->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x120011, Math_pack_divmod_scaled((s16)entry, 0x33, 0x37, 5));
    }
    scripts->f08 = scripts->f06;
}

void Actor_anim_tick_b(void *rec);
void Stg_step_model_row_halfword_script_pair_rows_10_12_b(void *arg0, void *arg1);
extern u32 St0b_script_actor_A570_mode_handlers[];

/* Per-frame update of the scripted actor of state table St0b_script_actor_A570_mode_handlers; St0b_pool_40_kind_09_subhandlers +0x24. */
/* Calls the handler St0b_script_actor_A570_mode_handlers[f09] with the record, calls Actor_anim_tick_b on it when f0D is 0, then
 * calls Stg_step_model_row_halfword_script_pair_rows_10_12_b with the record and the address at +0x4E0. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across dispatch and optional animation for the tail call (refused 2026-10-26, reaffirmed by R2). */
void St0b_script_actor_A570_update(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, St0b_script_actor_A570_mode_handlers[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)h);
    }
    Stg_step_model_row_halfword_script_pair_rows_10_12_b((StgRec *)h, p);
}

/* Sets the scale (f158 = 0x02000200, scale z 0x200) and the colour 0x4210, sets mask 0x02 of f00, calls
 * Table_lookup_entry_stage(rec, NULL), Actor_anim_select_yaw_pose(rec, 1, 0) and Stg_init_script_pair_cursor_b(rec, rec + 0x4E0, 0), then
 * sets f09 to 1, state to 0 and increments f0D. */
void St0b_start_mode_1_anim_1_script_row_0_a(StgRec *rec) {
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    Stg_init_script_pair_cursor_b(rec, (StgTabRec *)rec->f4E0, 0);
    rec->f09 = 1;
    rec->state = 0;
    rec->f0D = rec->f0D + 1;
}

extern s32 D_800C4C58;

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 1, 0) and increments state. Then switches on
 * D_800C4C58. At 0x28 it calls Stg_init_script_pair_cursor_b(rec, tab, 1); at 0x41 it calls it with 0 (tab is the
 * block at +0x4E0). */
void St0b_step_animation_1_script_rows_1_0(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state++;
    }
    switch (D_800C4C58) {
    case 0x28:
        Stg_init_script_pair_cursor_b((u8 *)rec, tab, 1);
        break;
    case 0x41:
        Stg_init_script_pair_cursor_b((u8 *)rec, tab, 0);
        break;
    }
}

/* Sets the scale (f158 = 0x02000200, scale z 0x200) and the colour 0x4210, sets mask 0x02 of f00, calls
 * Table_lookup_entry_stage(rec, NULL), Actor_anim_select_yaw_pose(rec, 2, 0) and Stg_init_script_pair_cursor_b(rec, rec + 0x4E0, 0xB),
 * then sets f09 to 3, state to 0 and increments f0D. */
void St0b_start_mode_3_anim_2_script_row_B(StgRec *rec) {
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    Stg_init_script_pair_cursor_b(rec, (StgTabRec *)rec->f4E0, 0xB);
    rec->f09 = 3;
    rec->state = 0;
    rec->f0D = rec->f0D + 1;
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 2, 0) and Stg_init_script_pair_cursor_b(rec, tab, 2) (tab is the block
 * at +0x4E0) and increments state. Then switches on D_800C4C58. At 0x2D, 0x96 and 0xA it calls
 * Stg_init_script_pair_cursor_b with 3; at 0xC0, 0x87 and 0x1E it calls it with 0xB. */
void St0b_step_animation_2_script_cues(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        Stg_init_script_pair_cursor_b(rec, tab, 2);
        rec->state = rec->state + 1;
    }
    switch (D_800C4C58) {
    case 0x2D:
    case 0x96:
    case 0xA:
        Stg_init_script_pair_cursor_b(rec, tab, 3);
        break;
    case 0xC0:
    case 0x87:
    case 0x1E:
        Stg_init_script_pair_cursor_b(rec, tab, 0xB);
        break;
    }
}

/* Slot 4 of the animation script table St0b_script_actor_A570_mode_handlers returns without updating the record. */
void St0b_idle_animation_script_4(StgRec *unused) {}

/* Starts animation 3 and the opening script row on entry.
 * At each listed scene tick, sets up the paired scripts for that cue. */
void St0b_step_animation_3_script_cues(StgRec *rec) {
    StgTabRec *scripts;

    scripts = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        Stg_init_script_pair_cursor_b(rec, scripts, 5);
        rec->f0D = 0;
        rec->state = rec->state + 1;
    }
    switch (D_800C4C58) {
    case 0x64:
        Stg_init_script_pair_cursor_b(rec, scripts, 6);
        break;
    case 0x91:
    case 0x50:
        Stg_init_script_pair_cursor_b(rec, scripts, 7);
        break;
    case 0xD2:
    case 0x9B:
        Stg_init_script_pair_cursor_b(rec, scripts, 0xC);
        break;
    case 0x11D:
    case 0xB4:
        Stg_init_script_pair_cursor_b(rec, scripts, 5);
        break;
    case 0x12C:
        Stg_init_script_pair_cursor_b(rec, scripts, 8);
        break;
    case 0x140:
        Stg_init_script_pair_cursor_b(rec, scripts, 0xD);
        break;
    case 0x16D:
        Stg_init_script_pair_cursor_b(rec, scripts, 0xE);
        break;
    case 0x190:
        Stg_init_script_pair_cursor_b(rec, scripts, 0xA);
        break;
    }
}

extern u32 St0b_first_model_row_sequences_b[];
extern u32 St0b_second_model_row_sequences_b[];

/* Clears the halfwords at +0x4, +0x0, +0xA and +0x6 of table_state, sets the halfwords at +0x8 and +0x2
 * to -1, and stores St0b_first_model_row_sequences_b[index] into the word at +0xC and St0b_second_model_row_sequences_b[index] into the word at
 * +0x10. */
void Stg_init_script_pair_cursor_b(void *unused, StgTabRec *table_state, s32 index) {
    table_state->f04 = 0;
    table_state->f00 = 0;
    table_state->f0A = 0;
    table_state->f06 = 0;
    table_state->f08 = -1;
    table_state->f02 = -1;
    table_state->f0C = St0b_first_model_row_sequences_b[index];
    table_state->f10 = St0b_second_model_row_sequences_b[index];
}

/* Advances two halfword scripts held in the block blk. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * Model_rows_copy_with_delta(rec f88, 0x10000F (0x120011 for the second), Math_pack_divmod_scaled(entry, 0x33, 0x37, 5));
 * f02 and f08 are then updated.
 * Family 332, st0b's second copy (_b by the suffix rule; St0b_script_actor_A570_update's block); the same code as the first. */
void Stg_step_model_row_halfword_script_pair_rows_10_12_b(void *rec, void *blk) {
    StgTabRec *scripts = (StgTabRec *)blk;
    u32 entry;

    /* NEEDED (formlint plain variants): reread scripts->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2 + 2) == 0x7FFF) {
            scripts->f04 = 0;
        } else {
            scripts->f04 = scripts->f04 + 1;
        }
    }
    entry = *(u16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2);
    scripts->f00 = entry;
    if ((s16)entry != scripts->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x10000F, Math_pack_divmod_scaled((s16)entry, 0x33, 0x37, 5));
    }
    scripts->f02 = scripts->f00;

    /* NEEDED (formlint plain variants): reread scripts->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2 + 2) == 0x7FFF) {
            scripts->f0A = 0;
        } else {
            scripts->f0A = scripts->f0A + 1;
        }
    }
    entry = *(u16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2);
    scripts->f06 = entry;
    if ((s16)entry != scripts->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x120011, Math_pack_divmod_scaled((s16)entry, 0x33, 0x37, 5));
    }
    scripts->f08 = scripts->f06;
}

void Stg_step_model_row_halfword_script_pair_2A_40_a(void *, void *);
extern u32 St0b_lake_cued_actor_mode_handlers[];

/* Per-frame update of the lake cued actor (state table St0b_lake_cued_actor_mode_handlers, entry 0 Stg_init_lake_cued_actor); St0b_pool_40_kind_0B_subhandlers +0x14. */
/* Calls the handler St0b_lake_cued_actor_mode_handlers[f09] with the record, calls Actor_anim_tick_b on it when f0D is 0, then
 * calls Stg_step_model_row_halfword_script_pair_2A_40_a with the record and the address at +0x4E0. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across dispatch and optional animation for the tail call (refused 2026-10-26, reaffirmed by R2). */
void St0b_lake_cued_actor_update(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, St0b_lake_cued_actor_mode_handlers[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)h);
    }
    Stg_step_model_row_halfword_script_pair_2A_40_a((StgRec *)h, p);
}

/* Sets up the scene actor, selecting its animation and table entry
 * from the current scene mode. Places the actor for modes 3 and 5. */
void Stg_init_lake_cued_actor(StgRec *actor) {
    StgTabRec *track;

    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    track = (StgTabRec *)actor->f4E0;
    switch (D_800C4C50) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        Stg_init_script_pair_cursor_c(actor, track, 1);
        actor->f09 = 1;
        break;
    case 3:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xC, 0);
        Stg_init_script_pair_cursor_c(actor, track, 6);
        actor->pos.x = 0xFF;
        actor->pos.y = 0;
        actor->pos.z = 0x190;
        Actor_anim_tick_b(actor);
        actor->f09 = 5;
        break;
    case 5:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
        Stg_init_script_pair_cursor_c(actor, track, 8);
        actor->pos.x = 0xFF;
        actor->pos.y = 0;
        actor->pos.z = 0x190;
        Actor_anim_tick_b(actor);
        actor->f09 = 6;
        break;
    }
    actor->state = 0;
    actor->f0D += 1;
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 8, 0) and Stg_init_script_pair_cursor_c(rec, tab, 1) (tab is the block
 * at +0x4E0) and increments state. Then, when D_800C4C58 is 0x1E, calls Stg_init_script_pair_cursor_c(rec, tab,
 * 0). */
void St0b_step_animation_8_script_rows_1_0(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        Stg_init_script_pair_cursor_c(rec, tab, 1);
        rec->state += 1;
    }
    if (D_800C4C58 == 0x1E) {
        Stg_init_script_pair_cursor_c(rec, tab, 0);
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 9, 0) and Stg_init_script_pair_cursor_c(rec, tab, 1) (tab is the block
 * at +0x4E0) and increments state. Then calls Stg_init_script_pair_cursor_c with 2 when D_800C4C58 is 0xA and with
 * 1 when it is 0x23. */
void St0b_step_animation_9_script_rows_1_2_1(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        Stg_init_script_pair_cursor_c(rec, tab, 1);
        rec->state = rec->state + 1;
    }
    if (D_800C4C58 == 0xA) {
        Stg_init_script_pair_cursor_c(rec, tab, 2);
    }
    if (D_800C4C58 == 0x23) {
        Stg_init_script_pair_cursor_c(rec, tab, 1);
    }
}


/* When the state is 0: starts animation 0xA with Actor_anim_select_yaw_pose, calls Stg_init_script_pair_cursor_c with 3 on the block at +0x4E0 and advances the
 * state. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across animation start for one table call (refused 2026-10-26, reaffirmed by R2). */
void St0b_start_animation_A_script_row_3(StgRec *rec) {
    StgTabRec *p = (StgTabRec *)rec->f4E0; /* PS1-layout */

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0xA, 0);
        Stg_init_script_pair_cursor_c(rec, p, 3);
        rec->state += 1;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0xB, 0) and increments state. Then calls Stg_init_script_pair_cursor_c
 * on the block at +0x4E0 with 4 when D_800C4C58 is 7 and with 5 when it is 0x4B. */
void St0b_step_animation_B_script_rows_4_5(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        rec->state++;
    }
    if (D_800C4C58 == 7) {
        Stg_init_script_pair_cursor_c((u8 *)rec, tab, 4);
    }
    if (D_800C4C58 == 0x4B) {
        Stg_init_script_pair_cursor_c((u8 *)rec, tab, 5);
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0xC, 0) and Stg_init_script_pair_cursor_c(rec, tab, 6) (tab is the
 * block at +0x4E0) and increments state. Then switches on D_800C4C58. At 0x8C and 5 it calls
 * Stg_init_script_pair_cursor_c with 7; at 0x80 it calls it with 6. */
void St0b_step_animation_C_script_cues(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
        Stg_init_script_pair_cursor_c(rec, tab, 6);
        rec->state += 1;
    }
    switch (D_800C4C58) {
    case 0x8C:
    case 5:
        Stg_init_script_pair_cursor_c(rec, tab, 7);
        break;
    case 0x80:
        Stg_init_script_pair_cursor_c(rec, tab, 6);
        break;
    }
}

extern u8 D_800C4C51;

/* Starts the animation and, in scene phase 0, applies frame cues
 * that change the actor's table entry or gate animation updates. */
void Stg_step_lake_actor_timed_cues(StgRec *actor) {
    StgTabRec *track;

    track = (StgTabRec *)actor->f4E0;
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
        Stg_init_script_pair_cursor_c(actor, track, 8);
        actor->state = actor->state + 1;
    }
    if (D_800C4C51 == 0) {
        switch (D_800C4C58) {
        case 0x46:
        case 0x14:
            Stg_init_script_pair_cursor_c(actor, track, 0xB);
            return;
        case 0x32:
            Stg_init_script_pair_cursor_c(actor, track, 8);
            actor->f0D = 0;
            break;
        case 0x50:
            Stg_init_script_pair_cursor_c(actor, track, 9);
            return;
        case 0x10E:
            Stg_init_script_pair_cursor_c(actor, track, 9);
            actor->f0D = 0;
            break;
        case 0x11D:
        case 0x39:
            actor->f0D = actor->f0D + 1;
            return;
        case 0x172:
        case 0xF0:
            Stg_init_script_pair_cursor_c(actor, track, 0xC);
            return;
        case 0x190:
            Stg_init_script_pair_cursor_c(actor, track, 0xA);
            actor->f0D = 0;
            break;
        }
    }
}

/* Slot 7 of the lake cued actor table St0b_lake_cued_actor_mode_handlers returns without updating the record. */
void St0b_idle_lake_cued_actor_7(StgRec *unused) {}

extern s32 St0b_first_model_row_sequences_c[];
extern s32 St0b_second_model_row_sequences_c[];

/* Clears f04, f00, f0A and f06 of sub, sets f08 and f02 to -1, and
 * stores St0b_first_model_row_sequences_c[idx] into f0C and St0b_second_model_row_sequences_c[idx] into f10. */
void Stg_init_script_pair_cursor_c(void *rec, StgTabRec *sub, s32 idx) {
    sub->f04 = 0;
    sub->f00 = 0;
    sub->f0A = 0;
    sub->f06 = 0;
    sub->f08 = -1;
    sub->f02 = -1;
    sub->f0C = St0b_first_model_row_sequences_c[idx];
    sub->f10 = St0b_second_model_row_sequences_c[idx];
}

/* Advances two halfword scripts held in the block blk. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * Model_rows_copy_with_delta(rec f88, 0x110010 (0x130012 for the second), Math_pack_divmod_scaled(entry, 0x2A, 0x40, 6));
 * f02 and f08 are then updated. */
void Stg_step_model_row_halfword_script_pair_2A_40_a(void *rec, void *blk) {
    StgTabRec *t = (StgTabRec *)blk;
    u32 val;

    /* NEEDED (formlint plain variants): reread t->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x110010, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = t->f00;

    /* NEEDED (formlint plain variants): reread t->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x130012, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = t->f06;
}
void Stg_step_model_row_halfword_script_pair_2A_40_b(void *arg0, void *arg1);
extern u8 D_800C4C4F;
extern u32 St0b_payload_script_actor_mode_handlers[];

/* Calls the handler St0b_payload_script_actor_mode_handlers[f09] with the record and calls Actor_anim_tick_b on it when f0D is 0.
 * Then, only when the byte D_800C4C4F is 0, calls Stg_step_model_row_halfword_script_pair_2A_40_b with the record and the address at
 * +0x4E0. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across dispatch and optional animation for a conditional tail call (refused 2026-10-26, reaffirmed by R2). */
void St0b_step_mode_and_payload(ObjHdr *h) {
    u8 *sub;

    /* device: early address held across calls (D7), refused */
    sub = (u8 *)(StgRec *)h + 0x4E0; /* PS1-layout: payload starts at +0x4E0. */
    PS1_FN(StgFn, St0b_payload_script_actor_mode_handlers[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)h);
    }
    if (D_800C4C4F == 0) {
        Stg_step_model_row_halfword_script_pair_2A_40_b((StgRec *)h, sub);
    }
}

/* Sets the scale (f158 = 0x02000200, scale z 0x200) and the colour 0x4210, sets mask 0x02 of f00, calls
 * Table_lookup_entry_stage(rec, NULL), Actor_anim_select_yaw_pose(rec, 1, 0) and Stg_init_script_pair_cursor_d(rec, rec + 0x4E0, 0), then
 * sets f09 to 1, state to 0 and increments f0D. */
void St0b_start_mode_1_anim_1_script_row_0_b(StgRec *rec) {
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    Stg_init_script_pair_cursor_d(rec, (StgTabRec *)rec->f4E0, 0);
    rec->f09 = 1;
    rec->state = 0;
    rec->f0D = rec->f0D + 1;
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 1, 0) and Stg_init_script_pair_cursor_d(rec, tab, 0) (tab is the block
 * at +0x4E0) and increments state. Then switches on D_800C4C58 and calls Stg_init_script_pair_cursor_d with 1 at
 * 0xAA and 0x50 and with 2 at 0x96 and 0x104. */
void St0b_step_animation_1_script_cues(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 0);
        rec->state += 1;
    }
    switch (D_800C4C58) {
    case 0xAA:
    case 0x50:
        Stg_init_script_pair_cursor_d(rec, tab, 1);
        return;
    case 0x96:
    case 0x104:
        Stg_init_script_pair_cursor_d(rec, tab, 2);
        return;
    }
}


/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 2, 0) and Stg_init_script_pair_cursor_d(rec, tab, 3) (tab is the block
 * at +0x4E0) and increments state. Then, when D_800C4C58 is 0x28, calls Stg_init_script_pair_cursor_d(rec, tab,
 * 2). */
void St0b_step_animation_2_script_rows_3_2(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 3);
        rec->state += 1;
    }
    if (D_800C4C58 == 0x28) {
        Stg_init_script_pair_cursor_d(rec, tab, 2);
    }
}

void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);

/* Sets the scale (f158 = 0x02000200, scale z 0x200) and the colour 0x4210, sets mask 0x02 of f00, calls
 * Table_lookup_entry_stage(rec, NULL) and Actor_anim_select_yaw_pose(rec, 3, 0), then sets f09 to 4, state to 0 and
 * increments f0D. */
void St0b_start_mode_4_anim_3(StgRec *rec) {
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
    rec->f09 = 4;
    rec->state = 0;
    rec->f0D = rec->f0D + 1;
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 3, 0) and Stg_init_script_pair_cursor_d(rec, tab, 4) (tab is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls Stg_init_script_pair_cursor_d
 * with 5 at 0x14 and with 4 at 0xC3. */
void St0b_step_animation_3_script_rows_4_5_4(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 4);
        rec->f0D = 0;
        rec->state = rec->state + 1;
    }
    switch (D_800C4C58) {
    case 0x14:
        Stg_init_script_pair_cursor_d(rec, tab, 5);
        return;
    case 0xC3:
        Stg_init_script_pair_cursor_d(rec, tab, 4);
        return;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 4, 0) and Stg_init_script_pair_cursor_d(rec, tab, 7) (tab is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls Stg_init_script_pair_cursor_d
 * with 6 at 0x19 and 0xAA and with 7 at 0x28. */
void St0b_step_animation_4_script_cues(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 7);
        rec->f0D = 0;
        rec->state += 1;
    }
    switch (D_800C4C58) {
    case 0x19:
    case 0xAA:
        Stg_init_script_pair_cursor_d(rec, tab, 6);
        return;
    case 0x28:
        Stg_init_script_pair_cursor_d(rec, tab, 7);
        return;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 5, 0) and Stg_init_script_pair_cursor_d(rec, tab, 8) (tab is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls Stg_init_script_pair_cursor_d
 * with 9 at 0xA and with 0xA at 0x4B. */
void St0b_step_animation_5_script_cues(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 8);
        rec->f0D = 0;
        rec->state += 1;
    }
    switch (D_800C4C58) {
    case 0xA:
        Stg_init_script_pair_cursor_d(rec, tab, 9);
        return;
    case 0x4B:
        Stg_init_script_pair_cursor_d(rec, tab, 0xA);
        return;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 6, 0) and Stg_init_script_pair_cursor_d(rec, tab, 9) (tab is the block
 * at +0x4E0), clears f0D and increments state. Then, when D_800C4C58 is 0xDC, calls
 * Stg_init_script_pair_cursor_d(rec, tab, 0xA). */
void St0b_step_animation_6_script_rows_9_A(StgRec *rec) {
    StgTabRec *tab;

    tab = (StgTabRec *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 9);
        rec->f0D = 0;
        rec->state += 1;
    }
    if (D_800C4C58 == 0xDC) {
        Stg_init_script_pair_cursor_d(rec, tab, 0xA);
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 7, 0) and Stg_init_script_pair_cursor_d(rec, tab, 9) (tab is the block
 * at +0x4E0), clears f0D and increments state. Then, when D_800C4C58 is 0x127, calls
 * Stg_init_script_pair_cursor_d(rec, tab, 0xB). */
void St0b_step_animation_7_script_rows_9_B(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
        Stg_init_script_pair_cursor_d(rec, tab, 9);
        rec->f0D = 0;
        rec->state += 1;
    }
    if (D_800C4C58 == 0x127) {
        Stg_init_script_pair_cursor_d(rec, tab, 0xB);
    }
}

void Table_lookup_entry_alt(u8 *rec, u8 *key);

/* When the state is 0: writes constants into f158, f15C and f15E (one word store), sets bit 1 of f00, calls Table_lookup_entry_alt, starts animation 0,
 * calls Stg_init_script_pair_cursor_d with 0 on the block at +0x4E0 and advances f0D and the state. */
/* FAKEMATCH(D7, edited body): the +0x4E0 sub-record address is saved across model and animation setup for the table call (2026-11-18 ruling). */
void St0b_start_animation_0_script_row_0(StgRec *rec) {
    StgTabRec *p = (StgTabRec *)rec->f4E0; /* PS1-layout */

    if (rec->state == 0) {
        rec->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
        rec->f00 |= 2;
        Table_lookup_entry_alt((u8 *)rec, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        Stg_init_script_pair_cursor_d(rec, p, 0);
        rec->f0D = rec->f0D + 1;
        rec->state = rec->state + 1;
    }
}

extern s32 St0b_first_model_row_sequences_d[];
extern s32 St0b_second_model_row_sequences_d[];

/* Clears f04, f00, f0A and f06 of sub, sets f08 and f02 to -1, and
 * stores St0b_first_model_row_sequences_d[idx] into f0C and St0b_second_model_row_sequences_d[idx] into f10. */
void Stg_init_script_pair_cursor_d(void *rec, StgTabRec *sub, s32 idx) {
    sub->f04 = 0;
    sub->f00 = 0;
    sub->f0A = 0;
    sub->f06 = 0;
    sub->f08 = -1;
    sub->f02 = -1;
    sub->f0C = St0b_first_model_row_sequences_d[idx];
    sub->f10 = St0b_second_model_row_sequences_d[idx];
}

/* Advances two halfword scripts held in the block blk. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * Model_rows_copy_with_delta(rec f88, 0x110010 (0x130012 for the second), Math_pack_divmod_scaled(entry, 0x2A, 0x40, 6));
 * f02 and f08 are then updated. */
void Stg_step_model_row_halfword_script_pair_2A_40_b(void *rec, void *blk) {
    StgTabRec *t = (StgTabRec *)blk;
    u32 val;

    /* NEEDED (formlint plain variants): reread t->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x110010, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = t->f00;

    /* NEEDED (formlint plain variants): reread t->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x130012, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = t->f06;
}

extern u32 St0b_multipart_actor_handlers[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): runs the state handler St0b_multipart_actor_handlers[f08], then
 * clears the words at +0x464, +0x418, +0x398, +0x3AC, +0x3F0 and +0x404 (six per-part flags that other code sets during the
 * frame; not read yet). */
void St0b_step_multipart_clear_damage(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn, St0b_multipart_actor_handlers[obj->f08])(obj);
    *(u32 *)((u8 *)obj + 0x464) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x418) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x398) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x3AC) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x3F0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x404) = 0; /* PS1-layout */
}

void Chase_init(u8 *, u8, u32);
void Stg_update_multi_part_actor(StgRec *);
extern u32 Stage_class_40_kind_table;
u8 *Pool_take_class20_actor(void);
extern u8 St0b_child_spawn_burst_sequence[];
extern u8 St0b_lake_multipart_actor_collision_bounds[];

/* The spawn sequence at +0xBC of the sub-record (record +0x43C), run by Stg_step_lake_child_spawn: the state byte, a byte its first state clears and the
 * countdown halfword of its last state. */
typedef struct {
    u8 handler;
    u8 step;
    u8 f02;
    u8 pad03[0x3];
    u16 wait;
} StgSpawnSeq;
PS1_LAYOUT(StgSpawnSeq, 0x8);

/* The sub-record at +0x380 of a stage record (PS1-layout, only the fields Stg_init_lake_multipart_actor sets): the flag halfword at +0, two arrays of two 0x14-byte entries at +0x18
 * and +0x70 (the init loop walks them with a cursor stepped by 0x14, so each step sees one entry of each array), the near-object address at +0x60, the descriptor
 * halfwords at +0xA0 and +0xA2, the linked object at +0xD0 and the table address at +0xE0. */
typedef struct {
    u16 flags;
    u8 pad02[0x2];
    s32 f04;
    s32 f08;
    s16 f0C;
    u8 f0E;
    u8 anim_toggle;
    u8 pad10[0x8];
    s32 part_a_hit;
    s32 f1C;
    s16 part_a_hp;
    s16 f22;
    u8 pad24[0x24];
    StgPos fx_pos; /* +0x48: the emitter point, pos moved 0x1000 ahead (Stg_emit_lake_actor_effect) */
    StgPos32 fx_fix; /* +0x50: its fixed-point copy */
    u32 linked;
    s32 ticks;
    u8 pad68[0x8];
    s32 part_b_hit;
    s32 f74;
    s16 part_b_hp;
    s16 f7A;
    u8 pad7C[0x1C];
    s32 part_c_hit;
    s32 f9C;
    u16 part_c_hp;
    u16 fA2;
    s32 fA4;
    u8 padA8[0x4];
    s32 fAC;
    u8 padB0[0x4];
    s32 fB4;
    u8 padB8[0x4];
    StgSpawnSeq seq; /* +0xBC (record +0x43C): Stg_step_lake_child_spawn's spawn sequence */
    u8 padC4[0x8];
    s32 phase;
    u32 companion;
    u8 padD4[0x4];
    s16 messages;
    s16 base_y;
    s16 fx_timer; /* +0xDC (record +0x45C): Stg_emit_lake_actor_effect emits when 0, counts modulo 0x10 */
    u16 child_hits;
    u32 sequence;
    s32 fE4;
    s32 fE8;
} StgSub380;
PS1_LAYOUT(StgSub380, 0xEC);

/* Initialiser of the record with the +0x380 sub-block: sets the 0x4210 brightness of f180[0..8], clears the motion fields, fills the
 * sub-block and its two 0x14-byte parts with shades from the descriptor Stage_class_40_kind_table[f02] (bytes 0xA, 0xB, 8, each << 5), then by f03
 * starts animation 0 (f08 = 3) or fAC (f08 = 1). Gets a position record from Pool_take_class20_actor (none: Pool_defer_class40_free); ends with
 * Stg_update_multi_part_actor. */
/* FAKEMATCH(ps1-split, edited body): the three word stores at +0xA4/+0xAC/+0xB4 of the sub-record through PS1_SET_WORD_SCALAR (a scalar-view store, R1); the +0x44/+0x48/+0x64 words and the +0xA halfword through the pair macros (no hand casts); functest st0b_Stg_init_lake_multipart_actor */
void Stg_init_lake_multipart_actor(StgRec *actor) {
    StgSub380 *sub;
    StgSub380 *part;
    u8 *rec;
    u8 *found;
    u16 old_b0; /* matching form: u16 (a u32 or s32 local: 1 differing line) */
    s32 i;
    s32 shade;
    s32 base_shade; /* matching form: a second local for the last descriptor halfword, so it gets its own register */

    sub = (StgSub380 *)((u8 *)actor + 0x380); /* PS1-layout */
    actor->f00 |= 2;
    actor->f06 |= 0x20;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02800280;
    STG_SET_SCALEZ_COLOUR(actor, 0x280, 0); /* the f15E store after it stays for the match (removing it changes the code and the size) */
    actor->f15E = 0;
    {
        u32 bright = 0x4210; /* the fill brightness (0x4210: 16,16,16 in 5:5:5); not const: const breaks the match */
        for (i = 8; i >= 0; i--) {
            actor->f180[i].pad = bright;
        }
    }
    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0); /* one word store over f64 and f66, for the match (two halfword stores change the code and the size) */
    STG_SET_HALF_PAIR(actor->vel_x, actor->vel_y, 0, 0);
    STG_SET_HALF_PAIR(actor->vel_z, actor->f4A, 0, 0);
    actor->f0D = 0;
    sub->flags = 0x467C;
    sub->messages = 0;
    sub->f04 = 0;
    sub->f08 = 0;
    Chase_init((u8 *)sub + 0x38, 0, -0x60); /* PS1-layout */
    sub->f0C = 0;
    found = Nearobj_lookup_id(actor->f0C);
    sub->f0E = 0;
    PS1_SET_WORD_SCALAR(sub->fA4, 0); /* a scalar-view store, as the original: a field store is scheduled differently */
    PS1_SET_WORD_SCALAR(sub->fAC, 0); /* a scalar-view store, as the original: a field store is scheduled differently */
    sub->anim_toggle = 0;
    PS1_SET_WORD_SCALAR(sub->fB4, 0); /* a scalar-view store, as the original: a field store is scheduled differently */
    sub->linked = PS1_A(found);
    sub->ticks = 0;
    sub->phase = 0;
    sub->fE4 = 0;
    sub->fE8 = 0;
    sub->part_c_hit = 0;
    sub->f9C = 0;
    old_b0 = actor->fB0;
    sub->fx_timer = 0;
    sub->sequence = PS1_A(St0b_child_spawn_burst_sequence);
    sub->fA2 = old_b0;
    sub->part_c_hp = old_b0;
    i = 0;
    do {
        part = (StgSub380 *)((u8 *)sub + i * 0x14); /* PS1-layout */
        part->part_a_hit = 0;
        part->f1C = 0;
        part->part_b_hit = 0;
        part->f74 = 0;
        /* matching form: the descriptor Stage_class_40_kind_table[f02] is read again for each byte (a cached f02: 30 differing lines, 772 -> 748 B) */
        shade = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + actor->f02 * 4))[0xA] /* PS1-layout: byte 0xA of the descriptor */ << 5;
        part->f22 = shade;
        part->part_a_hp = shade;
        shade = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + actor->f02 * 4))[0xB] /* PS1-layout: byte 0xB of the descriptor */ << 5;
        part->f7A = shade;
        part->part_b_hp = shade;
        i++;
    } while (i < 2);
    base_shade = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + actor->f02 * 4))[8] /* PS1-layout: byte 8 of the descriptor */ << 5;
    actor->f78 = PS1_A(St0b_lake_multipart_actor_collision_bounds);
    actor->f10 = 0;
    actor->f6E = base_shade;
    actor->fB0 = base_shade;
    actor->fB2 = base_shade;
    switch (actor->f03) {
    case 0:
        actor->f08 = 3;
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->f0E = 0;
        sub->base_y = -1;
        break;
    case 1:
        actor->f08 = 1;
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, actor->fA4);
        sub->base_y = -1;
        sub->flags |= 0x2000; /* PS1-layout */
        break;
    }
    rec = Pool_take_class20_actor();
    if (rec != NULL) {
        sub->companion = PS1_A(rec);
        rec[0] = 1; /* PS1-layout: the new record's bytes 0, 2, 3, 4 and 0xC */
        rec[2] = 0x31; /* PS1-layout */
        rec[4] = 0; /* PS1-layout */
        rec[3] = 0; /* PS1-layout */
        ((StgMove *)rec)->pos = ((StgMove *)actor)->pos;
        ((StgMove *)rec)->fix = ((StgMove *)actor)->fix;
        ((StgMove *)rec)->rot = ((StgMove *)actor)->rot;
        rec[0xC] = actor->f01; /* PS1-layout */
    } else {
        Pool_defer_class40_free((u8 *)actor);
    }
    Stg_update_multi_part_actor(actor);
}

void Actor_anim_select_no_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_step_pose(void *rec);
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Stg_emit_lake_actor_effect(StgRec *arg0);
extern s16 D_800BBCF8[];
extern u32 St0b_multipart_actor_states[];
extern u32 St0b_child_spawn_burst_handlers[];

extern u32 D_80098A58;
extern u32 St0b_turret_sweep_handlers[], St0b_lake_child_spawn_handlers[];
extern s16 St0b_lake_multipart_companion_offset[];
s32 St0b_apply_multi_part_damage(StgRec *);
/* Update the multi-part actor and its companion from flags and handler tables.
 * Advance animation and timers, place effects, and issue gated messages each frame.
 * Player movement and stage callees may update the actor before later reads. */
typedef struct {
    StgPos pos;
    u8 args[12];
} StgMultipartEffect;
typedef struct {
    u8 index;
    u8 gap1[3];
    u16 angle, turn;
} StgMultipartComponent;
typedef struct {
    u16 flags, random, count, timer;
    u8 gap08[2];
    s16 timerA;
    u16 timerC;
    u8 component, gap0F;
    StgMultipartEffect effects[2];
    u8 gap38[0x2C];
    u32 ticks;
    StgMultipartEffect effects2[3];
    StgMultipartComponent components[2];
    u8 handlerB4;
    u8 gapB5[7];
    u8 handlerBC;
    u8 gapBD[15];
    u32 phase;
    u32 companion, waypoint;
    u16 messages, brightness;
    u8 gapDC[4];
    u32 sequence;
} StgMultipartTail;
PS1_LAYOUT(StgMultipartTail, 0xE4);
typedef struct {
    u8 f00, f01, f02, f03, f04, f05, f06, f07, f08, f09;
    u8 state, f0B, f0C;
    s8 f0D;
    u8 f0E, f0F;
    u32 f10;
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
    u8 gap44[0x10];
    StgPos rot, rot2;
    u8 gap64[0x48];
    s8 anim_id;
    u8 prev_anim_id;
    u8 gapAE[0xB0];
    u16 f15E;
    u8 gap160[0x20];
    StgPos parts[9];
    u8 gap1C8[0x1B8];
    StgMultipartTail tail;
} StgMultipartActor;
PS1_LAYOUT(StgMultipartActor, 0x464);
/* FAKEMATCH(parked-const, edited body): the colour 0x4210 is parked in a local ahead of the parts loop (target `li v1,0x4210` before the counter; the plain constant loads it after it), and the same local then holds the mode byte f09 for its toggle test (target `lbu v1`); a constant parked in a local, refused 2026-11-01. Found in m7-opusform1 (MJS permuter 261202-115728-cba3c8). Functest: st0b_Stg_update_multi_part_actor. */
void Stg_update_multi_part_actor(StgRec *obj) {
    StgMultipartActor *actor = (StgMultipartActor *)obj;
    StgMultipartTail *tail = &actor->tail;
    StgMultipartActor *companion;
    PL_WORK *player = (PL_WORK *)Player_work;
    int i;
    u32 value; /* the colour 0x4210, then the mode byte f09 (one local for both: see the marker above) */
    u32 *handlers;
    u32 bit;
    u32 phase;
    s32 y;
    /* PS1-layout: complete actor view, including the tail at +0x380. */
    actor->prev_anim_id = actor->anim_id;
    actor->pos2 = actor->pos;
    actor->fix2 = actor->fix;
    actor->rot2 = actor->rot;
    if (tail->flags & 0x4000) {
        value = 0x4210;
        for (i = 8; i >= 0; --i) actor->parts[i].w = value;
    } else actor->f15E = 0x4210;
    PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
    tail->random = rand();
    Hud_life_gauge_blink_once();
    if (tail->flags & 0x40) St0b_apply_multi_part_damage((StgRec *)actor);
    if ((tail->flags & 0x1000) &&
        Bearing_in_opposed_windows_svec((SVECTOR *)&actor->pos, actor->rot.y, 0x20,
                      (SVECTOR *)&player->pos, player->rot.y, 0x800))
        tail->flags = (tail->flags & 0xEFFF) | 2;
    actor->rot.y = (actor->rot.y - 2) & 0xFFF;
    phase = tail->phase;
    tail->phase = phase + 1;
    y = (D_800BBCF8[phase] >> 8) - 1;
    actor->pos.y = y;
    actor->fix.y = (u32)(s32)y << 16;
    tail->phase &= 0x3F;
    PS1_FN(StgFn, St0b_multipart_actor_states[actor->f09])((StgRec *)actor); /* f09 read here and again below: one cached local of its type gives 33 differing lines (formlint) */
    i = 0;
    bit = 0x10;
    handlers = St0b_turret_sweep_handlers;
    do {
        tail->component = i;
        if (tail->flags & (bit << i))
            PS1_FN(StgFn, handlers[tail->components[i].index])((StgRec *)actor);
        i++;
    } while (i < 2);
    if (tail->flags & 2) PS1_FN(StgFn, St0b_lake_child_spawn_handlers[tail->handlerBC])((StgRec *)actor); /* PS1-layout */
    if (tail->flags & 0x400) PS1_FN(StgFn, St0b_child_spawn_burst_handlers[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
    if (tail->flags & 1) {
        value = actor->f09;
        if (value == 0) actor->f09 = 2;
        else actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        tail->flags &= ~1;
    }
    if (tail->timerC) --tail->timerC;
    if (tail->timerA) --tail->timerA;
    if (tail->flags & 0x200) {
        /* both (u8) casts needed (formlint: without the first 31 differing lines, without the second 13, 2084 B each) */
        if (actor->prev_anim_id != (u8)actor->anim_id) Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        else Actor_anim_step_pose((StgRec *)actor);
        y = tail->components[0].angle;
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x16A)) = y;
        y = tail->components[1].angle;
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x162)) = y;
        Actor_pose_build_yaw((u8 *)actor);
    } else {
        Actor_anim_unpack_pose((u8 *)actor);
        Actor_pose_build_yaw((u8 *)actor);
    }
    Hit_queue_test((u8 *)actor, 1, 0, 0);
    if (actor->f00 & 1) {
        if (tail->flags & 2) {
            PS1_P(StgMultipartActor, tail->companion)->f00 |= 2;
            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
            PS1_P(StgMultipartActor, tail->companion)->rot.y = actor->rot.y;
            companion = PS1_P(StgMultipartActor, tail->companion);
            Position_add_rotated_offset((s16 *)&companion->pos, (s32 *)&companion->fix, actor->rot.y,
                         St0b_lake_multipart_companion_offset[0] * 16, St0b_lake_multipart_companion_offset[1] * 16, St0b_lake_multipart_companion_offset[2] * 16);
            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
            Nearobj_append_single((u8 *)&tail->effects2[2].pos, 0x60, 0, 0x8000, actor->f01, tail->effects2[2].args, 0x04080000, 0, 0x80); /* PS1-layout */
        } else {
            PS1_P(StgMultipartActor, tail->companion)->f00 &= ~2;
            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
        }
        if (tail->flags & 4) {
            tail->effects[0].pos = actor->parts[4];
            Nearobj_append_single((u8 *)&tail->effects[0].pos, 0xA0, 0, 0x8000, actor->f01, tail->effects[0].args, 0x04080000, 0, 0); /* PS1-layout */
        }
        if (tail->flags & 8) {
            tail->effects[1].pos = actor->parts[6];
            Nearobj_append_single((u8 *)&tail->effects[1].pos, 0xA0, 0, 0x8000, actor->f01, tail->effects[1].args, 0x04080000, 0, 0); /* PS1-layout */
        }
        if (tail->flags & 0x10) {
            tail->effects2[0].pos = actor->parts[8];
            tail->effects2[0].pos.y -= 0x40;
            Nearobj_append_single((u8 *)&tail->effects2[0].pos, 0x60, 0, 0x8000, actor->f01, tail->effects2[0].args, 0x04080000, 0, 0); /* PS1-layout */
        }
        if (tail->flags & 0x20) {
            tail->effects2[1].pos = actor->parts[7];
            tail->effects2[1].pos.y -= 0x40;
            Nearobj_append_single((u8 *)&tail->effects2[1].pos, 0x60, 0, 0x8000, actor->f01, tail->effects2[1].args, 0x04080000, 0, 0); /* PS1-layout */
        }
    }
    if ((s8)actor->f0E != 0 && (s32)D_80098A58 >= 0) { /* (s8) needed: 1 differing line without it (formlint) */
        if (!(tail->messages & 8) && actor->f0D >= 4) {
            tail->messages |= 15;
            Moji_start_stage_message(4, 0x10);
            tail->flags &= ~0x2000;
        }
        if (!(tail->messages & 4) && actor->f0D == 3) {
            tail->messages |= 7; Moji_start_stage_message(4, 0xE);
        }
        if (!(tail->messages & 2) && actor->f0D == 1) {
            tail->messages |= 3; Moji_start_stage_message(4, 0xA);
        }
        if (!(tail->messages & 1) && actor->f0D == 0) {
            tail->messages |= 1; Moji_start_stage_message(4, 0xD);
        }
    }
    Stg_emit_lake_actor_effect((StgRec *)actor);
}

/* Per-tick update of the record with the +0x380 sub-block: keeps last frame's pos/fix/rot/fAC, refreshes the 0x4210 brightness,
 * sets pos.y from +0x45A plus a D_800BBCF8 entry (counter at +0x44C, modulo 0x40), runs the handlers St0b_multipart_actor_states[f09] and
 * St0b_child_spawn_burst_handlers[+0x434], steps f09 on flag bit 0, counts down +0x38A/+0x38C and animates (Actor_anim_select_no_yaw_pose/Actor_anim_step_pose or
 * Actor_anim_unpack_pose). Ends with Actor_pose_build_yaw, Hit_queue_test and Stg_emit_lake_actor_effect. */
void St0b_step_bobbing_lake_actor(StgRec *rec) {
    u8 *sub;
    s32 tick;
    s32 i;
    u16 offs; /* matching form: u16 (a u32 or s32 local: 17 differing lines, 664 -> 660 B) */

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    sub = (u8 *)rec + 0x380; /* PS1-layout */
    if (((StgMultipartTail *)sub)->flags & 0x4000) {
        u32 bright = 0x4210; /* the fill brightness (0x4210: 16,16,16 in 5:5:5); not const: const breaks the match */
        for (i = 8; i >= 0; i--) {
            rec->f180[i].pad = bright;
        }
    } else {
        rec->f15E = 0x4210;
    }
    PS1_P(StgRec, ((StgMultipartTail *)sub)->companion)->f15E = 0x4210;
    ((StgMultipartTail *)sub)->random = rand();
    Hud_life_gauge_blink_once();
    tick = ((StgSub380 *)sub)->phase;
    ((StgSub380 *)sub)->phase = tick + 1;
    offs = D_800BBCF8[tick]; /* matching form: an unsigned halfword local, so the table entry is loaded with lhu before the shifts */
    ((StgMove *)rec)->pos.y = ((StgMultipartTail *)sub)->brightness + ((s32)((u32)offs << 16) >> 24);
    ((StgMove *)rec)->fix.y = (u32)((StgMove *)rec)->pos.y << 16;
    ((StgSub380 *)sub)->phase &= 0x3F;
    PS1_FN(StgFn, St0b_multipart_actor_states[rec->f09])(rec);
    if (((StgMultipartTail *)sub)->flags & 0x400) {
        PS1_FN(StgFn, St0b_child_spawn_burst_handlers[((StgMultipartTail *)sub)->handlerB4])(rec);
    }
    if (((StgMultipartTail *)sub)->flags & 1) {
        /* the pairs of state and f0B are cleared as one halfword in each arm, as in the original: individual byte stores change the code and the size */
        switch (rec->f09) {
        case 1:
            rec->f09 = 3;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        case 3:
            rec->f08 = 0;
            rec->f03 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        default:
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        ((StgMultipartTail *)sub)->flags &= 0xFFFE;
    }
    if (((StgMultipartTail *)sub)->timerC != 0) {
        ((StgMultipartTail *)sub)->timerC -= 1;
    }
    if (((StgMultipartTail *)sub)->timerA != 0) {
        ((StgMultipartTail *)sub)->timerA -= 1;
    }
    if (((StgMultipartTail *)sub)->flags & 0x200) {
        if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
            Actor_anim_select_no_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
        } else {
            Actor_anim_step_pose(rec);
        }
    } else {
        Actor_anim_unpack_pose((u8 *)rec);
    }
    Actor_pose_build_yaw((u8 *)rec);
    Hit_queue_test((u8 *)rec, 1, 0, 0);
    Stg_emit_lake_actor_effect(rec);
}


/* Calls Pool_defer_class40_free(rec), then Pool_defer_class20_free on the record whose address is the word at +0x450. */
void St0b_free_multi_part_actor_and_child(StgRec *rec) {
    /* PS1-layout: the word at +0x450 of the record is an address (PS1_P) */
    Pool_defer_class40_free((u8 *)rec);
    Pool_defer_class20_free(PS1_P(u8, ((StgSub380 *)((u8 *)rec + 0x380))->companion));
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family: ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->anim_id = 0;
    }
}

/* Switch on state. State 0 increments state, sets fAC to 3 and sets mask 0x200 and clears mask
 * 0x400 of f380, then falls into state 1. State 1: when mask 0xC of f380 is set, sets mask 1 if
 * Bearing_in_opposed_windows_svec (pos, f56, 0x100, player pos, player rot.y, 0x800) is nonzero; else when mask 0x3C
 * is clear, sets mask 0x400. After the switch, in every state, calls Sound_queue_command_at(0x143, pos)
 * when mask 4 of f380 is set and fA6 is 1, and Sound_queue_command_at(0x146, pos) when mask 8 is set and
 * fA6 is 2. */
void St0b_step_multipart_actor_approach_cues(StgRec *rec) {
    u16 *flags = (u16 *)&rec->f380;
    u32 v;
    PL_WORK *pl;
    u32 st = rec->state;

    pl = (PL_WORK *)Player_work;
    switch (st) {
    case 0:
        rec->state += 1;
        rec->anim_id = 3;
        rec->f380 = (rec->f380 | 0x200) & 0xFBFF;
        /* fallthrough */
    case 1:
        v = *flags;
        if (v & 0xC) {
            if (Bearing_in_opposed_windows_svec((SVECTOR *)&((StgMove *)rec)->pos, rec->f56, 0x100, (SVECTOR *)&pl->pos, pl->rot.y, 0x800) != 0) {
                *flags = *flags | 1;
            }
        } else if (!(v & 0x3C)) {
            *flags = v | 0x400;
        }
        break;
    }
    if ((*flags & 4) && (rec->fA6 == 1)) {
        Sound_queue_command_at(0x143, &((StgMove *)rec)->pos);
    }
    if ((*flags & 8) && (rec->fA6 == 2)) {
        Sound_queue_command_at(0x146, &((StgMove *)rec)->pos);
    }
}

void St0b_spawn_burst_near_player(StgRec *);

/* Switch on state. State 0 increments state, sets mask 0x600 of f380 and falls into state 1, which sets fAC from the
 * masks 0xC/4 of f380 (both set: byte 0x38F + 1, and that byte is toggled by 1; mask 4: 1; else 2)
 * and increments state again (state 0 thus ends at 2). State 2: when the high nibble of fA6 is nonzero, fills an
 * effect from
 * Pool_take_small_effect (kind 9, f2 0xF, f3 3, f0C 0, f1C/f1E/f20 from the halfwords at +0x180/2/4 of the
 * 8-byte entry that nibble selects, when non-NULL), calls St0b_spawn_burst_near_player, increments state and
 * calls Nearobj_append_single. State 3: when fA7 is negative, sets mask 1 of f380 if Bearing_in_opposed_windows_svec (pos,
 * f56, 0x100, player pos, player rot.y, 0x800) is 0, else sets state 1 and clears fAC. After the
 * switch, in every state, calls Sound_queue_command_at(0x152, pos) when the low nibble of fA6 is 1 and
 * Sound_queue_command_at(0x153, pos) when it is 2. */
void Stg_step_lake_actor_animation_attack(StgRec *rec) {
    StgSub380 *t = (StgSub380 *)((u8 *)rec + 0x380); /* PS1-layout: the sub-block at 0x380 (flags f00, toggle byte f0F) */
    u32 fl;
    s32 hi;
    s32 idx;
    StgFx *fx;
    u8 *src;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->state) {
    case 0:
        rec->state++;
        rec->f380 |= 0x600;
        /* fallthrough */
    case 1:
        fl = t->flags; /* f380 through the 0x380 base, as the original reloads it */
        if ((fl & 0xC) == 0xC) {
            rec->anim_id = t->anim_toggle + 1;
            t->anim_toggle ^= 1;
        } else {
            rec->anim_id = (fl & 4) ? 1 : 2;
        }
        rec->state++;
        break;
    case 2:
        hi = rec->fA6 & 0xF0;
        idx = hi >> 4;
        if (hi != 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 9;
                fx->kind = 0xF;
                fx->f3 = 3;
                fx->f0C = 0;
                src = (u8 *)rec + idx * 8; /* PS1-layout: the record cursor, a stride of 8 bytes from the record base */
                fx->f1C = *(u16 *)(src + 0x180); /* PS1-layout */
                fx->f1E = *(u16 *)(src + 0x182); /* PS1-layout */
                fx->f20 = *(u16 *)(src + 0x184); /* PS1-layout */
            }
            St0b_spawn_burst_near_player(rec);
            rec->state++;
            Nearobj_append_single((u8 *)&pl->pos, 0x60, 0, 0x8000, rec->f01, (u8 *)rec + 0x464 /* PS1-layout: the record view at +0x464 */, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xE] /* PS1-layout: byte 0xE of the descriptor */ | 0x04000000, 0, 0x80);
        }
        break;
    case 3:
        if (rec->fA7 < 0) {
            if (Bearing_in_opposed_windows_svec((SVECTOR *)&((StgMove *)rec)->pos, rec->f56, 0x100, (SVECTOR *)&pl->pos, pl->rot.y, 0x800) == 0) {
                rec->f380 |= 1;
            } else {
                rec->state = 1;
                rec->anim_id = 0;
            }
        }
        break;
    }
    if ((rec->fA6 & 0xF) == 1) {
        Sound_queue_command_at(0x152, &((StgMove *)rec)->pos);
    }
    if ((rec->fA6 & 0xF) == 2) {
        Sound_queue_command_at(0x153, &((StgMove *)rec)->pos);
    }
}

s32 Math_horizontal_distance_squared(StgPos *, StgPos *);

/* Switch on state. State 0 increments state, sets fAC to 3, f44 to 0x80, f4C to 0x20, clears the
 * word at +0x3E4, sets mask 0x200 of f380 and falls into state 1. State 1: when Math_horizontal_distance_squared(pos,
 * player pos) is at most 0x7FFFFF, f44 drops by 0x20 if nonzero, else f44 rises by 0x10 if below
 * 0x100; then f56 += Bearing_step_yaw(pos, player pos, f56, 0x40) masked with 0xFFF, calls
 * Actor_move_by_heading(rec, f44, 0, 0) and, when the word at +0x3E4 is at least 0x5AB, sets mask 1 and
 * clears mask 0x400 of f380. After the switch, in every state, increments the word at +0x3E4. */
void St0b_step_timed_player_chase(StgRec *rec) {
    PL_WORK *pl;
    StgSub380 *sub = (StgSub380 *)((u8 *)rec + 0x380); /* PS1-layout: the sub-block at 0x380 */

    u32 st = rec->state;

    pl = (PL_WORK *)Player_work;
    switch (st) {
    case 0:
        rec->state++;
        rec->anim_id = 3;
        rec->vel_x = 0x80;
        rec->accel_x = 0x20;
        sub->ticks = 0;
        sub->flags |= 0x200;
        /* fallthrough */
    case 1:
        if (Math_horizontal_distance_squared(&rec->pos, &pl->pos) <= 0x7FFFFF) {
            if (rec->vel_x != 0) {
                rec->vel_x = rec->vel_x - 0x20;
            }
        } else {
            if (rec->vel_x < 0x100) {
                rec->vel_x = rec->vel_x + 0x10;
            }
        }
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x40)) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if ((u32)sub->ticks >= 0x5AB) {
            sub->flags = (sub->flags | 1) & 0xFBFF;
        }
        break;
    }
    sub->ticks = sub->ticks + 1;
}

/* Advances this actor along stage
 * waypoints, adjusts its speed near the player, and retires component groups.
 * Reads the waypoint/count tables, updates the actor and calls turn/move/effect
 * helpers. The caller and the component identities are not yet established. */
extern StgPos St0b_waypoint_component_routes[];
extern s16 St0b_waypoint_component_start_pose[];
typedef struct {
    u16 count;
    u8 parts[6];
} StgWalkerStage;
extern StgWalkerStage St0b_waypoint_component_stages[];
void Stg_spawn_lake_actor_forward_burst(StgRec *);

typedef struct {
    u32 waypoint;
    u16 messages, brightness;
    u32 gap8;
    u32 sequence;
} StgWalkerEnd;
PS1_LAYOUT(StgWalkerEnd, 0x10);
typedef struct {
    u16 flags;
    u8 gap382[0x2];
    u16 count;
    s16 timer;
    u8 gap388[0x5C];
    u32 ticks;
    u8 gap3E8[0x6C];
    StgWalkerEnd end;
} StgWalkerActorTail;
PS1_LAYOUT(StgWalkerActorTail, 0xE4);
typedef struct {
    u8 bytes[3];
    s8 status;
} StgWalkerPart;
PS1_LAYOUT(StgWalkerPart, 4);
typedef struct {
    u8 f00, f01, f02, f03, f04, f05, f06, f07, f08, f09;
    u8 state, f0B, f0C;
    s8 f0D;
    u8 f0E, f0F;
    u32 f10;
    StgPos pos;
    StgPos32 fix;
    u8 gap2C[0x18];
    s16 speed;
    u8 gap46[6];
    s16 f4C;
    u8 gap4E[6];
    StgPos rot;
    u8 gap5C[0x50];
    s8 anim_id;
    u8 gapAD[0x4B];
    StgWalkerPart parts[9];
    u8 gap11C[0x264];
    StgWalkerActorTail tail;
} StgWalkerActor;
/* PS1-layout: fields through +0x463 of the complete actor allocation. */
PS1_LAYOUT(StgWalkerActor, 0x464);
/* FAKEMATCH(D7, edited body): the Player_work pointer is set at the top and used once, after Bearing_step_yaw (the asm keeps it in s3; D7, refused 2026-10-26). */
void Stg_waypoint_component_step(StgRec *obj) {
    StgWalkerActor *actor = (StgWalkerActor *)obj;
    StgWalkerActorTail *tail = &actor->tail;
    StgPos *target;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 pz;
    s32 turn;
    s32 n; /* state 1: the x offset from the waypoint; state 2: the index into the part list (one register in the asm, a1) */

    switch (actor->state) {
    case 0:
        actor->state++;
        actor->anim_id = 3;
        actor->speed = 0x180;
        actor->f4C = 0x40;
        tail->count = 0;
        tail->timer = 0;
        tail->end.brightness = 0x45F;
        tail->flags |= 0x200;
        tail->end.sequence += 2;
        tail->flags &= ~0x400;
        actor->pos.x = St0b_waypoint_component_start_pose[0];
        actor->pos.y = St0b_waypoint_component_start_pose[1];
        actor->pos.z = St0b_waypoint_component_start_pose[2];
        actor->fix.x = (u32)(s32)St0b_waypoint_component_start_pose[0] << 16;
        actor->fix.y = (u32)(s32)St0b_waypoint_component_start_pose[1] << 16;
        actor->fix.z = (u32)(s32)St0b_waypoint_component_start_pose[2] << 16;
        actor->rot.y = St0b_waypoint_component_start_pose[3];
        actor->parts[0].status = -1; /* PS1-layout: component status byte */
        actor->parts[1].status = -1; /* PS1-layout: component status byte */
        actor->parts[3].status = -1; /* PS1-layout: component status byte */
        actor->parts[4].status = -1; /* PS1-layout: component status byte */
        actor->parts[5].status = -1; /* PS1-layout: component status byte */
        actor->parts[6].status = -1; /* PS1-layout: component status byte */
        actor->parts[7].status = -1; /* PS1-layout: component status byte */
        actor->parts[8].status = -1; /* PS1-layout: component status byte */
        /* fall through */
    case 1:
        target = &St0b_waypoint_component_routes[D_800C1B61[0] * 4] + (s16)tail->count;
        tail->end.waypoint = PS1_A(target);
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
        actor->rot.y = (actor->rot.y + turn) & 0xFFF;
        if (Math_horizontal_distance_squared(&actor->pos, &player->pos) <= 0x7FFFFF) {
            if (actor->speed != 0) {
                actor->speed -= 0x40;
            }
        } else {
            if (actor->speed < 0x300) {
                actor->speed += 0x20;
            }
        }
        Actor_move_by_heading((u8 *)actor, actor->speed, 0, 0);
        n = actor->pos.x - (PS1_P(StgPos, tail->end.waypoint)->x - 0x200);
        pz = actor->pos.z - (PS1_P(StgPos, tail->end.waypoint)->z - 0x200);
        if ((u32)n < 0x400 && (u32)pz < 0x400) {
            tail->count++;
            if (PS1_P(StgPos, tail->end.waypoint)[1].w < 0) { /* the next waypoint's fourth halfword ends the list */
                tail->end.waypoint += 8;
                actor->f0B = 0;
                actor->state++;
                tail->count = St0b_waypoint_component_stages[0].count;
            }
        } else if ((s16)tail->count == 2) {
            if (tail->timer == 0) St0b_spawn_burst_near_player((StgRec *)actor);
            tail->timer = (tail->timer + 1) & 0x3F;
            tail->flags |= 0x400;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, PS1_P(SVECTOR, tail->end.waypoint), actor->rot.y, 0x40);
        actor->rot.y = (actor->rot.y + turn) & 0xFFF;
        if (Math_horizontal_distance_squared(&actor->pos, PS1_P(StgPos, tail->end.waypoint)) <= 0x1FFFF) {
            /* [M41] forward goto: nested as `if (speed != 0) { speed -= 0x40; if (speed != 0) move; }` cc1 tests the new speed from its
             * register (1264 B against 1252); the original stores it, then reloads and tests it in the tail both arms share. */
            if (actor->speed == 0) goto moved;
            actor->speed -= 0x40;
        } else if (actor->speed < 0x300) {
            actor->speed += 0x20;
        }
        if (actor->speed != 0) Actor_move_by_heading((u8 *)actor, actor->speed, 0, 0);
moved:
        if (actor->f0B != 4) {
            tail->end.brightness -= 0x20;
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0xF) < 8) Stg_spawn_lake_actor_forward_burst((StgRec *)actor);
            if (actor->f0B != 4) {
                tail->count--;
                if ((s16)tail->count == 0) {
                    n = 0;
                    while (St0b_waypoint_component_stages[actor->f0B].parts[n] != 0xFF) {
                        actor->parts[St0b_waypoint_component_stages[actor->f0B].parts[n]].status = 0;
                        n++;
                    }
                    actor->f0B++;
                    if (actor->f0B < 4) tail->count = St0b_waypoint_component_stages[actor->f0B].count;
                }
            }
        }
        if (actor->speed == 0 && actor->f0B == 4) {
            actor->state++;
            tail->flags |= 1;
            tail->end.sequence += 2;
        }
        break;
    }
    tail->ticks++;
}

/* Takes the 8-byte entry at +0x424 + (byte at +0x38E) * 8, clears its halfwords at +4 and +6 and
 * increments its byte 0. */
void St0b_init_turret_sweep(StgRec *rec) {
    u8 *ent = (u8 *)rec + rec->f38E * 8; /* PS1-layout */

    ent += 0x424; /* separate add: folded into the three accesses (offsets 0x424/0x428/0x42A) cc1 drops the addiu and the function is 40 B, not 44 */
    *(u16 *)(ent + 4) = 0; /* PS1-layout */
    *(u16 *)(ent + 6) = 0; /* PS1-layout */
    ent[0] = ent[0] + 1; /* PS1-layout */
}

/* Steps the selected turret entry through a random delay and sweep.
 * When its aim and cooldown checks allow, allocates and places a projectile,
 * initializes motion and plays sound 0x145. */
/* The selected eight-byte turret entry begins at the owner's +0x424. */
typedef struct {
    u8 unused, state, cooldown, delay;
    s16 angle, turn;
} St0bTurretEntry;
PS1_LAYOUT(St0bTurretEntry, 8);
/* The turret block of the owner, from +0x380: the selected entry's index at +0xE (rec+0x38E) and the eight-byte entries at +0xA4 (rec+0x424). */
typedef struct {
    u8 state_pad[0xE];
    u8 index;                   /* 0x0E (rec+0x38E) */
    u8 pad[0xA4 - 0xF];
    St0bTurretEntry entries[9]; /* 0xA4 (rec+0x424); index 0..8, as f180[8 - index] shows; the asm does not bound it */
} St0bTurretBlock;
PS1_LAYOUT(St0bTurretBlock, 0xA4 + 9 * 8);
extern u8 St0b_turret_turn_steps[8];
/* The shot's muzzle offset (x, y, z), one array: as three scalar externs cc1 hoists their loads above the fix stores (31 lines off). */
extern s16 St0b_turret_shot_offset[3];
s32 Math_horizontal_distance(s16 *, s16 *);

void St0b_step_turret_sweep_fire(StgRec *rec) {
    St0bTurretBlock *blk = PS1_P(St0bTurretBlock, PS1_A(rec) + 0x380);
    St0bTurretEntry *entry = PS1_P(St0bTurretEntry, PS1_A(blk->entries) + blk->index * 8); /* PS1-layout: unbounded index */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgMove *shot;
    s32 aim;

    switch (entry->state) {
    case 0:
        entry->state++;
        entry->turn = (s8)St0b_turret_turn_steps[rec->f382 & 7]; /* the table bytes are signed turn steps (lbu, then sll/sra 24 in the asm); without the cast 8 lines off, 740 B */
        entry->cooldown = 0;
        entry->delay = (rand() & 0x1F) + 0x10;
        /* fall through */
    case 1:
        if (entry->cooldown != 0)
            entry->cooldown--;
        if (entry->delay == 0) {
            s16 turn = entry->turn; /* the field's own width: as an s32 28 lines off, 744 B */

            if (((entry->angle + turn + 0x190) & 0xFFF) < 0x320) {
                entry->angle = (entry->angle + turn) & 0xFFF;
                aim = Bearing_step_yaw(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, (SVECTOR *)&pl->pos, (u32)(rec->f56 + entry->angle + 0x800) % 0x1000, 0x800); /* unsigned %: with `& 0xFFF` cc1 narrows the f56 load to lhu where the asm has lh (1 line off) */
                if (entry->cooldown == 0 && (u16)((u32)aim + 0x9F) < 0x7F) {
                    shot = (StgMove *)Pool_take_class60_actor();
                    if (shot != NULL) {
                        s32 player_y;

                        entry->cooldown = 0x14;
                        ((StgRec *)shot)->f00 = 3;
                        ((StgRec *)shot)->f02 = 6;
                        ((StgRec *)shot)->f03 = 0x80;
                        shot->pos = *PS1_P(StgPos, PS1_A(rec->f180) + (8 - blk->index) * 8); /* PS1-layout: unbounded index */
                        shot->fix.x = (u32)(s32)shot->pos.x << 16;
                        shot->fix.y = (u32)(s32)shot->pos.y << 16;
                        shot->fix.z = (u32)(s32)shot->pos.z << 16;
                        ((StgRec *)shot)->f64 = (rec->f56 + entry->angle + 0x800) & 0xFFF;
                        Position_add_rotated_offset((s16 *)&shot->pos, (s32 *)&shot->fix, ((StgRec *)shot)->f64, St0b_turret_shot_offset[0] * 16, St0b_turret_shot_offset[1] * 16, St0b_turret_shot_offset[2] * 16);
                        ((StgRec *)shot)->f9C = Math_horizontal_distance((s16 *)&pl->pos, (s16 *)&rec->pos) / 24;
                        player_y = pl->pos.y; /* rec->pos.y is reread at each use: cached in a local too, 19 lines off, 736 B */
                        ((StgRec *)shot)->fA0 = ((player_y - rec->pos.y) < 0 ? -(player_y - rec->pos.y) : (player_y - rec->pos.y)) / 20;
                        Sound_queue_command_at(0x145, &shot->pos);
                    }
                }
            } else {
                entry->state = 0;
            }
        } else {
            entry->delay--;
        }
        break;
    }
}

/* Clears the halfwords at +0x438 and +0x43A and increments the byte at +0x434. */
void St0b_init_child_spawn_bursts(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout: 0x438..0x43A have no two-reader field */

    *(u16 *)(b + 0x438) = 0; /* PS1-layout */
    *(u16 *)(b + 0x43A) = 0; /* PS1-layout */
    ((StgMultipartActor *)r)->tail.handlerB4 = ((StgMultipartActor *)r)->tail.handlerB4 + 1;
}

s32 St0b_spawn_offset_child(StgRec *, s32);

/* Switch on the byte at +0x435. Case 0 increments it, clears the byte at +0x436 and falls into
 * case 1, which, when the halfword at +0x38C is 0, increments the byte at +0x435, sets the byte at
 * +0x437 to the first byte of the table whose address is at +0x460 plus 1 and sets the halfwords
 * at +0x438 and +0x43A to its second byte. Case 2 decrements the halfword at +0x438 and, when that
 * is negative, decrements the byte at +0x437: at 0 it sets the byte at +0x435 to 1 and the
 * halfword at +0x38C to 0x78, else it calls St0b_spawn_offset_child(rec, that byte & 1); the halfword at
 * +0x438 is then set from +0x43A. */
void St0b_step_child_spawn_bursts(StgRec *rec) {
    StgMultipartTail *sub = &((StgMultipartActor *)rec)->tail;
    u8 *g = (u8 *)rec + 0x434; /* PS1-layout */
    u8 st = *(u8 *)((u8 *)rec + 0x435); /* PS1-layout; NEEDED u8: u32 gives 14 differing lines (304 -> 280 B), s32 11 (304 -> 300 B) */
    u8 n; /* NEEDED u8: u32 or s32 gives 10 differing lines (304 -> 296 B) */
    u32 w;

    switch (st) {
    case 0:
        *(u8 *)((u8 *)rec + 0x435) = st + 1; /* PS1-layout */
        *(u8 *)((u8 *)rec + 0x436) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (sub->timerC == 0) {
            g[1] += 1; /* PS1-layout */
            /* NEEDED: caching sub->sequence in a local gives 18 differing lines, size 304 -> 288 B */
            g[3] = PS1_P(u8, sub->sequence)[0] + 1; /* PS1-layout */
            *(u16 *)(g + 4) = PS1_P(u8, sub->sequence)[1]; /* PS1-layout */
            *(u16 *)(g + 6) = PS1_P(u8, sub->sequence)[1]; /* PS1-layout */
        }
        break;
    case 2:
        w = *(u16 *)((u8 *)rec + 0x438) - 1; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x438) = w; /* PS1-layout */
        if ((s16)w < 0) {
            n = *(u8 *)((u8 *)rec + 0x437) - 1; /* PS1-layout */
            *(u8 *)((u8 *)rec + 0x437) = n; /* PS1-layout */
            if (n == 0) {
                *(u8 *)((u8 *)rec + 0x435) = 1; /* PS1-layout */
                rec->f38C = 0x78;
            } else {
                St0b_spawn_offset_child(rec, n & 1);
            }
            *(u16 *)(g + 4) = *(u16 *)(g + 6); /* PS1-layout */
        }
        break;
    }
}

/* Entry 0 of St0b_lake_child_spawn_handlers (entry 1 is Stg_step_lake_child_spawn), the set-up of the lake child spawn.
 * Sets f15E to 0x4210, increments the byte at +0x43C, clears f440 and the halfword at +0x442,
 * increments f0D, clears mask 0x4000 of f380, sets mask 2 of the byte whose address is the word at
 * +0x450 and clears the halfword at +0x45E. */
void St0b_init_lake_child_spawn(StgRec *r) {
    StgSub380 *sub = (StgSub380 *)((u8 *)r + 0x380); /* PS1-layout */
    u8 *flags;

    r->f15E = 0x4210;
    sub->seq.handler = sub->seq.handler + 1;
    r->f440 = 0;
    sub->seq.wait = 0;
    r->f0D = r->f0D + 1;
    flags = PS1_P(u8, sub->companion);
    r->f380 = r->f380 & 0xBFFF;
    *flags |= 2;
    sub->child_hits = 0;
}

extern s16 St0b_lake_child_forward_offset;
extern s16 St0b_lake_child_up_offset;
extern s16 St0b_lake_child_side_offset;

/* St0b_lake_child_spawn_handlers[1] waits for the player to come into range, then spawns a child
 * at an offset along the owner's heading. It keeps the child at that offset while
 * the spawn flag is set and resets after the descriptor's cooldown. */
void Stg_step_lake_child_spawn(StgRec *rec) {
    StgSub380 *sub = (StgSub380 *)((u8 *)rec + 0x380); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSpawnSeq *seq = &sub->seq;
    StgRec *spawned;
    StgRec *child;
    u8 step; /* NEEDED: u8 width; u32 is 16 lines, 704 B; s32 13 lines, 724 B */
    s32 wait_left;

    step = seq->step;
    switch (step) {
    case 0:
        seq->step = step + 1;
        seq->f02 = 0;
        /* fallthrough */
    case 1:
        if (Bearing_in_opposed_windows_svec((SVECTOR *)(PS1_P(u8, sub->companion) + 0x14) /* PS1-layout */, (rec->f56 + 0x800) & 0xFFF, 0x400, (SVECTOR *)&pl->pos, pl->rot.y, 0x800) != 0) {
            spawned = (StgRec *)Pool_take_class60_actor();
            sub->linked = PS1_A(spawned);
            if (spawned != NULL) {
                spawned->f00 = 1;
                spawned->f02 = 2;
                spawned->f04 = 0;
                spawned->f03 = 0;
                spawned->f0D = 1;
                child = spawned; /* the child record, as step 2 reads it back from sub->f60 */
                ((StgMove *)child)->pos = ((StgMove *)rec)->pos;
                ((StgMove *)child)->fix = ((StgMove *)rec)->fix;
                Position_add_rotated_offset((s16 *)&((StgMove *)child)->pos, (s32 *)&((StgMove *)child)->fix, rec->f56, St0b_lake_child_forward_offset * 0x10, St0b_lake_child_up_offset * 0x10, St0b_lake_child_side_offset * 0x10);
                sub->flags |= 0x800;
                seq->step++;
            }
        }
        break;
    case 2:
        child = PS1_P(StgRec, sub->linked);
        if (sub->flags & 0x800) {
            if (child->f0C != 0) {
                seq->step = step + 1;
                child->f0C -= 0x80;
                seq->wait = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xD]; /* PS1-layout: byte 0xD of the descriptor */
                sub->flags &= 0xF7FF;
            }
            ((StgMove *)child)->pos = ((StgMove *)rec)->pos;
            ((StgMove *)child)->fix = ((StgMove *)rec)->fix;
            Position_add_rotated_offset((s16 *)&((StgMove *)child)->pos, (s32 *)&((StgMove *)child)->fix, rec->f56, St0b_lake_child_forward_offset * 0x10, St0b_lake_child_up_offset * 0x10, St0b_lake_child_side_offset * 0x10);
            break;
        }
        seq->step = step + 1;
        seq->wait = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xD]; /* PS1-layout: byte 0xD of the descriptor */
        break;
    case 3:
        wait_left = seq->wait - 1;
        seq->wait = wait_left;
        if ((s16)wait_left < 0) {
            seq->step = 0;
            seq->f02 = 0;
            sub->child_hits = 0;
        }
        break;
    }
}

/* One of the five 0x14-byte part records of the record (at +0x410, +0x390, +0x3A4, +0x3E8, +0x3FC; PS1-layout): a flag word (low 24 bits the damage
 * taken, bits 27..29 the live flags, bit 29 the last-hit mark) and the signed halfword of hit points left at +0x10. */
typedef struct {
    u8 pad0[0x8];
    u32 hit;        /* 0x08 */
    u8 padC[0x4];
    s16 hp;        /* 0x10 */
} StgPart;
PS1_LAYOUT(StgPart, 0x14);

extern u32 St0b_part_destroyed_handlers[5];
extern u8 St0b_part_damage_flash_points[5];

/* Loops over the five part records at i = 0..4 and returns 1. For a part with f10 above 0 and a
 * damage (low 24 bits of f08) other than 0: when mask 0x38000000 of f08 is set, subtracts the
 * damage from f10 (at 0 or below, zeroes it, clears mask (2 << i) of f380, calls
 * St0b_part_destroyed_handlers[i](rec)), steps the counter at +0x45E while mask 0x800 of f380 is set, and plays
 * Sound_queue_command_at(0xA2 or 0xA0, pos); else it plays Sound_queue_command_at(0xA3, pos). */
s32 St0b_apply_multi_part_damage(StgRec *rec) {
    StgPart *part[5] = {
        (StgPart *)((u8 *)rec + 0x410), /* PS1-layout */
        (StgPart *)((u8 *)rec + 0x390), /* PS1-layout */
        (StgPart *)((u8 *)rec + 0x3A4), /* PS1-layout */
        (StgPart *)((u8 *)rec + 0x3E8), /* PS1-layout */
        (StgPart *)((u8 *)rec + 0x3FC), /* PS1-layout */
    };
    u8 *base = (u8 *)rec + 0x380; /* PS1-layout */
    s32 i;
    StgPart *p;
    s32 amt;
    s16 left; /* formlint: local `left`: s16 -> s32 would give 39 differing lines, 744 -> 732 B */
    s32 a;
    u8 *q;
    u32 fl;
    u16 c; /* formlint: local `c` as u32 would give 1 differing line, as s32 2 differing lines */
    s32 k;

    i = 0;
    do {
        p = part[i];
        if (p->hp > 0) {
            amt = p->hit & 0x00FFFFFF; /* the damage field of the flag word, not an OT link */
            if (amt != 0) {
                if (p->hit & 0x38000000) {
                    left = p->hp - amt;
                    p->hp = left;
                    if (left <= 0) {
                        p->hp = 0;
                        amt = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[9]; /* PS1-layout: byte 9 of the descriptor */
                        ((StgSub380 *)base)->flags &= ~(2 << i);
                        PS1_FN(StgFn, St0b_part_destroyed_handlers[i])(rec);
                        ((StgSub380 *)base)->child_hits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xC]; /* PS1-layout: byte 0xC of the descriptor */
                    }
                    if (((StgSub380 *)base)->flags & 0x800) {
                        c = ((StgSub380 *)base)->child_hits + 1;
                        ((StgSub380 *)base)->child_hits = c;
                        if (c >= PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xC] /* PS1-layout: byte 0xC of the descriptor */) {
                            ((StgSub380 *)base)->child_hits = 0;
                            Pool_defer_class60_free(PS1_P(u8, ((StgSub380 *)base)->linked));
                            ((StgSub380 *)base)->flags &= 0xF7FF;
                        }
                    }
                    if (((StgSub380 *)base)->flags & 0x80) {
                        a = *(u16 *)(base + 0xA) + amt; /* PS1-layout */
                        *(u16 *)(base + 0xA) = a; /* PS1-layout */
                        if ((p->hit & 0x20000000) || ((s16)a >= PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[9] /* PS1-layout: byte 9 of the descriptor */)) {
                            Sound_queue_command_at(0xA2, &rec->pos);
                            *(u16 *)(base + 0xA) = 0; /* PS1-layout */
                        } else {
                            Sound_queue_command_at(0xA0, &rec->pos);
                        }
                    } else {
                        Sound_queue_command_at(0xA0, &rec->pos);
                    }
                    if (i != 0) {
                        fl = ((StgSub380 *)base)->flags;
                        if (!(fl & 0x3C)) {
                            ((StgSub380 *)base)->flags = fl | 0x1000;
                        }
                        rec->f180[St0b_part_damage_flash_points[i]].pad = 0x7FFF;
                        if (i < 3) {
                            k = St0b_part_damage_flash_points[i] - 1; /* a local keeps the -1 ahead of the *8, as the original computes it */
                            q = (u8 *)rec + k * 8; /* PS1-layout */
                            *(s16 *)(q + 0x186) = 0x7FFF; /* PS1-layout */
                        }
                    } else {
                        ((StgRec *)PS1_P(u8, ((StgSub380 *)base)->companion))->f15E = 0x7FFF;
                        rec->f15E = 0x7FFF;
                        rec->f6E = ((StgSub380 *)base)->part_c_hp;
                    }
                } else {
                    Sound_queue_command_at(0xA3, &rec->pos);
                }
            }
        }
        i++;
    } while (i < 5);
    return 1;
}

/* Fills an effect from Pool_take_small_effect when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1A0). In every case sets the signed bytes at +0x107 and
 * +0x10B to -1 and increments f0D. */
void St0b_on_part_1_destroyed(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->pos = ((StgMultipartActor *)rec)->parts[4];
    }
    rec->f107 = -1;
    rec->f10B = -1;
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from Pool_take_small_effect when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1B0). In every case sets the signed bytes at +0x10F and
 * +0x113 to -1 and increments f0D. */
void St0b_spawn_effect_and_advance(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->pos = ((StgMultipartActor *)rec)->parts[6];
    }
    rec->f10F = -1;
    rec->f113 = -1;
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from Pool_take_small_effect when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1C0). In every case sets the signed byte at +0x11B to -1
 * and increments f0D. */
void St0b_spawn_burst_at_sub_point(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->pos = ((StgMultipartActor *)rec)->parts[8];
    }
    rec->f11B = -1;
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from Pool_take_small_effect when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1B8). In every case sets the signed byte at +0x117 to -1
 * and increments f0D. */
void St0b_on_part_4_destroyed(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->pos = ((StgMultipartActor *)rec)->parts[7];
    }
    rec->f117 = -1;
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from Pool_take_small_effect when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the pos of the record whose address is the word at +0x450). In every case clears
 * mask 0x02 of that record's f00. */
void St0b_spawn_burst_at_linked_record(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->pos = PS1_P(StgRec, ((StgMultipartActor *)rec)->tail.companion)->pos;
    }
    PS1_P(StgRec, ((StgMultipartActor *)rec)->tail.companion)->f00 &= 0xFD;
}

extern s16 St0b_offset_child_forward_offset;
extern s16 St0b_offset_child_up_offset;
extern s16 St0b_offset_child_side_offset;

/* Allocates a child at the actor's joint position and offsets it in
 * the actor's frame. The caller selects the offset side. On success,
 * sets the child's draw matrix and plays sound 0x144. */
s32 St0b_spawn_offset_child(StgRec *rec, s32 positive_z) {
    u8 *transform;
    StgRec *child;
    StgMove *motion;
    u8 *matrix;

    child = (StgRec *)Pool_take_class60_actor();
    transform = (u8 *)rec + 0x380; /* PS1-layout */
    if (child != NULL) {
        motion = (StgMove *)child;
        child->f00 = 1;
        child->f03 = 4;
        child->f02 = 0;
        child->fB8 = PS1_A(&((PL_WORK *)Player_work)->f3A8);
        motion->pos = *(StgPos *)&rec->f180[2];
        motion->fix.x = (u32)motion->pos.x << 16;
        motion->fix.y = (u32)motion->pos.y << 16;
        motion->fix.z = (u32)motion->pos.z << 16;
        if (positive_z != 0) {
            Position_add_rotated_offset((s16 *)&motion->pos, (s32 *)&motion->fix, rec->f56, St0b_offset_child_forward_offset * 0x10, St0b_offset_child_up_offset * 0x10, St0b_offset_child_side_offset * 0x10);
        } else {
            Position_add_rotated_offset((s16 *)&motion->pos, (s32 *)&motion->fix, rec->f56, St0b_offset_child_forward_offset * 0x10, St0b_offset_child_up_offset * 0x10, -St0b_offset_child_side_offset * 0x10);
        }
        matrix = (u8 *)child + 0x8C; /* PS1-layout */
        *(s32 *)(transform + 0x48) = 0; /* PS1-layout */
        *(s32 *)(transform + 0x4C) = 0; /* PS1-layout */
        *(s16 *)(transform + 0x48) = 0xC00; /* PS1-layout */
        *(u16 *)(transform + 0x4A) = rec->f56; /* PS1-layout */
        *(s16 *)(transform + 0x4C) = 0; /* PS1-layout */
        RotMatrixYXZ((SVECTOR *)(transform + 0x48), (MATRIX *)matrix); /* PS1-layout */
        ((StgSub380 *)transform)->fx_fix.x = 0x200;
        ((StgSub380 *)transform)->fx_fix.y = 0x200;
        ((StgSub380 *)transform)->fx_fix.z = 0x200;
        ((StgSub380 *)transform)->fx_fix.w = 0;
        ScaleMatrix((MATRIX *)matrix, (VECTOR *)(transform + 0x50)); /* PS1-layout */
        Sound_queue_command_at(0x144, &rec->pos);
        return 1;
    }
    return 0;
}

#include "distbyte.h"
#include "playerpos.h"
void Stg_fx_spawn_radial_burst(s32, s32, s32, StgPos *);

/* Copies the player's pos and fix into the work area at +0x3C8/+0x3D0, then moves it with
 * Position_add_rotated_offset by a random distance (0x100 plus a multiple of 0x80, times 0x10) along the bearing
 * Bearing_between_svec (player pos, pos) plus a small random offset. Fills two effects from Pool_take_small_effect
 * when non-NULL (kind 5, f2 0x10, f3 0 and 1, f0C 0, f38 = that position with y set to -1), then
 * calls Camera_set_shake_from_distance(0x10, 0x400, 0x2000, the record's pos at +0x14) and Stg_fx_spawn_radial_burst(1, 0, 8,
 * that position). */
void St0b_spawn_burst_near_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgPos *pos = (StgPos *)((u8 *)rec + 0x3C8); /* PS1-layout */
    StgFx *fx;
    s32 dist;
    s32 bearing;

    *pos = pl->pos;
    ((StgSub380 *)((u8 *)rec + 0x380))->fx_fix = pl->fix; /* PS1-layout */
    dist = ((rand() & 3) << 7) + 0x100;
    bearing = Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&((StgMove *)rec)->pos);
    Position_add_rotated_offset((s16 *)pos, (s32 *)((u8 *)rec + 0x3D0) /* PS1-layout */, (bearing + ((rand() & 3) << 5)) & 0xFFF, dist * 0x10, 0, 0);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x10;
        fx->f3 = 0;
        fx->f0C = 0;
        fx->pos = *pos;
        fx->pos.y = -1;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x10;
        fx->f3 = 1;
        fx->f0C = 0;
        fx->pos = *pos;
        fx->pos.y = -1;
    }
    Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&rec->pos);
    Stg_fx_spawn_radial_burst(1, 0, 8, pos);
}

/* Effect emitter, one tick: every 16th call allocates a kind-5 effect record (Pool_take_small_effect), sets the
 * emitter point to the record's position moved 0x1000 ahead along heading f56, and starts the effect at
 * the record's own position with y = -1 (f0C = 2 when the sub-record's fDA is -1, else 1). */
void Stg_emit_lake_actor_effect(StgRec *rec) {
    StgSub380 *sub = (StgSub380 *)((u8 *)rec + 0x380); /* PS1-layout */
    StgFx *fx;

    if (sub->fx_timer == 0) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            sub->fx_pos = ((StgMove *)rec)->pos;
            sub->fx_fix = ((StgMove *)rec)->fix;
            Position_add_rotated_offset((s16 *)&sub->fx_pos, (s32 *)&sub->fx_fix, rec->f56, 0x1000, 0, 0);
            fx->flag = 5;
            fx->kind = 0x10;
            fx->f3 = 1;
            if (sub->base_y != -1) {
                fx->f0C = 1;
            } else {
                fx->f0C = 2;
            }
            fx->pos = ((StgMove *)rec)->pos;
            fx->pos.y = -1;
        }
    }
    sub->fx_timer = (sub->fx_timer + 1) & 0xF;
}

/* Copies pos into the work area at +0x3C8 and the triple at +0x1C into +0x3D0, moves it by 0x1000
 * along f56 with Position_add_rotated_offset and fills two effects from Pool_take_small_effect when non-NULL (kind 5, f2
 * 0x10, f3 0 and 1, f0C 0, f38 = that position with y set to -1). Then calls Stg_fx_spawn_radial_burst(1, 0,
 * 8, that position). */
void Stg_spawn_lake_actor_forward_burst(StgRec *rec) {
    StgPos *pos;
    s32 *fix;
    StgFx *fx;

    ((StgSub380 *)((u8 *)rec + 0x380))->fx_pos = ((StgMove *)rec)->pos; /* PS1-layout */
    ((StgSub380 *)((u8 *)rec + 0x380))->fx_fix = ((StgMove *)rec)->fix; /* PS1-layout */
    pos = (StgPos *)((u8 *)rec + 0x3C8);                     /* PS1-layout */
    fix = (s32 *)((u8 *)rec + 0x3D0);                        /* PS1-layout */
    Position_add_rotated_offset((s16 *)pos, fix, rec->f56, 0x1000, 0, 0);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x10;
        fx->f3 = 0;
        fx->f0C = 0;
        fx->pos = *pos;
        fx->pos.y = -1;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x10;
        fx->f3 = 1;
        fx->f0C = 0;
        fx->pos = *pos;
        fx->pos.y = -1;
    }
    Stg_fx_spawn_radial_burst(1, 0, 8, pos);
}

/* One call: St0b_free_multi_part_actor_and_child(rec). */
void St0b_free_multi_part_actor_and_child_70B0(void *rec) {
    St0b_free_multi_part_actor_and_child(rec);
}

extern u32 St0b_drift_actor_modes[];

/* Class handler (St0b_pool_40_kind_0C_subhandlers[2]): calls the mode handler St0b_drift_actor_modes[f09] (St0b_init_actor_anim_0_mode_1, St0b_step_drift_x_and_up,
 * St0b_init_actor_rowtab_mode_3, St0b_idle_drift_actor_3) with the record and the address of the block at +0x380, then the animation tick
 * Actor_anim_tick_b when f0D is 0. */
void St0b_step_actor_modes_and_anim(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    PS1_FN(StgFn2, St0b_drift_actor_modes[rec->f09])(rec, (s32 *)((u8 *)rec + 0x380) /* PS1-layout */);
    if (rec->f0D == 0) {
        Actor_anim_tick_b(rec);
    }
}

/* Sets the scale (f158 = 0x02000200, scale z 0x200) and the colour 0x4210, sets mask 0x02 of f00, calls
 * Table_lookup_entry_stage(rec, &f03) and Actor_anim_select_yaw_pose(rec, 0, 0), then clears f0D, sets f09 to 1 and state
 * to 0. unused is unused. */
void St0b_init_actor_anim_0_mode_1(StgRec *rec, s32 *unused) {
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f0D = 0;
    rec->f09 = 1;
    rec->state = 0;
}

/* When state is 0, adds 2 to pos.x and subtracts 1 from pos.y. unused is unused. */
void St0b_step_drift_x_and_up(StgRec *rec, s32 *unused) {
    if (rec->state == 0) {
        rec->pos.x = rec->pos.x + 2;
        rec->pos.y = rec->pos.y - 1;
    }
}

extern u8 St0b_actor_mode3_rowtab_data[];
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word);

/* Init of a stage object: scale 0x200 and colour 0x4210, mask 0x02 of f00, Table_lookup_entry_stage and animation 0 (Actor_anim_select_yaw_pose), the slot flags
 * 3..8 set to -1, f09 = 3, state 0 and f0D += 1; then Stg_rowtab_create(rec, 3, St0b_actor_mode3_rowtab_data) makes its three-row table, whose address goes
 * to *table_out and whose byte 0xC is set to 7. */
void St0b_init_actor_rowtab_mode_3(StgRec *rec, s32 *table_out) {
    s32 rowtab_args[3]; /* frame R2 (user 2026-11-11): the asm stores the third argument to sp+0x10 (`sw a2,0x10(sp)` in the
                         * delay slot of the Stg_rowtab_create jal) and nothing reads it back, so the original kept it in a memory
                         * local; three words is the smallest aggregate that gives the 0x30 frame (one or two words: 0x28) */
    u8 *table;
    u32 i;

    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    for (i = 3; i < 9; i++) {
        ((s8 *)rec)[0xFB + 4 * i] = -1; /* PS1-layout: absent marker in slots 3..8 */
    }
    rec->f09 = 3;
    rec->state = 0;
    rec->f0D++;
    rowtab_args[0] = (s32)PS1_A(St0b_actor_mode3_rowtab_data);
    table = Stg_rowtab_create(rec, 3, rowtab_args[0]);
    *table_out = (s32)PS1_A(table);
    PS1_LOW_IF_NULL(u8, table)[0xC] = 7; /* PS1-layout: byte 0xC of the row table; the asm writes it unchecked, so a NULL table writes RAM byte 0xC */
}

/* Slot 3 of the drift actor table St0b_drift_actor_modes returns without updating the record. */
void St0b_idle_drift_actor_3(StgRec *unused, s32 *unused1) {}

extern u32 St0b_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St0b_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0b_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 St0b_near_actor_reach_box[];
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object stepped, drawn and collision-tested only while the player is near (each such overlay has a copy; tools/families.py).
 * Registers the record (Table_lookup_entry_stage), sets the size words f158/f15C from the kind f02 and the tint f15E, fills the StgSub348 block at 0x348 (near-box
 * half-width 0x2710 when f0D mask 0x10, else 0x1388; position; heading), points f10 at the stage-local table, clears the motion fields, sets f08 = 1,
 * state = 0, f0B = 0 and f09 = f0D & 7, starts animation 0 and runs Stg_near_actor_step once. */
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
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0); /* f15E is set again below */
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
    actor->f10 = PS1_A(St0b_near_actor_reach_box);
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

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *);
s32 Record_height_probe(u8 *);
extern s32 St0b_near_actor_draw_parameters[];
extern u32 St0b_near_actor_mode_handlers[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St0b_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St0b_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    s32 *shape = St0b_near_actor_draw_parameters + actor->f02 * 3;
    StgSub *sub = &actor->sub;

    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St0b_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = Record_height_probe((u8 *)actor);
            ((StgMove *)actor)->fix.y = (s32)((u32)actor->pos.y << 0x10);
        }
        /* the original reads fAC unsigned here (lbu), though it is the signed field elsewhere: the casts keep that load */
        if (actor->prev_anim_id != (u8)actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        /* the call is repeated in both arms: one call with a selected second argument changes five lines and the size */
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

extern u32 St0b_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St0b_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_idle_state_handlers[obj->state])(obj);
}

extern u8 St0b_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC from Stg_near_stand_anim(f02), f350 from a random entry (rand() & 0xF) of the row of
 * St0b_idle_wait_delays picked by f0E & 3, and increments state. */
void Stg_idle_wait_start(StgRec *rec) {
    u8 *row = St0b_idle_wait_delays[rec->f0E & 3];

    rec->anim_id = Stg_near_stand_anim(rec->f02);
    rec->f350 = row[rand() & 0xF];
    rec->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements f350; when that reaches 0, sets f350 to 0x78 if f02 is 0x49 (else 1), sets fAC from
 * Stg_near_action_anim(f02) and increments state. */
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
 * When f350 is 0, or after decrementing it reaches 0, and fA7 is negative: if f02 is 0x49 sets fAC
 * to 9 and increments state, else sets state to 0. f350 is not decremented when it is already 0. */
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
 * Sets state to 0 when fA7 is negative. */
void Stg_idle_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 0;
    }
}

extern u32 St0b_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C to 0, f35E and f366 to f0E * 8, f44 from Stg_near_move_speed(rec, 1), f46 and f48 to 0, and
 * increments state. */
void Stg_near_mode1_begin(StgRec *rec) {
    rec->f35C = 0;
    rec->f35E = rec->f366 = rec->f0E * 8;
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->state++;
}

extern u8 St0b_near_mode1_delays[][16];
extern u8 St0b_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0b_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s from St0b_near_mode1_action_choices, indexed by (f0D & 0x30) plus a random 0..15. Case 0 sets fAC from
 * Stg_near_walk_anim(f02) and f44 from Stg_near_move_speed(rec, 1). Case 1 sets fAC from Stg_near_stand_anim(f02)
 * and uses row 1 of St0b_near_mode1_delays. Otherwise, if the tail's f16 equals (s16)f1E, s becomes 0xFF; else
 * sets fAC from Stg_near_walk_anim(f02), f64 from the tail's fA (plus 0x800, masked 0xFFF, when f14 is
 * 0) and uses St0b_near_mode1_turn_delays. Always stores a random entry of the row in the tail's f8; adds s + 1 to
 * state unless s is 0xFF. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St0b_near_mode1_delays[0];
    u8 *idx = St0b_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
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
        row = St0b_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St0b_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}
/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0). If --f35E is 0, sets f64 to the low nibble of f0F (f35C
 * nonzero) or the high nibble (else), shifted left 8, and state to 5. Else if --f350 is 0 sets
 * state to 1. Else, when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, sets fAC from
 * Stg_near_stand_anim(f02), f350 to 0x3C and state to 9. */
void Stg_near_mode1_walk(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (--rec->f35E == 0) {
        /* NEEDED (formlint): reread `rec->f0F` x2 cached in a new local of the field's own type: 12 differing lines, size 228 -> 216 B. */
        rec->f64 = ((rec->f35C != 0) ? ((u8)rec->f0F & 0xF) : ((u8)rec->f0F >> 4)) << 8;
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
    /* PS1-layout: halfword countdown at +0x350 (object loads with lhu against s16 StgRec.f350) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * Takes the turn Bearing_step_toward_angle(f64, f56, 0x40). When it is 0, sets state to 1, flips f35C (1 -
 * f35C) and sets f35E to f366 - f35E. Always adds the turn to f56, masked 0xFFF. */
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
 * Takes the turn Bearing_step_toward_angle(f64, f56, 0x40). When it is 0, sets f350 to 0x14, fAC from
 * Stg_near_stand_anim(f02) and increments state. Always adds the turn to f56, masked 0xFFF. */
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
 * Decrements f350; when it reaches 0, sets fAC from Stg_near_action_anim(f02), f350 to 0x46 and
 * increments state. */
void Stg_near_mode1_action_start(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->f350 = 0x46;
        rec->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 is negative and f02 is not 0x49, sets fAC from Stg_near_stand_anim(f02). Then, when the
 * tail's --f8 reaches 0: if f02 is 0x49 sets fAC to 9 and state to 10, else sets fAC from
 * Stg_near_walk_anim(f02) and increments state; in both cases sets f64 from the tail's fA (plus 0x800,
 * masked 0xFFF, when f14 is 0) and copies the tail's f1E to f16. */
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
 * Adds the turn Bearing_step_toward_angle(f64, f56, 0x40) to f56 (masked 0xFFF). When the turn is 0, sets
 * state to 1; when f35C is nonzero also copies f354 into pos, sets the fix triple to pos << 16 and
 * f56 from f352; then flips f35C (1 - f35C). */
void Stg_near_mode1_turn_home(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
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
 * When --f350 reaches 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, then if f35E >= f366 - 5
 * reloads f350 with 0x3C, else sets fAC from Stg_near_walk_anim(f02), state to 4 and f64 to f56 + 0x800
 * (masked 0xFFF); if it returns 0, sets state to 1. */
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
 * When fA7 is negative, sets state to 8 and fAC from Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 8;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
    }
}

extern u32 St0b_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f360 and f366 to f0E << 3, and increments state. */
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

extern u8 St0b_near_mode2_delays[][16];
extern u8 St0b_near_mode2_action_choices[];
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
 * Chooses a state action from St0b_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St0b_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St0b_near_mode2_delays[0];
    s32 action = St0b_near_mode2_action_choices[rand() & 0xF];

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
        countdowns = St0b_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St0b_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St0b_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * If f362 is 0: when f35C is 0 and f360 == f366, sets f56 from f352 and pos from f354 and sets the
 * fix triple to pos << 16; otherwise skips straight to the step. If f362 is nonzero: when the
 * tail's f14 is 0 and f18 is 1, sets f56 to the tail's fA + 0x800 (masked 0xFFF), pos from the
 * tail's +0xC and the fix triple to pos << 16. Step: Actor_move_by_heading(rec, f44, 0, 0), then --f18; at
 * 0 sets f64 to f56 + 0x800 (masked 0xFFF), flips f16 and sets state to 1; else --f8: at 0 sets
 * state to 1, else when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero sets fAC from
 * Stg_near_stand_anim(f02), f8 to 0x3C and state to 6. */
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
    /* PS1-layout: halfword countdown at +0x350 (object loads with lhu against s16 StgRec.f350) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * Takes the turn Bearing_step_toward_angle(f364, f56, f350). When it is 0, flips f35C if f35E is nonzero, sets
 * state to 1, flips f362 (1 - f362) and sets f360 to f366 - f360 + 1. Always adds the turn to f56,
 * masked 0xFFF. */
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
 * When --f350 reaches 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, sets fAC from
 * Stg_near_walk_anim(f02), f350 to 0x64, state to 5 and f364 to f56 + 0x800 (masked 0xFFF); else sets
 * state to 1. */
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

extern u32 St0b_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St0b_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 from Stg_near_move_speed(rec, 1), f46 and f48 to 0, f35C to f0E * 0x10, f35E to f0F * 0x10,
 * and increments state. */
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
extern u8 St0b_wander_kind_2A_action_choices[];
extern u8 St0b_wander_kind_2A_fast_walk_choices[];
extern u8 St0b_wander_action_choices[];
extern u8 St0b_wander_fast_walk_choices[];
extern u8 St0b_wander_delays[];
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
        row = St0b_wander_kind_2A_action_choices;
        away = St0b_wander_kind_2A_fast_walk_choices;
        wait = St0b_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St0b_wander_action_choices;
        away = St0b_wander_fast_walk_choices;
        wait = St0b_wander_delays;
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
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: if f02 is 0x2A saves state in f360 and fAC in
 * f362 and sets state to 6, else sets state to 1; returns. Otherwise calls Actor_move_by_heading(rec, f44,
 * 0, 0), then clamps pos.x to f354.x +- f35C and pos.z to the halfword at +0x358 +- f35E: when
 * clamped, sets state to 5 and adds 0xA to the countdown (x: f64 = 0x1000 - f56, f366 = 2, f350;
 * z: f64 = (0x800 - f56) masked 0xFFF, the tail's f1E = 2, f8). Then sets the fix triple to pos <<
 * 16 and sets state to 1 when --f8 reaches 0. */
void Stg_wander_walk(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        if (rec->f02 == 0x2A) {
            u32 old = rec->state;

            rec->state = 6;
            rec->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            rec->f362 = (u8)rec->anim_id;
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
        /* NEEDED (formlint): reread `rec->f56` x4 cached in a new local of the field's own type: 11 differing lines, size 416 -> 412 B. */
        rec->f64 = 0x1000 - rec->f56;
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
    /* PS1-layout: halfword countdown at +0x350 (object loads with lhu against s16 StgRec.f350) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: saves state in f360 and fAC in f362, sets state
 * to 6 and fAC from Stg_near_stand_anim(f02). Else sets state to 1 when --f350 reaches 0, calls
 * Actor_move_by_heading(rec, f44, 0, 0) and adds 0x80 to f56 (masked 0xFFF). */
void Stg_wander_circle(StgRec *rec) {
    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        rec->f360 = rec->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        rec->f362 = (u8)rec->anim_id;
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

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * When the turn Bearing_step_toward_angle(f64, f56, 0x40) is 0, sets state to f366. Always adds the turn to
 * f56, masked 0xFFF. */
void Stg_wander_turn(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = rec->f366;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 to f56 + 0x800 (masked 0xFFF), fAC from Stg_near_walk_anim(f02), f366 to 1 and state to 5. */
void Stg_wander_turn_away(StgRec *rec) {
    rec->f64 = (rec->f56 + 0x800) & 0xFFF;
    rec->anim_id = Stg_near_walk_anim(rec->f02);
    rec->f366 = 1;
    rec->state = 5;
}

extern u32 St0b_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * Adds (s16)Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6) to f56, masked 0xFFF. When fA7 is
 * negative, sets fAC from Stg_near_stand_anim(f02) and decrements sub.cnt. When D_800987B0[0] is 0, sets
 * sub.cnt to 3, clears mask 0x04 of sub.flags and sets fAC from Stg_near_stand_anim(f02). */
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
 * Returns by sub.f2. Case 1 returns 1 when state is 4, 5 or 8, else 0. Case 3 returns 1 when state
 * is 4 or 5, else 0. Any other value returns 0. */
u8 Stg_near_face_skip_turn_back(StgRec *rec) {
    s32 s;

    switch (rec->sub.f2) {
    case 1:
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

extern u32 St0b_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

extern u32 St0b_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Saves f56 in sub.f4 and fAC in sub.f2, then calls Stg_player_in_front_box(rec, 0xFA, 0xC8). Nonzero: sets
 * fAC from Stg_near_stand_anim(f02), sub.f6 to the absolute value of Bearing_step_yaw(pos, player pos, f56,
 * 0x800) >> 3, increments sub.cnt and passes f0C on. Zero: sets sub.f6 to 1 when
 * Bearing_step_yaw(pos, player pos, f56, 0x20) is positive (else 0), fAC to 3 or 4 by the same test,
 * sub.cnt to 4 and passes f0C + 1 on. Finally calls Player_post_request(pos, 0, 0, that byte). */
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
 * When D_800987B0[0] is 0, clears mask 0x04 of sub.flags, sets fAC to 5 if sub.f6 is nonzero (else
 * 6) and increments sub.cnt. */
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
 * When fA7 is negative, sets fAC from Stg_near_stand_anim(f02) and then overwrites it with sub.f2, sets
 * mask 0x02 of sub.flags and sets f09 to f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
}

extern u32 St0b_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Saves f56 in sub.f4 and fAC in sub.f2, sets D_800B51B9 to 0x10 and D_800B51BA to 0, clears mask
 * 0x02 of the player's f00, and calls Camera_move_start_scene_hold with a vector of (pos.x, pos.y
 * - 0x30, pos.z), 0x100, Bearing_between_svec(pos, player pos) and D_800A396C + 0x6C. Then sets fAC from
 * Stg_near_stand_anim(f02), sub.f6 to the absolute value of Bearing_step_yaw(pos, player pos, f56, 0x800)
 * >> 3 and increments sub.cnt. */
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

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0, calls Player_post_request(pos, 0xD, 0, f0C) and increments sub.cnt. Always
 * adds (s16)Bearing_step_yaw(pos, player pos, f56, sub.f6) to f56, masked 0xFFF. */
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
 * Adds Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6) to f56, masked 0xFFF. Then, when D_800987B0[0]
 * is 0: clears mask 0x04 of sub.flags, adds 2 to sub.cnt, sets fAC from Stg_near_stand_anim(f02) and
 * calls Camera_move_end_scene_restore(). Else, when Game_work is 6, increments sub.cnt. */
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
 * When Game_work is 3, calls Moji_work_stop_all() and Moji_start_stage_message(0, 0xDC) and decrements
 * sub.cnt. */
void Stg_near_mode7_play_wait(StgRec *rec) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        rec->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * Takes the turn Bearing_step_toward_angle(sub.f4, f56, sub.f6). When it is 0 or mask 0x80 of f0D is set, and
 * Camera_is_blending() is 0: sets D_800B51B9 and D_800B51BA to 0, sets mask 0x02 of the player's f00,
 * fAC from sub.f2, mask 0x02 of sub.flags and f09 to f0D & 7. Always adds the turn to f56, masked
 * 0xFFF. */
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

extern u32 St0b_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0b_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC in sub.f2 and sets it to 8, increments sub.cnt, saves f56 in sub.f4, sets sub.f6 to
 * the absolute value of Bearing_step_yaw(pos, Player_work_pos, f56, 0x800) >> 3 and calls
 * Player_post_request(pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *rec) {
    StgSub *sub;
    u8 old = rec->anim_id;

    rec->anim_id = 8;
    rec->sub.cnt++;
    rec->sub.f4 = rec->f56;
    rec->sub.f2 = old;
    sub = &rec->sub;
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)rec->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Adds Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6) to f56, masked 0xFFF. When D_800987B0[0] is 0,
 * sets fAC to 9, clears mask 0x04 of sub.flags and increments sub.cnt. */
void Stg_near_mode8_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->anim_id = 9;
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * Takes the turn Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 is negative and (s16)turn is 0, sets
 * fAC from Stg_near_stand_anim(f02) and then overwrites it with sub.f2, sets mask 0x02 of sub.flags and
 * sets f09 to f0D & 7. Always adds (s16)turn to f56, masked 0xFFF. */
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

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * Only when the record at D_800B5334 is this record: sets its f09 from f02 (0x34 gives 6, 0x11
 * gives 7, 0x49 gives 8, else 4), sets sub.cnt to 0, sets mask 0x04 and clears mask 0x02 of
 * sub.flags. */
void Stg_near_selected_mode_set(StgRec *rec) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &rec->sub;
    if (obj == rec) {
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
 * Maps the low byte of kind to a small index: 0, 0x39 and 0x50 give 0, 0x11 gives 1, 0x2A gives 9,
 * 0x53 gives 8 or 9 from rand() & 1, anything else gives 8. */
s32 Stg_near_action_anim(s32 kind) {
    switch (kind & 0xFF) {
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
 * Returns 0 when kind is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St0b_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * Returns an s16 by the low byte of mode. When it is 1, returns St0b_near_walk_speeds[f02]. Otherwise returns
 * 0x40 when f02 is 0x2A, 0x140 when f02 is 5, else 0x180. */
s16 Stg_near_move_speed(StgRec *rec, s32 mode) {
    if ((u8)mode != 1) {
        /* NEEDED (formlint): reread `rec->f02` x3 cached in a new local of the field's own type: 5 differing lines. */
        if (rec->f02 == 0x2A) {
            return 0x40;
        }
        if (rec->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St0b_near_walk_speeds[rec->f02];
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

/* Stg_rowtab_create: takes a free object record (Pool_take_class20_actor; returns NULL when there is none) and sets it up as a table of rows. owner is the stage record
 * creating it (its byte +1 is copied to +0x8A of the new record); count_arg is the row count (1..6: 0 or more than 6 frees the record again with Pool_defer_class20_free and
 * returns NULL); first_word is the starting value of the first word of the entries. The new record gets state 1, the type bytes 0x12 and 2, the constants
 * 3, 0x3F, 0x2E808080 at +0x88, +0x89, +0x98 and, from table = record + 0x88, two arrays indexed by the row: the tag bytes, contiguous at table + 4 + row (all 7), and the
 * entry groups, 0x80 bytes apart from table + 0x14 + 0x80 * row, each of eight entries 0x10 apart. In every entry the first word is first_word + 8 * row and the bytes +4..+7
 * are cleared; the bytes +8..+15 are not written here. Returns the new record. Its callers and the reader of the table are not
 * identified yet, so the name says only what it builds. */
/* Builds a row table owned by the supplied stage record; returns NULL on failure.
 * The table callers and meaning of its tag bytes remain unidentified. */
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word) {
    u8 *rec;
    u8 *table;
    u8 *row_ptr;
    u8 *entry;
    u32 row_count;
    s32 row_idx;
    u32 entry_idx;

    rec = Pool_take_class20_actor();
    row_count = (u8)count_arg; /* NEEDED: removing (u8): 22 differing lines, 324 -> 340 B. */
    if (rec == NULL) {
        return NULL;
    }
    if (row_count == 0 || row_count >= 7) {
        Pool_defer_class20_free(rec);
        return NULL;
    }
    rec[0] = 1; /* PS1-layout: this record is not a StgRec; from +0x88 the tag bytes (+4, one per row) and the entry groups (+0x14, 0x80 bytes per row) are two separate arrays */
    rec[2] = 0x12;
    rec[3] = 2;
    rec[0x88] = 3; /* PS1-layout */
    rec[4] = 0;
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    rec[6] |= 0x20;
    /* Carry Q1 (2026-11-11): read owner before the may-alias rec stores. */
    rec[0x8A] = owner->f01; /* PS1-layout */
    table = rec + 0x88; /* PS1-layout */
    rec[0x8B] = count_arg; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(rec + 0x94) = 0; /* PS1-layout */
    row_idx = 0;
    if (row_count != 0) {
        do {
            *(&table[row_idx & 0xFF] + 4) = 7; /* NEEDED: removing this mask: 13 differing lines, same size. */ /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order */
            entry_idx = 0;
            row_ptr = table + (((row_idx & 0xFF) << 7) + 0x14); /* NEEDED: removing this mask: 21 differing lines, same size. */ /* PS1-layout */
            do {
                entry = row_ptr + ((entry_idx & 0xFF) << 4); /* NEEDED: removing this mask: 5 differing lines, 324 -> 320 B. */ /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = first_word; /* PS1-layout */
                entry[4] = 0;
                entry[5] = 0;
                *(s16 *)(entry + 6) = 0;
            } while ((entry_idx & 0xFF) < 8); /* NEEDED: removing this mask: 4 differing lines, 324 -> 320 B. */
            row_idx += 1;
            first_word += 8;
        } while ((row_idx & 0xFF) < row_count); /* NEEDED: removing this mask: 4 differing lines, 324 -> 320 B. */
    }
    return rec;
}

/* Allocates a record with Pool_take_class20_actor (NULL if that fails). For kind 0, 1 or 3 it sets up a row table at +0x88: constants by kind, the
 * actor's f01, and 8 entries per row whose first word is entry_val, plus 8 for each further row; any other kind releases the record with
 * Pool_defer_class20_free and returns NULL. Returns the record. */
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, s32 entry_val) {
    u8 *rec;
    u8 *table;
    u8 *row;
    u8 *entry;
    u8 row_idx; /* narrow counters: the asm masks both with andi 0xff at each use */
    u8 entry_idx;

    rec = Pool_take_class20_actor();
    if (rec == NULL) {
        return NULL;
    }
    table = rec + 0x88; /* PS1-layout */
    rec[0] = 1; /* PS1-layout */
    rec[2] = 0x12; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    rec[3] = kind; /* PS1-layout */
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    switch (kind) {
    case 0:
        rec[0x88] = 0; /* PS1-layout */
        rec[0x8B] = 3; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
        break;
    case 1:
        rec[0x88] = 1; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    case 3:
        rec[0x88] = 4; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 2; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    default:
        Pool_defer_class20_free(rec);
        return NULL;
    }
    table[1] = 0x3F; /* PS1-layout */
    table[2] = actor->f01; /* PS1-layout */
    row_idx = 0;
    *(u32 *)(table + 0xC) = 0; /* PS1-layout */
    if (table[3] != 0) { /* PS1-layout */
        do {
            *(table + row_idx + 4) = 7; /* PS1-layout; NEEDED form: table[row_idx + 4] swaps the addu operands (1 line off) */
            entry_idx = 0;
            row = table + ((row_idx << 7) + 0x14); /* PS1-layout */
            do {
                entry = row + (entry_idx << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = entry_val;
                entry[4] = 0; /* PS1-layout */
                entry[5] = 0; /* PS1-layout */
                *(s16 *)(entry + 6) = 0; /* PS1-layout */
            } while (entry_idx < 8);
            row_idx += 1;
            entry_val += 8;
        } while (row_idx < table[3]); /* PS1-layout */
    }
    return rec;
}

/* Stores value & 0x3F in the byte f89. */
/* Stores the low six bits of value in f89. */
void Stg_set_f89_low6(StgRec89 *rec, s32 value) {
    rec->f89 = value & 0x3F;
}

extern u32 St0b_spark_group_kinds[];
/* Calls the function at St0b_spark_group_kinds[f03](rec, rec + 0x88). */
void Stg_spark_class_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn2, St0b_spark_group_kinds[rec->f03])(rec, (s32 *)((u8 *)rec + 0x88) /* PS1-layout: the row block past f88 */);
}

void Stg_spark_entry_step_and_draw(StgRec *arg0, s32 arg1, s32 arg2);
extern s16 D_800C1B6C;
extern u16 D_800C1B6E;

/* Derives count from the s16 at D_800C1B6E (m) and the s16 at D_800C1B6C: 3 when m / 4 is at least
 * that value, else 2 when m / 2 is, else 1 when (m / 4) * 3 is, else 0. For each i below count,
 * calls Stg_spark_entry_step_and_draw(counters, i, j) for j below n, where n is the byte at counters + 4 + i shifted right
 * by 3, then increments that byte when it is below 0x40. */
void Stg_spark_groups_step_by_health(StgRec *unused, s32 *counters) {
    s32 m;
    s32 q;
    u8 i; /* matching: byte-sized i, j and n, separately from count (widening i/j changes 45 listing lines and the size, widening n four); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;
    u8 count; /* narrow like the original's byte counter: a u32 count swaps s3/s4 and the temp register of q * 3 */

    m = (s16)D_800C1B6E;
    q = m / 4;
    if (q >= D_800C1B6C) {
        count = 3;
    } else if (m / 2 >= D_800C1B6C) {
        count = 2;
    } else {
        count = (q * 3) >= D_800C1B6C;
    }
    i = 0;
    if (count != 0) {
        do {
            n = *((u8 *)counters + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw((StgRec *)counters, i, j);
            }
            if (*((u8 *)counters + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)counters + i + 4) += 1; /* PS1-layout */
            }
            i++;
        } while ((u32)i < count); /* unsigned compare of the narrow count (sltu) */
    }
}
