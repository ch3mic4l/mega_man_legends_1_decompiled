/* st0b (ST0B.BIN): STAGE_LAKE_JYUN, the game's save label "Lake Jyun" (docs/stages.md). */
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
#include "ovl/stgrect.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "stagedata.h"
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

void Stg_fx_spawn_kind5_at_pos(void *rec);

void St0b_free_multi_part_actor_and_child(StgRec *rec);

void Scene_advance_script_record(void);

void Pool_defer_classC0_free(u8 *rec);

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class20_free(u8 *rec);
u8 *Scene_spawn_record(u8 *spawn_record);
extern u8 St0b_boat_arrival_second_spawn_record[];

extern u8 St0b_pool_20_handler_rows[];
extern u8 St0b_pool_40_handler_rows[];
extern u8 St0b_pool_60_handlers[];
extern u8 St0b_effect_kind_handlers[];
extern u8 St0b_pool_C0_handlers[];
extern u8 St0b_pool_E0_handlers[];
/* Stores the addresses of St0b_pool_20_handler_rows, St0b_pool_40_handler_rows, St0b_pool_60_handlers, St0b_effect_kind_handlers, St0b_pool_C0_handlers and St0b_pool_E0_handlers into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St0b_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St0b_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St0b_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St0b_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St0b_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St0b_pool_E0_handlers);
}

void St0b_reset_spawn_tracking_and_entry_word(void);
extern u32 St0b_entry_backdrop_lists[], St0b_entry_spawn_lists[], St0b_entry_scratchpad50_words[], St0b_entry_environment_indices[];
extern u8 St0b_entry_environment_records[], St0b_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B88;
extern s8 D_800C356D;
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st0b's copy of the family in the st0f..st1e overlays): the entry's rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and
 * its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list; D_800B55FE is set to 1, and if D_800C1B88 is set D_800C1B89
 * becomes 8 and D_800C1B8A 0; then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step St0b_reset_spawn_tracking_and_entry_word follow. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry, rec;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St0b_entry_backdrop_lists[D_800C1B61[0]]));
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
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (D_800C1B88 != 0) {
        D_800C1B89[0] = 8;
        D_800C1B8A[0] = 0;
    }
    extra = &St0b_entry_scratchpad50_words[entry];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St0b_entry_spawn_lists[entry]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St0b_environment_blocks[St0b_entry_environment_indices[rec] * 8], &St0b_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    St0b_reset_spawn_tracking_and_entry_word();
}

void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;

/* Calls Scene_clear_spawned_actor_tracking() and sets D_800989FC = 0. */
void St0b_reset_spawn_tracking_and_entry_word(void) {
    Scene_clear_spawned_actor_tracking();
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St0b_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls a handler: the table St0b_area_handler_rows[D_800C1B62[0]] is indexed by the signed byte D_800C1B61, and the handler gets the record D_800989F8.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St0b_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

s32 Sce_flag_test(u32 flag);

/* Use flag 0x1C to select the wait for flag 0x1B or 0x1F.
 * Start the corresponding transition and retire the handler. */
void St0b_step_lake_flag_transition(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        if (Sce_flag_test(0x1C) == 0) {
            scene->f04 = 1;
        } else {
            scene->f04 = 2;
        }
        return;
    case 1:
        if (Sce_flag_test(0x1B) != 0) {
            Scene_start_transition(0x21);
            scene->f04 = 0xFF;
        }
        return;
    case 2:
        if (Sce_flag_test(0x1F) != 0) {
            Scene_start_transition(0x26);
            scene->f04 = 0xFF;
        }
        return;
    }
}

/* Lake Jyun transition table St0b_area5_entry_handlers[3] (after St0b_step_lake_flag_transition at [2]). While its step byte f05 is 0,
 * waits for scene flag 0x1D, then starts transition 0x23 (Scene_start_transition) and marks the step 0xFF (done). */
void St0b_step_lake_flag_1D_transition(StgRec *area) {
    if (area->f05 == 0 && Sce_flag_test(0x1D) != 0) {
        Scene_start_transition(0x23);
        area->f05 = 0xFF;
    }
}

void Scene_spawn_list(void *);
extern u8 St0b_entry_2_spawn_list[];
extern u8 St0b_area_6_entry_2_flag_54_clear_spawn_list[];

/* Lake Jyun battle setup in St0b_area6_entry_handlers[2]. Selects an actor list
 * using flags 0x27 and 0x54. If the scene is pending, waits for
 * flag 0x29 before requesting scene 0x27. */
void St0b_step_lake_battle_setup(StgRec *rec) {
    s32 phase = rec->f04; /* signed local: the original compares with slti, not sltiu; the if chain (no jump table) follows the asm order */

    if (phase != 1) {
        if (phase >= 2) {
            return;
        }
        if (phase != 0) {
            return;
        }
        if (Sce_flag_test(0x27) != 0) {
            Scene_spawn_list(Sce_flag_test(0x54) != 0 ? St0b_entry_2_spawn_list : St0b_area_6_entry_2_flag_54_clear_spawn_list);
            rec->f04 = 0xFF;
        } else {
            Scene_spawn_list(St0b_entry_2_spawn_list);
            if (Sce_flag_test(0x29) != 0) {
                rec->f04 = 0xFF;
            } else {
                rec->f04 = 1;
            }
        }
    } else {
        if (Sce_flag_test(0x29) != 0) {
            Scene_start_transition(0x27);
            rec->f04 = 0xFF;
        }
    }
}

/* When f04 is 0: Scene_spawn_list(St0b_entry_2_spawn_list) and f04 = 0xFF. */
void St0b_spawn_list_set_FF_97D4_2(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0b_entry_2_spawn_list);
        rec->f04 = 0xFF;
    }
}

extern u32 St0b_lake_entry_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St0b_lake_entry_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St0b_lake_entry_scene_phases[obj->f04])(obj);
}

void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32 file);
s32 Cd_is_busy(void);
void Fade_start_task(u32);
void Pool_apply_flags(s32 a, s32 b);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
s32 Actor_end_check(u8 *);
void Pool_defer_class40_free(u8 *rec);
void St0b_load_lake_stage_request_placed(s32, s32);
void Stg_draw_color_overlay_a(u8 r, u8 g, u8 b, u16 t);
extern s16 Fade_timer;
extern u8 St0b_scene_overlay_level;
extern u8 St0b_lake_entry_scene_spawn_records[];
extern u32 D_800BC7F0;
extern u8 St0b_lake_entry_scene_camera_commands[];
extern u8 St0b_lake_entry_scene_after_load_camera_commands[];
extern u8 St0b_lake_entry_scene_cues[];
extern u8 St0b_lake_entry_scene_after_load_cues[];

/* Starts the Lake Jyun entry load and prepares the player and linked object. Advances when disc
 * and stage setup finish. */
void Stg_step_lake_entry_cd(StgRec *rec) {
    PL_WORK *pl;
    StgRec *obj;

    pl = (PL_WORK *)Player_work;
    switch (rec->f05) {
    case 0:
        Pool_apply_flags(0x7E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        rec->state = 0x80;
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        D_800BC7F0 = PS1_A(&St0b_lake_entry_scene_camera_commands);
        ((StgHdlRec *)rec)->script_record = PS1_A(&St0b_lake_entry_scene_cues); /* PS1-layout */
        Scene_spawn_record(St0b_lake_entry_scene_spawn_records);
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 9;
        obj->state = 0;
        St0b_load_lake_stage_request_placed(0, 0);
        rec->f05++;
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 |= 1;
            pl->fBD |= 0x10;
            rec->f05++;
        }
        break;
    case 2:
        Fade_start_task(2);
        Cd_enqueue_6(0x7D);
        rec->f05++;
        break;
    case 3:
        if ((Fade_timer == 0) && (Cd_is_busy() == 0)) {
            Cd_enqueue_4_id(0x2000000D);
            Pool_defer_class40_free(PS1_P(u8, rec->f24));
            Scene_spawn_record(St0b_lake_entry_scene_spawn_records);
            Scene_spawn_record(St0b_lake_entry_scene_spawn_records + 0x14);
            Scene_spawn_record(St0b_lake_entry_scene_spawn_records + 0x28);
            rec->f05++;
        }
        break;
    case 4:
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(&St0b_lake_entry_scene_after_load_camera_commands);
            ((StgHdlRec *)rec)->script_record = PS1_A(&St0b_lake_entry_scene_after_load_cues); /* PS1-layout */
            rec->f05 = 0;
            rec->state &= 1;
            rec->f04++;
        }
        break;
    }
    Stg_draw_color_overlay_a(St0b_scene_overlay_level, St0b_scene_overlay_level, St0b_scene_overlay_level, 2);
    if (Scene_check_skip_request() != 0) {
        rec->state |= 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* When f08 is 0xFF: Fade_start_task(0x14), f05 = 0, f04++. Else it calls the handler at fA4[1]; when Scene_check_skip_request() is not 0 or state is 1: Fade_start_task(8), f05 = 0, f04++.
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

void Cd_enqueue_2(s32, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *actor);
extern u8 D_800A395C;
extern u8 Player_work_carry;

/* While Fade_timer is 0, steps by f05. 0: Cd_enqueue_2(0, 1, 0), Pool_apply_flags(0x7E, 0x80), Cd_enqueue_6(0x7E), f05++. 1: when Cd_is_busy() is 0: Fog_first_setup(), f05++.
 * 2: D_800A395C = 1, Camera_reset_to_player(), Actor_work_clear(Player_work), Player_work_carry = 0, mask 3 of the player's byte 0 set, f05++. 3: St0b_load_lake_stage_request_placed(1, 2) and f00 = 0.
 * When state is not 0 it ends with Camera_step_scene_script() and Scene_step_script_record(). */
void St0b_step_lake_stage_reload_request(StgRec *rec) {
    if (Fade_timer == 0) {
        switch (rec->f05) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            Pool_apply_flags(0x7E, 0x80);
            Cd_enqueue_6(0x7E);
            goto advance;
        case 1:
            if (Cd_is_busy() == 0) {
                Fog_first_setup();
                goto advance;
            }
            break;
        case 2:
            D_800A395C = 1;
            Camera_reset_to_player();
            Actor_work_clear(Player_work);
            Player_work_carry = 0;
            ((PL_WORK *)Player_work)->f00 |= 3;
        advance:
            rec->f05 = rec->f05 + 1;
            break;
        case 3:
            St0b_load_lake_stage_request_placed(1, 2);
            rec->f00 = 0;
            break;
        }
    }
    if (rec->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}


/* Draw and decrement the grayscale scene overlay while its level
 * is nonzero. At scene frame 0x64, reset the linked actor cue byte. */
void St0b_step_scene_overlay_fade(StgHdlRec *scene) {
    if (St0b_scene_overlay_level != 0) {
        Stg_draw_color_overlay_a(St0b_scene_overlay_level, St0b_scene_overlay_level, St0b_scene_overlay_level, 2);
        St0b_scene_overlay_level -= 1;
    }
    if (((StgRec *)scene)->f10 == 0x64) {
        PS1_P(StgRec, ((StgRec *)scene)->f24)->f0D = 0;
    }
}

/* By f10. 0: the record at f24 gets f09 = 2, state = 0, f0D = 0. 0x28: f0D of the record at f28 = 0. 0x32: f0D of the record at f2C = 0. */
void St0b_cue_mode_2_then_clear_f0D_at_28_32(StgHdlRec *h) {
    StgRec *child;

    switch (((StgRec *)h)->f10) {
    case 0:
        child = PS1_P(StgRec, ((StgRec *)h)->f24);
        child->f09 = 2;
        child->state = 0;
        child->f0D = 0;
        return;
    case 0x28:
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
        return;
    case 0x32:
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 0;
        return;
    }
}


/* When f10 is 0: Pool_defer_class40_free on the records at f24 and f28, Pool_defer_class20_free on the record at f2C, then St0b_load_lake_stage_request_placed(0, 2). */
void St0b_cue_release_actors_and_reload_stage(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, rec->f24));
        Pool_defer_class40_free(PS1_P(u8, rec->f28));
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        St0b_load_lake_stage_request_placed(0, 2);
    }
}

/* Lake Jyun scene slot 3 emits a pair of kind 1, subtype 5 effects at
 * tick 0x1E. They share X and Y and have separate Z positions. */
void Stg_emit_lake_scene_effect_pair(StgHdlRec *handler) {
    StgRec *scene = (StgRec *)handler;
    StgFx *fx;

    if (scene->f10 == 0x1E) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = -0x1068;
            fx->f1E = -0x1CF;
            fx->f0D = 0;
            fx->f20 = -0x15EF;
        }
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = -0x1068;
            fx->f1E = -0x1CF;
            fx->f0D = 0;
            fx->f20 = -0x1630;
        }
    }
}

extern u8 St0b_lake_entry_scene_cue_spawn_records[];

/* When f10 is 0: Scene_spawn_record at St0b_lake_entry_scene_cue_spawn_records, +0x14, +0x28, +0x3C and +0x50. */
void St0b_cue_spawn_five_entries(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f10 == 0) {
        Scene_spawn_record(St0b_lake_entry_scene_cue_spawn_records);
        Scene_spawn_record(St0b_lake_entry_scene_cue_spawn_records + 0x14);
        Scene_spawn_record(St0b_lake_entry_scene_cue_spawn_records + 0x28);
        Scene_spawn_record(St0b_lake_entry_scene_cue_spawn_records + 0x3C);
        Scene_spawn_record(St0b_lake_entry_scene_cue_spawn_records + 0x50);
    }
}


/* When f10 is 0: Pool_defer_class40_free on the record at f28, Pool_defer_class20_free on the records at f2C, f30, f34 and f38, St0b_load_lake_stage_request_placed(0, 0), f06 = 0. While f06 is 0: Scene_spawn_record at
 * St0b_lake_entry_scene_spawn_records, +0x14 and +0x28; byte 9 and byte 10 of the f24 record = 3 and 0, of the f28 record = 2 and 0, of the f2C record = 0 and 0; f06++. */
void St0b_cue_release_five_and_spawn_three_actors(StgHdlRec *h) {
    u8 *p;
    u8 *q;

    if (((StgRec *)h)->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, ((StgRec *)h)->f28));
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f2C));
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f30));
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f34));
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38));
        St0b_load_lake_stage_request_placed(0, 0);
        ((StgRec *)h)->f06 = 0;
    }
    if (((StgRec *)h)->f06 == 0) {
        Scene_spawn_record(St0b_lake_entry_scene_spawn_records);
        p = PS1_P(u8, ((StgRec *)h)->f24);
        p[9] = 3;
        p[10] = 0;
        Scene_spawn_record(St0b_lake_entry_scene_spawn_records + 0x14);
        p = PS1_P(u8, ((StgRec *)h)->f28);
        p[9] = 2;
        p[10] = 0;
        Scene_spawn_record(St0b_lake_entry_scene_spawn_records + 0x28);
        q = PS1_P(u8, ((StgRec *)h)->f2C);
        q[9] = 0;
        q[10] = 0;
        ((StgRec *)h)->f06 = ((StgRec *)h)->f06 + 1;
    }
}

/* When f10 is 0xA: f0D of the record at f28 = 0. */
void St0b_cue_clear_f0D_at_0A(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f10 == 0xA) {
        PS1_P(StgRec, rec->f28)->f0D = 0;
    }
}

/* When f10 is 0: the record at f24 gets f09 = 5 and state = 0; the record at f28 gets f09 = 4. */
void St0b_cue_set_two_actor_modes(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 5;
        child->state = 0;
        PS1_P(StgRec, rec->f28)->f09 = 4;
    }
}

/* The record at f24 gets state = 0 and f09 = 6 when f10 is 0, 7 when f10 is 0x50, 8 when f10 is 0x104. */
void St0b_step_lake_entry_actor_modes(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *obj;

    switch (rec->f10) {
    case 0:
        obj = PS1_P(StgRec, rec->f24); /* formlint: reread `rec->f24` x3 cached in a new local of the field's own type would give 6 differing lines, 108 -> 104 B */
        obj->f09 = 6;
        obj->state = 0;
        break;
    case 0x50:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 7;
        obj->state = 0;
        break;
    case 0x104:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 8;
        obj->state = 0;
        break;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 5 and state = 0. */
void St0b_cue_child_mode_5(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f28);
        child->f09 = 5;
        child->state = 0;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Fills the stage request (Stg_req at Stage_request) for Lake Jyun like St0b_load_lake_stage_request: mode -1, stage 0xB,
 * the given entry, b15 = 0, branch bytes b18/b19 = 0xFF. When `placed` is non-zero the destination is (0xA00, -0x262,
 * -0x2000) with angle 0x600; otherwise destination and angle are 0. The lake callbacks in lake_entry_scenes.c pass (0, 0), (0, 2), (1, 2). */
void St0b_load_lake_stage_request_placed(s32 placed, s32 entry) {
    D_800C356C = -1;
    Stage_request_stage = 0xB;
    Stage_request_entry = entry;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    if (placed != 0) {
        D_800C3560 = 0xA00;
        D_800C3562 = -0x262;
        D_800C3564 = -0x2000;
        D_800C356A = 0x600;
        return;
    }
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
/* main's Scene_draw_color_overlay is the same code (st0b has a second copy, Stg_draw_color_overlay_b).
 * Draws a full-screen tile with the colour (r, g, b): a semi-transparent TILE at x0 = y0 = 0, 0x140 by 0xF0, taken from the primitive pointer at scratchpad 0x70, followed by a
 * DR_MODE packet whose mode word is (t << 5) | 0xF. The pointer advances by 0x50 and both packets are added to the ordering table of D_80098934[0]. */
void Stg_draw_color_overlay_a(u8 r, u8 g, u8 b, u16 t) {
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

extern u32 St0b_boat_arrival_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St0b_boat_arrival_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St0b_boat_arrival_scene_phases[obj->f04])(obj);
}
