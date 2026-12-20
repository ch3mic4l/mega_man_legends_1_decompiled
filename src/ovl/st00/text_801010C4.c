/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "gte.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stgscroll.h"
#include "actoranim.h"
#include "stgqueue.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
extern u32 St00_anim_handlers[], St00_descent_shake_state_handlers[], St00_attachment_transform_mode_handlers[], St00_vertical_jitter_state_handlers[], St00_vertical_jitter_mode_handlers[], St00_matrix_motion_mode_handlers[], St00_z_motion_mode_handlers[], St00_fall_land_mode_handlers[], St00_texture_scroll_state_handlers[], St00_texture_scroll_mode_handlers[], St00_attachment_subtype_handlers[], St00_anim_script_switch_handlers[], D_8011C48C[];
extern u32 D_800C4C88[]; /* the main EXE's table of stage-object record addresses */
void Stg_dispatch_subtype(StgRec *);
void St00_spawn_effect_random_x(StgRec *);
void St00_init_object_unit_scale(StgRec *);
extern u16 D_8011CDA8[];
extern u32 D_8011CDC0[], D_8011CDC4[];
extern u8 D_8011CDCC[], D_8011CDCD[], D_8011CDCE[], D_8011CDCF[];
extern u32 St00_spin_matrix_state_handlers[], St00_pulse_fx_child_handlers[], St00_pulse_fx_source_handlers[], St00_jittered_sprite_child_handlers[], St00_jittered_sprite_source_handlers[], St00_sequence_b_scripts[], St00_sequence_a_scripts[], St00_published_scene_actor_mode_handlers[], D_8011C47C[];
extern volatile u32 St00_sequence_b_cursor; /* a stored address (u32 slot) */
extern u16 St00_sequence_b_tick_count;
extern volatile u32 St00_sequence_a_cursor; /* stored address (u32 slot) */
extern u16 St00_sequence_a_tick_count;
typedef struct { u8 id; u8 pad1; s16 ticks; } StgSeq; /* PS1-layout, 4 bytes */
PS1_LAYOUT(StgSeq, 4);
extern u32 St00_pool_20_handler_rows[], St00_pool_40_handler_rows[], St00_pool_60_handlers[], St00_effect_kind_handlers[], St00_pool_C0_handlers[], St00_pool_E0_handlers[];
typedef struct {
    u16 flag;
    u8 val;
    u8 pad3;
} Ent4;
extern Ent4 St00_event_transitions[]; /* the flag 0xFFFF ends the list */
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Table_lookup_entry_stage(u8 *, u8 *);
extern u32 St00_anim_scripts_b[], D_8011CF2C; /* the animation script addresses */
extern u8 St00_texture_frame_u[], St00_texture_frame_v[]; /* byte pairs: the u/v base of the six rounds of St00_step_model_texture_frames */
u8 *Model_table_entry(u32, u32);
extern u32 St00_anim_scripts[]; /* the second animation script table (Stg_anim_start) */
void Pool_defer_classC0_free(u8 *arg0);
s32 Stg_anim_advance(StgAnim *);
void Stg_anim_palette_step(StgAnim *);
extern u16 St00_anim_palette_bases[], St00_anim_palette_counts[], St00_anim_palette_fades[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void Stg_anim_palette16_step(StgAnim *);
void Memory_copy_blocks32(void *, void *, s32);
extern u16 St00_anim_palette16_slots[], St00_anim_palette16_fade_flags[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 Stg_anim_advance_b(StgAnim *);
typedef struct { u16 scene_key, trigger_frame, sequence_index; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 Scene_script_second_selector_frames;
void Stg_start_sequence_a(StgRec *, s32);
void Stg_step_sequences_ab(StgRec *);
extern s32 St00_pulse_effect_steps[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pool_id; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern u8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
extern u32 St00_sequence_a_triggers[], St00_sequence_b_triggers[];
extern u32 St00_sequence_a_trigger_cursor, St00_sequence_b_trigger_cursor; /* stored addresses (u32 slots) */
void Stg_step_sequence_triggers_ab(StgRec *);
void St00_step_effect_piece_emitter(StgRec *);
void St00_step_drifting_effect_piece(StgRec *);
void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void St00_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
extern u32 Pool_player_in_use;
extern u32 St00_entry_backdrop_lists[], St00_entry_spawn_lists[], St00_entry_scratchpad50_words[], St00_entry_environment_records[], St00_entry_environment_indices[], St00_environment_blocks[], St00_entry_map_rows[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Sce_flag_set(u32);
void Backdrop_load_layers(u32 *);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
extern u32 D_800BC7F0;
extern u32 St00_title_camera_commands[], St00_title_spawn_records[], St00_title_scene_cues[];
extern u8 D_8011B377[];
void Camera_init_scene_motion(s32, s32, s32);
extern s16 Fade_timer;
extern s8 D_800C356C[], D_800C3570[];
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern u8 D_800C3571[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 Cd_is_reading(void);
void Fade_start_task(u32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Scene_check_skip_request(void);
void Sce_flag_clear(u32);
void Stg_install_kind_handlers(void);
void Stg_entry_setup(void);
void St00_start_transition_from_event(void);
/* A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void Stg_draw_color_overlay(u8 r, u8 g, u8 b, u16 t);
void Title_step_intro_cue_00_overlay_and_actor_modes(TitleCtl *c);
void St00_step_title_cue_01_reset_actors(TitleCtl *c);
void St00_step_intro_cue_02_slot0_mode_2(TitleCtl *c);
void St00_idle_intro_cue_03(TitleCtl *c);
void Title_cue_reset_actor_state(TitleCtl *c);
void St00_step_title_cue_05_place_actor(TitleCtl *c);
void St00_step_intro_cue_06_slot0_mode_3_and_effect(TitleCtl *c);
extern s8 D_800A2D0B;
void Title_step_intro_cue_07_advance_actor_modes(TitleCtl *c);
void St00_step_title_cue_08_lower_actor(TitleCtl *c);
void St00_step_intro_cue_09_slot2_mode_2(TitleCtl *c);
void St00_step_title_actor_cues(TitleCtl *c);
void St00_cue_main_object_mode_A(TitleCtl *c);
void St00_cue_scene_object_modes(TitleCtl *c);
void St00_step_intro_cue_10_slot0_mode_C_shift_z(TitleCtl *c);
void St00_step_title_sprite_effects(TitleCtl *c);
void Title_cue_reset_actor_state_b(TitleCtl *c);
void St00_step_intro_cue_13_slot0_mode_B(TitleCtl *c);
/* Title controller state 5: sets up the 16 records of St00_title_spawn_records (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at St00_title_scene_cues. */
void St00_init_title_scene_records(TitleCtl *c);
void St00_step_cue_callback_with_scroll_sway(TitleCtl *c);
/* Scene mode 1's handler: slot 1 of main's scene-mode table Scene_mode_handlers, which Scene_step_transition calls each frame with the
 * scene record D_800C4C48. docs/emulator.md's flag watch shows it running there: state 7 clears 0x604 (ra 801012E0) and then
 * the scene's done flag 0x381 (0x380 + mode) is set, logged at the tutorial's end. A controller for CD request 3, states 0..7.
 * State 7 hands the game over: it sets the work bytes of main's D_800C3560 block, clears scene flag 0x604 and queues a CD request. In
 * states 6 and 7 the full-screen tile Stg_draw_color_overlay is drawn while St00_title_overlay_enabled is set. */
void St00_step_scene_01(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (Fade_timer == 0) {
            ctl->state++;
        }
        return;
    case 1:
        if (Actor_end_check(Player_work) != 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            ctl->state++;
        }
        return;
    case 2:
        Sound_stop_used_slots();
        Cd_enqueue_4_id(0x20000003);
        ctl->state++;
        return;
    case 3:
        if (Cd_is_reading() != 0) {
            ctl->countdown = 0x37;
            ctl->state++;
        }
        return;
    case 4:
        if (--ctl->countdown == 0) {
            ctl->state++;
            Fade_start_task(2);
        }
        return;
    case 5:
        St00_init_title_scene_records(ctl);
        ctl->state++;
        return;
    case 6:
        St00_step_cue_callback_with_scroll_sway(ctl);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (Fade_timer == 0) {
            if ((ctl->second_selector == 0x13 && ctl->record_frames == 0x2C) || Scene_check_skip_request() != 0) {
                Fade_start_task(10);
                ctl->state++;
            }
        }
        break;
    case 7:
        St00_step_cue_callback_with_scroll_sway(ctl);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (Fade_timer == 0) {
            D_800C356C[0] = 2;
            Stage_request_entry = 1;
            D_800C3560[0] = 0xB06;
            D_800C3562[0] = -1;
            D_800C3564[0] = -0x12E1;
            Stage_request_stage = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            D_800C3570[0] = 2;
            Sce_flag_clear(0x604);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
            ctl->active = 0;
            Cd_enqueue_2(0, 1, 0);
        }
        break;
    default:
        return;
    }
    if (St00_title_overlay_enabled != 0) {
        Stg_draw_color_overlay(St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode);
    }
}

/* Title controller: at its counter f10 == 0 the object gets f15E = 0x2108; at 0x14A the records f2C and obj2 get f0C = 1; at 0x1AE the
 * object takes f09 = 1 and state 0; at 0x1B8 its f0B = 1; at 0x1EF the records f2C and obj2 get f0C = 2; at 0x219 the object takes f09 = 2
 * and state 0. */
/* FAKEMATCH(frame-pad, edited body): inherited unused 8-byte frame slot; siblings St00_scaling_object_step_toward_10_percent, St00_scaling_object_step_toward_100_percent and Stg_step_jittered_sprite are in st00/text_80111718.c (refused for MATCHING by the 2026-11-07 ruling); edited after promotion by the m7-frenb1 SceneRec retype (obj/f2C/obj2 -> slots[0]/[2]/[3]), byte-identical (m7-frenb1fix2). */
void Title_step_cue_00_timed_actor_modes(TitleCtl *c) {
    StgRec *obj = PS1_P(StgRec, c->slots[0]);
    /* unused frame slot shared with the sibling functions St00_scaling_object_step_toward_10_percent, St00_scaling_object_step_toward_100_percent, Stg_step_jittered_sprite (in other st00 source files): the same 8 B frame, registers saved at sp+none, unused local area sp+0..7 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger than the C needs */

    /* NEEDED (formlint): caching f10 changes 23 lines, 184 -> 168 B. */
    if (c->record_frames == 0) {
        obj->f15E = 0x2108;
    }
    if (c->record_frames == 0x14A) {
        StgRec *a = PS1_P(StgRec, c->slots[2]); /* NEEDED (formlint): caching f2C changes 35 lines, 184 -> 176 B; caching obj2 changes 37 lines, 184 -> 172 B. */
        StgRec *b = PS1_P(StgRec, c->slots[3]);

        b->f0C = 1;
        a->f0C = 1;
    }
    if (c->record_frames == 0x1AE) {
        obj->f09 = 1;
        obj->state = 0;
    }
    if (c->record_frames == 0x1B8) {
        obj->f0B = 1;
    }
    if (c->record_frames == 0x1EF) {
        StgRec *a = PS1_P(StgRec, c->slots[2]); /* NEEDED (formlint): caching f2C changes 35 lines, 184 -> 176 B; caching obj2 changes 37 lines, 184 -> 172 B. */
        StgRec *b = PS1_P(StgRec, c->slots[3]);

        b->f0C = 2;
        a->f0C = 2;
    }
    if (c->record_frames == 0x219) {
        obj->f09 = 2;
        obj->state = 0;
    }
}



/* Title controller: at its counter 0 the record f28 gets mask 0x02 set in f00 and the object takes f09 = 3 and state 0; at 0x82 the records
 * f2C and obj2 get f0C = 1. */
void Title_step_cue_01_actor_modes(TitleCtl *c) {
    StgRec *a; /* both records are loaded (f2C first) before the stores, as in the original; direct stores change the load order */
    StgRec *b;

    if (c->record_frames == 0) {
        /* c->obj is re-read for each store, as in the original; caching it shrinks the function (112 -> 100 bytes) */
        PS1_P(StgRec, c->slots[1])->f00 |= 2;
        PS1_P(StgRec, c->slots[0])->f09 = 3;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
    if (c->record_frames == 0x82) {
        a = PS1_P(StgRec, c->slots[2]);
        b = PS1_P(StgRec, c->slots[3]);
        b->f0C = 1;
        a->f0C = 1;
    }
}


/* Title controller: at its counter 0 the object takes f09 = 4 and state 0. */
void St00_step_scene2_cue_02_slot0_mode_4(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[0])->f09 = 4; /* the field is re-read at each use, as in St00_step_scene2_cue_03_slot0_mode_5 below */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Title controller: at its counter 0 the sprite object takes f09 = 5 and state 0. */
void St00_step_scene2_cue_03_slot0_mode_5(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[0])->f09 = 5; /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* On the first frame of cue 0x04, set slot 1 to its fixed
 * position and set its colour to 0x4210. */
void Title_step_cue_04_position_actor(TitleCtl *scene) {
    StgRec *actor;

    if (scene->record_frames == 0) {
        actor = PS1_P(StgRec, scene->slots[1]);
        actor->f1C = 0x01F40000;
        actor->f20 = 0xE3FF0000;
        actor->f24 = 0x01800000;
        actor->f15E = 0x4210;
    }
}

/* On the first frame of cue 0x05, take a free effect record.
 * Initialize kind 1, subtype 5, and the cue position when
 * a slot is available. */
void Title_step_cue_05_spawn_effect(TitleCtl *scene) {
    StgFx *effect;

    if (scene->record_frames == 0) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != 0) {
            effect->flag = 1;
            effect->kind = 5;
            effect->f0C = 5;
            effect->f0E = 2;
            effect->f1C = 0x1F4;
            effect->f1E = -0x1D50;
            effect->f0D = 0;
            effect->f20 = 0xEC;
        }
    }
}


/* Title controller: at its counter 0 the object takes f09 = 6 and state 0. */
void St00_cue_actor_mode_6(TitleCtl *c) {
    if (c->record_frames == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[0])->f09 = 6;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Set slot 0 heading to 0x800 and start mode 7 on entry.
 * Start slot 1 in mode 1 at frame 0x2D. */
void Title_step_cue_07_turn_and_advance_actors(TitleCtl *scene) {
    StgRec *actor;

    /* NEEDED: caching scene->f10 changes 6 listing lines (80 -> 76 B). */
    if (scene->record_frames == 0) {
        actor = PS1_P(StgRec, scene->slots[0]);
        actor->f56 = 0x800;
        actor->f09 = 7;
        actor->state = 0;
    }
    if (scene->record_frames == 0x2D) {
        actor = PS1_P(StgRec, scene->slots[1]);
        actor->f09 = 1;
        actor->state = 0;
    }
}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x08.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_08(TitleCtl *scene) {}

/* When the word f10 is 0: sets f09 to 8, the state byte to 0 and the word at +0x24 to 0xFC200000
 * on the object at obj, and f09 and the state byte to 0 on the object at f28. */
void St00_cue_set_actor_modes_8_and_0(TitleCtl *c) {
    StgRec *obj;

    if (c->record_frames == 0) {
        obj = PS1_P(StgRec, c->slots[0]);
        obj->f09 = 8;
        obj->state = 0;
        obj->f24 = 0xFC200000;
        obj = PS1_P(StgRec, c->slots[1]);
        obj->f09 = 0;
        obj->state = 0;
    }
}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x0A.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_0A(TitleCtl *scene) {

}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x0B.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_0B(TitleCtl *scene) {

}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x0C.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_0C(TitleCtl *scene) {

}

/* Empty body; does nothing. */
void func_80101678(void) {

}

/* Title controller: at its counter 0x1E the object takes f09 = 9 and state 0. */
void St00_cue_main_object_mode_9_at_1E(TitleCtl *c) {
    if (c->record_frames == 0x1E) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[0])->f09 = 9;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Title controller: at its counter 0 the third object takes f09 = 3, state 0 and a zero in the word at 0x24; at 0x3C it takes f09 = 0 and
 * state 0. */
void St00_step_scene2_cue_0F_slot1_modes_3_and_0(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->slots[1]);

    if (c->record_frames == 0) { /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        o->f09 = 3;
        o->state = 0;
        o->f24 = 0;
    }
    if (c->record_frames == 0x3C) {
        o->f09 = 0;
        o->state = 0;
    }
}

void St00_spawn_drifting_effect_at_angles(StgPos *src, s16 ang_x, s16 ang_y);
/* Spawn two drifting pieces on the first frame of cue 0x10.
 * Give both the same height and pitch, with separate X/Z
 * positions and headings. */
void Title_spawn_drifting_effect_pair(TitleCtl *scene) {
    StgPos position;

    if (scene->record_frames == 0) {
        position.x = 0x260;
        position.y = -0x1D70;
        position.z = -0xF0;
        St00_spawn_drifting_effect_at_angles(&position, 0x250, 0x50);
        position.x = 0x1D0;
        position.y = -0x1D70;
        position.z = -0xB0;
        St00_spawn_drifting_effect_at_angles(&position, 0x250, 0x8E0);
    }
}

/* At its counter f10 == 0 the record whose address is in f24 gets f24 = 0xFC380000 and takes f09 = 0xA and state 0. */
void St00_cue_child_mode_A(TitleCtl *c) {
    StgRec *rec = (StgRec *)c;
    StgRec *child = PS1_P(StgRec, rec->f24);

    if (rec->f10 == 0) {
        child->f24 = 0xFC380000;
        child->f09 = 0xA;
        child->state = 0;
    }
}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x12.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_12(TitleCtl *scene) {

}

/* At frame 0x3C of cue 0x13, advance the first actor to mode
 * 0xB and reset its state. Enable slot 4 and set its mode to 1. */
void Title_step_cue_13_actor_modes(TitleCtl *scene) {
    StgRec *slot4_actor;

    if (scene->record_frames == 0x3C) {
        /* NEEDED: caching scene->obj changes 3 listing lines (84 -> 76 B). */
        PS1_P(StgRec, scene->slots[0])->f09 = 0xB;
        PS1_P(StgRec, scene->slots[0])->state = 0;
        slot4_actor = PS1_P(StgRec, scene->slots[4]);
        slot4_actor->f00 |= 2;
        /* NEEDED: caching scene->f34 changes 8 listing lines (84 -> 76 B). */
        PS1_P(StgRec, scene->slots[4])->f09 = 1;
    }
}

/* Title controller: at its counter 0 the word at 0x24 of the third object is set to 0xFE400000. */
void St00_step_scene2_cue_14_set_slot1_z(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[1])->f24 = 0xFE400000;
    }
}

/* Title controller: at its counter 0 the record f28 takes f09 = 2 and state 0. */
void St00_step_scene2_cue_15_slot1_mode_2(TitleCtl *c) {
    if (c->record_frames == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[1])->f09 = 2;
        PS1_P(StgRec, c->slots[1])->state = 0;
    }
}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x16.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_16(TitleCtl *scene) {

}

/* On the first frame of cue 0x17, reset slot 1 to mode and
 * state 0, and set the state of slot 4 to 2. */
void Title_step_cue_17_reset_actor_states(TitleCtl *scene) {
    if (scene->record_frames == 0) {
        PS1_P(StgRec, scene->slots[1])->f09 = 0; /* NEEDED: caching scene->f28 changes 2 listing lines (60 -> 52 B) */
        PS1_P(StgRec, scene->slots[1])->state = 0;
        PS1_P(StgRec, scene->slots[4])->state = 2;
    }
}

/* The second scene table (St00_second_scene_cues) selects this callback for selectors 0 and 0x18.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_scene2_cue_18(TitleCtl *scene) {

}

extern u8 St00_second_scene_spawn_records[0x12C];
extern u8 St00_second_scene_camera_commands[];
extern u8 St00_second_scene_cues[];
u8 *Scene_spawn_record(u8 *);

/* Calls Camera_init_scene_motion(0, 0, 0), stores the address of St00_second_scene_camera_commands in D_800BC7F0, calls Scene_spawn_record for the 14 entries of 0x14 bytes
 * from St00_second_scene_spawn_records, then stores the address of St00_second_scene_cues in the controller's callback field cb. */
void St00_init_scene_camera_and_records(TitleCtl *c) {
    s32 i;
    u8 *p;

    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St00_second_scene_camera_commands);
    i = 0;
    p = St00_second_scene_spawn_records;
    do {
        Scene_spawn_record(p);
        i += 1;
        p += 0x14;
    } while (i < 0xE);
    c->script_record = PS1_A(St00_second_scene_cues);
}


/* When the byte f08 is not 0xFF: calls the code address held in the word at +4 of the callback
 * record at cb, passing the controller. */
void Stg_run_row_handler(TitleCtl *c) {
    if (c->first_selector != 0xFF) {
        /* the per-frame code address is word 1 of the callback record at c->cb */
        PS1_FN(TitleFn, *(u32 *)((u8 *)PS1_P(u8, c->script_record) + 4) /* PS1-layout */)(c);
    }
}

/* State machine on the state byte, states 0..7 (an unknown state returns). 0 steps once Fade_timer
 * == 0; 1 steps once Actor_end_check on the player record returns nonzero, clearing mask 0x03 of its
 * byte f00; 2 calls Sound_stop_used_slots and Cd_enqueue_4_id(0x20000002) and steps; 3 steps and sets f0C
 * to 0x1E once Cd_is_reading returns nonzero; 4 counts f0C down and, at 0, calls Fade_start_task(2)
 * and steps; 5 calls St00_init_scene_camera_and_records and steps. State 6 steps once Fade_timer == 0 and
 * (Scene_check_skip_request() != 0 or f08 == 0xFF), calling Fade_start_task(10), and then falls into state 7,
 * which runs Stg_run_row_handler, Camera_step_scene_script and Scene_step_script_record; if the state is 7 by then and
 * Fade_timer == 0 it sets the D_800C3560 work block, calls Sce_flag_clear(0x605), clears f00,
 * queues Cd_enqueue_2(0, 1, 0) and calls Actor_work_clear on the player record. */
void St00_step_cd_scene_2_then_request_stage02_entry0(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (Fade_timer == 0) {
            ctl->state++;
        }
        return;
    case 1: {
        PL_WORK *pl = (PL_WORK *)Player_work;

        if (Actor_end_check(Player_work) != 0) {
            pl->f00 &= 0xFC;
            ctl->state++;
        }
        return;
    }
    case 2:
        Sound_stop_used_slots();
        Cd_enqueue_4_id(0x20000002);
        ctl->state++;
        return;
    case 3:
        if (Cd_is_reading() != 0) {
            ctl->countdown = 0x1E;
            ctl->state++;
        }
        return;
    case 4:
        if (--ctl->countdown == 0) {
            Fade_start_task(2);
            ctl->state++;
        }
        return;
    case 5:
        St00_init_scene_camera_and_records(ctl);
        ctl->state++;
        return;
    case 6:
        if (Fade_timer == 0 && (Scene_check_skip_request() != 0 || ctl->first_selector == 0xFF)) {
            Fade_start_task(10);
            ctl->state++;
        }
        /* fallthrough */
    case 7:
        Stg_run_row_handler(ctl);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (ctl->state == 7 && Fade_timer == 0) {
            D_800C356C[0] = 2;
            Stage_request_stage = 2;
            Stage_request_entry = 0;
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            *(u8 *)D_800C3570 = 0xFF; /* u8 view: the plain s8 store loads -1 into a second register (12 differing lines) */
            Sce_flag_clear(0x605);
            ctl->active = 0;
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear(Player_work);
        }
        break;
    default:
        return;
    }
}

/* Title controller: at its counter 0xF the record f28 takes f09 = 1 and state 0. */
void St00_cue_set_actor_mode_1(TitleCtl *c) {
    if (c->record_frames == 0xF) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[1])->f09 = 1;
        PS1_P(StgRec, c->slots[1])->state = 0;
    }
}

u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
extern u32 St00_ruin_target_emitter_E6; /* address of an object (a StgRec) */
extern u32 St00_ruin_target_emitter_F0; /* address of an object (a StgRec) */
extern u32 St00_ruin_target_emitter_F5; /* address of an object (a StgRec) */
extern u32 St00_ruin_target_emitter_104; /* address of an object (a StgRec) */
extern u32 St00_ruin_fixed_emitter; /* address of an object (a StgRec) */

/* Resets the target's scene state at frame 0, then spawns five effects at frames
 * 0xE6, 0xF0, 0xF5 and 0x104. Four follow offsets from the target's position and
 * one uses a fixed position. Stg_ruin_scene_replace_effects uses the saved handles. */
void Stg_ruin_scene_spawn_effects(TitleCtl *ctl) {
    StgMove *target = PS1_P(StgMove, ctl->slots[1]);
    /* kept as written: `base_x/y/z` as u32 or s32 changes 1 line each (the halfword zero-extension) */
    u16 base_x = target->pos.x;
    /* kept as written: as base_x */
    u16 base_y = target->pos.y;
    /* kept as written: as base_x */
    u16 base_z = target->pos.z;
    s16 spawn_pos[3];

    if (ctl->record_frames == 0) {
        PS1_P(StgRec, ctl->slots[1])->f09 = 3;
        PS1_P(StgRec, ctl->slots[1])->state = 0;
    }
    if (ctl->record_frames == 0xE6) {
        spawn_pos[0] = base_x - 0x40;
        spawn_pos[1] = base_y - 0x174;
        spawn_pos[2] = base_z + 0x58;
        St00_ruin_target_emitter_E6 = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)spawn_pos, 1, 1, 0, -2, 0));
        spawn_pos[0] = -0x15E;
        spawn_pos[1] = -0x226;
        spawn_pos[2] = -0x384;
        St00_ruin_fixed_emitter = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)spawn_pos, 1, 1, 0, -2, 0));
    }
    if (ctl->record_frames == 0xF0) {
        spawn_pos[0] = base_x + 0x7E;
        spawn_pos[1] = base_y - 0x180;
        spawn_pos[2] = base_z + 0x28;
        St00_ruin_target_emitter_F0 = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)spawn_pos, 1, 1, 0, -2, 0));
    }
    if (ctl->record_frames == 0xF5) {
        spawn_pos[0] = base_x + 0x38;
        spawn_pos[1] = base_y - 0xE8;
        spawn_pos[2] = base_z + 0x78;
        St00_ruin_target_emitter_F5 = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)spawn_pos, 1, 1, 0, -2, 0));
    }
    if (ctl->record_frames == 0x104) {
        spawn_pos[0] = base_x - 0x28;
        spawn_pos[1] = base_y - 0x128;
        spawn_pos[2] = base_z + 0xC4;
        St00_ruin_target_emitter_104 = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)spawn_pos, 1, 1, 0, -2, 0));
    }
}

/* The ruin scene table (St00_ruin_exit_scene_cues) selects this callback for selectors 0 and 0x02.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_ruin_scene_cue_02_group0(TitleCtl *scene) {

}

/* Title controller: at its counter 0x23 the byte f128 of the record f28 is set to 0xC. */
void St00_cue_set_actor_byte_128(TitleCtl *c) {
    StgRec *rec = (StgRec *)c;

    if (rec->f10 == 0x23) {
        PS1_P(StgRec, rec->f28)->f128 = 0xC;
    }
}

/* Title controller: at its counter 0 the sprite object takes f09 = 1 and state 0. */
void St00_step_ruin_scene_cue_slot0_mode_1(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[0])->f09 = 1; /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* The ruin scene table (St00_ruin_exit_scene_cues) selects this callback for selectors 1 and 0x03.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_ruin_scene_cue_03_group1(TitleCtl *scene) {

}

/* Resets both actors and schedules the five earlier effects for release at frame 0.
 * At frame 0x3C, allocates a replacement effect at a fixed position. */
void Stg_ruin_scene_replace_effects(TitleCtl *ctl) {
    StgFx *fx;

    if (ctl->record_frames == 0) {
        /* NEEDED: the original reloads ctl->f28 for both stores. Caching the field shrinks 268 -> 260 B (formlint). */
        PS1_P(StgRec, ctl->slots[1])->f09 = 0;
        PS1_P(StgRec, ctl->slots[1])->state = 0;
        /* NEEDED: the original also reloads ctl->obj. Caching the field shrinks 268 -> 260 B (formlint). */
        PS1_P(StgRec, ctl->slots[0])->f09 = 0;
        PS1_P(StgRec, ctl->slots[0])->state = 0;
        Pool_release_small_effect(PS1_P(u8, St00_ruin_target_emitter_E6));
        Pool_release_small_effect(PS1_P(u8, St00_ruin_target_emitter_F0));
        Pool_release_small_effect(PS1_P(u8, St00_ruin_target_emitter_F5));
        Pool_release_small_effect(PS1_P(u8, St00_ruin_target_emitter_104));
        Pool_release_small_effect(PS1_P(u8, St00_ruin_fixed_emitter));
    }
    if (ctl->record_frames == 0x3C) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != 0) {
            fx->flag = 1;
            fx->kind = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = -0x100;
            fx->f1E = -0x2D8;
            fx->f0D = 0;
            fx->f20 = -0x370;
        }
    }
}


void Pool_apply_flags(s32 a, s32 b);

/* Title controller: at its counter 0 the record f28 takes f09 = 2 and state 0, its byte f128 is set to 0xD, and
 * Pool_apply_flags(0x40, 0x80) is called. */
void St00_step_ruin_scene_cue_slot1_mode_2_pool_flags(TitleCtl *c) {
    if (c->record_frames == 0) {
        /* c->f28 is re-read for each store, as in the original; caching it in the condition shrinks the function (84 -> 72 bytes) */
        PS1_P(StgRec, c->slots[1])->f09 = 2;
        PS1_P(StgRec, c->slots[1])->state = 0;
        PS1_P(StgRec, c->slots[1])->f128 = 0xD;
        Pool_apply_flags(0x40, 0x80);
    }
}

/* Slot 19 of the cue table St00_ruin_exit_scene_cues (installed below as the callback table): the same code as
 * Title_cue_reset_actor_state (on tick 0 the cued record c->obj gets f09 = 0 and state = 0). */
void Title_cue_reset_actor_state_c(TitleCtl *c) {
    if (c->record_frames == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[0])->f09 = 0;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* The ruin scene table (St00_ruin_exit_scene_cues) selects this callback for selectors 1 and 0x02.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_ruin_scene_cue_02_group1(TitleCtl *scene) {

}

extern s8 D_800C3588;
extern u8 St00_ruin_exit_spawn_records[0x28];
extern u8 St00_ruin_exit_camera_commands[];
extern u8 St00_ruin_exit_scene_cues[];

/* Clears the low two bits of f00 in the record Player_work, calls Camera_init_scene_motion(0, 0, 0), stores the address of St00_ruin_exit_camera_commands in D_800BC7F0,
 * sets D_800C3588 to 2, calls Scene_spawn_record for St00_ruin_exit_spawn_records and St00_ruin_exit_spawn_records + 0x14, stores the address of St00_ruin_exit_scene_cues in the callback field
 * cb and clears f0B, f0A and f0C. */
/* FAKEMATCH(frame-pad): unused 8-byte frame slot; sibling Stg_kind_actor_update in another st00 file (refused for MATCHING, user 2026-11-07). */
void St00_setup_ruin_exit_scene(TitleCtl *c) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* Unused frame slot: sibling functions Stg_kind_actor_update, St00_step_actor_contact_dispatch, Stg_two_child_actor_step_hud (in other st00 source files) have the same 40 B frame, registers saved at sp+24/28/32, unused local area sp+16..23, sp+36..39 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger than the C needs */

    pl->f00 &= 0xFC;
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St00_ruin_exit_camera_commands);
    D_800C3588 = 2;
    Scene_spawn_record(St00_ruin_exit_spawn_records);
    Scene_spawn_record(St00_ruin_exit_spawn_records + 0x14);
    c->script_record = PS1_A(St00_ruin_exit_scene_cues);
    c->f0B = 0;
    c->f0A = 0;
    c->countdown = 0;
}


/* When the byte f08 is not 0xFF: calls the code address held in the word at +4 of the callback
 * record at cb, passing the controller. */
void Stg_run_row_handler_b(TitleCtl *c) {
    if (c->first_selector != 0xFF) {
        /* the per-frame code address is word 1 of the callback record at c->cb */
        PS1_FN(TitleFn, *(u32 *)((u8 *)PS1_P(u8, c->script_record) + 4) /* PS1-layout */)(c);
    }
}

void Hud_rows_clear(void);
void Player_refill_life(void);

/* State machine on the state byte, states 0..6 (an unknown state returns). 0 calls Hud_rows_clear
 * and steps once Actor_end_check on the player record returns nonzero; 1 calls Sound_stop_used_slots and
 * Cd_enqueue_4_id(0x20000001) and steps; 2 steps and sets f0C to 0x1E once Cd_is_reading returns
 * nonzero; 3 counts f0C down and steps at 0; 4 calls St00_setup_ruin_exit_scene, steps and falls into 5. State
 * 5 steps once Fade_timer == 0 and (f08 == 0xFF or Scene_check_skip_request() != 0), calling
 * Fade_start_task(10), and falls into state 6, which runs Stg_run_row_handler_b, Camera_step_scene_script and
 * Scene_step_script_record; if the state is 6 by then and Fade_timer == 0 it calls Player_refill_life, sets the
 * D_800C3560 work block, calls Sce_flag_clear(0x606), clears f00, queues Cd_enqueue_2(0, 1, 0),
 * sets mask 0x01 of the player's byte f00 and calls Actor_work_clear on the player record. */
void St00_step_cd_scene_1_then_request_stage00_entry4(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        Hud_rows_clear();
        if (Actor_end_check(Player_work) != 0) {
            ctl->state++;
        }
        return;
    case 1:
        Sound_stop_used_slots();
        Cd_enqueue_4_id(0x20000001);
        ctl->state++;
        return;
    case 2:
        if (Cd_is_reading() != 0) {
            ctl->countdown = 0x1E;
            ctl->state++;
        }
        return;
    case 3:
        if (--ctl->countdown == 0) {
            ctl->state++;
        }
        return;
    case 4:
        St00_setup_ruin_exit_scene(ctl);
        ctl->state++;
        /* fallthrough */
    case 5:
        if (Fade_timer == 0 && (ctl->first_selector == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(10);
            ctl->state++;
        }
        /* fallthrough */
    case 6:
        Stg_run_row_handler_b(ctl);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (ctl->state == 6 && Fade_timer == 0) {
            Player_refill_life();
            D_800C356C[0] = 2;
            Stage_request_entry = 4;
            Stage_request_stage = 0;
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            *(u8 *)D_800C3570 = 0xFF; /* u8 view: the plain s8 store loads -1 into a second register (11 differing lines) */
            Sce_flag_clear(0x606);
            ctl->active = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
        }
        break;
    default:
        return;
    }
}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St00_actor_frame_handlers[];

/* The per-frame step (ObjCall) of the hopping +0x328 actor: copies fAC to fAD and pos, fix and rot to their previous copies,
 * sets the colour f15E = 0x4210 and a random f32A (rand()), runs the outer handler st00 St00_actor_frame_handlers[f08] (init, modes, ...), then restarts
 * the animation (Actor_anim_select_yaw_pose) when fAC changed, else steps it (Actor_anim_tick_b). With f00 mask 2 it draws (Shadow_queue_actor, 0x30,
 * 0x200); with f00 mask 1 and group flag 4 it copies the 8 bytes at +0x180 to +0x334 and calls Nearobj_append_single (0x50) from there.
 * The hit word +0x33C is cleared every frame. */
void Stg_actor_frame_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *grp;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    *(u16 *)((u8 *)rec + 0x32A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, St00_actor_frame_handlers[rec->f08])(rec);
    grp = (u8 *)rec + 0x328; /* PS1-layout */
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (*(u16 *)grp & 4)) {
        *(P8 *)(grp + 0xC) = *(P8 *)((u8 *)rec + 0x180); /* PS1-layout */
        /* PS1-layout: grp + 0xC, grp + 0x14, u16 at grp + 0x8 */
        Nearobj_append_single(grp + 0xC, 0x50, 0, 0x8000, ((u8 *)rec)[1], grp + 0x14, *(u16 *)(grp + 8) | 0x4880000, 0x800000, 0); /* PS1-layout */
    }
    *(u32 *)(grp + 0x14) = 0; /* PS1-layout */
}

extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St00_hopping_actor_ground_probe_vector[];
s32 Record_height_probe(u8 *);
void Chase_init(u8 *, u8, u32);

/* Outer handler 0 (init) of the hopping +0x328 actor: clears the motion words and the group, sets the size words 0x200, group
 * flags 0 (f03 mask 0x20) or 0xE, the kind index +0x32E = 1 when f0C has mask 0x10, the contact record +0x34C (Chase_init,
 * byte 0xF of the kind row), the HP f6E = fB0 = fB2 = (byte 8 of the kind row << 4) * ((f0F & 0x7F) + 1) and f78 = st00 St00_hopping_actor_ground_probe_vector (a data row; its use is not read here).
 * Then f08 = 1 (Stg_actor_mode_update) with, for f03 mask 0x40, mode 8 (Stg_actor_hops_forward), pos.y += 0x20 (0x20 lower,
 * negative Y is up) and animation 0xC; else mode 0 (Stg_actor_wait_or_wake) on the ground (Record_height_probe) with animation 0. */
void Stg_actor_setup(StgRec *rec) {
    StgGrp328 *group;
    s32 hit_points;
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
    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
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
    /* NEEDED (formlint): rec->f02 is read again at each use; caching it gives 70 differing lines, 496 -> 500 B. */
    Chase_init((u8 *)group + 0x24 /* PS1-layout */, PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 0xF], -0x60);
    group->f34 = 0;
    group->f36 = 0;
    group->f38 = 4;
    group->f3A = rec->pos.w;
    group->f40 = 0;
    group->f44 = 0;
    group->f48 = 0;
    hit_points = (PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 8] << 4) * ((rec->f0F & 0x7F) + 1);
    rec->f10 = 0;
    rec->f78 = PS1_A(St00_hopping_actor_ground_probe_vector);
    rec->f6E = hit_points;
    rec->fB0 = hit_points;
    rec->fB2 = hit_points;
    if (rec->f03 & 0x40) {
        rec->f08 = 1;
        rec->f09 = 8;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)rec)->pos.y += 0x20;
        ((StgMove *)rec)->fix.y = (u32)(s32)(((StgMove *)rec)->pos.y) << 16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
    } else {
        height = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        rec->f08 = 1;
        rec->f09 = 0;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    }
    rec->f15E = 0x4210;
}

extern u32 St00_actor_mode_handlers[];
s32 Chase_step_toward_player(void *, u8 *);
void Stage_pickup_drop_row(void *, void *, s32);
s32 Stg_turn_pick_weighted(StgRec *);
s32 Stg_actor_take_hit(StgRec *);

/* The Stg_actor_mode_update family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st14, st1a, st1d. */
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_kind_actor_update with the state handler row St00_actor_mode_handlers): group flag 4
 * of +0x10 follows Chase_step_toward_player on the group's +0x24 unless record flag bit 5 of +3; group flag bit 1 runs Stg_actor_take_hit; the handler runs; group flag bit 0 (state
 * done) picks the next state (1: from +0xE; 6: 5 below +0x6E < 0x33, else 9 with group flag 0x10, else Stg_turn_pick_weighted; any other: 9 or Stg_turn_pick_weighted), clears +0xA, flag
 * bit 6 of +3 and the group flag. Counts the group halfwords +0x34, +0x36, +0xA down; with group flag 0x40 counts +0x38 down and on underflow starts an effect record
 * (kind 5, 0x80, 0x41, the position) and the sound 0xA1 at +0x180. */
void Stg_actor_mode_update(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    StgFx *fx;

    if (!(rec->f03 & 0x20) && Chase_step_toward_player((u8 *)rec + 0x34C, (u8 *)rec) != 0) { /* PS1-layout */
        ((StgGrp328 *)((u8 *)rec + 0x328))->f00 |= 0x10; /* PS1-layout */
    } else {
        ((StgGrp328 *)s)->f00 &= 0xFFEF;
    }
    if (((StgGrp328 *)s)->f00 & 2) {
        Stg_actor_take_hit(rec);
    }
    PS1_FN(StgFn, St00_actor_mode_handlers[rec->f09])(rec); /* f09 reread below, not cached: the handler may change it; a local is 22 differing lines (formlint) */
    if (((StgGrp328 *)s)->f00 & 1) {
        switch (rec->f09) {
        case 1:
            rec->f09 = rec->f0E;
            break;
        case 6:
            if (rec->f6E < 0x33) {
                rec->f09 = 5;
            } else if (((StgGrp328 *)s)->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        default:
            if (((StgGrp328 *)s)->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->f03 &= 0xBF;
        ((StgGrp328 *)s)->f00 &= 0xFFFE;
    }
    if (((StgGrp328 *)s)->f34 != 0) {
        ((StgGrp328 *)s)->f34 -= 1;
    }
    if (((StgGrp328 *)s)->f36 != 0) {
        ((StgGrp328 *)s)->f36 -= 1;
    }
    if (*(s16 *)(s + 0xA) != 0) {
        *(s16 *)(s + 0xA) -= 1;
    }
    if (((StgGrp328 *)s)->f00 & 0x40) {
        ((StgGrp328 *)s)->f38 -= 1;
        if (*(s16 *)(s + 0x38) < 0) {
            fx = (StgFx *)Pool_take_small_effect();
            ((StgGrp328 *)s)->f40 = PS1_A(fx);
            if (fx != 0) {
                fx->flag = 5;
                PS1_P(StgFx, ((StgGrp328 *)s)->f40)->kind = 0x80;
                PS1_P(StgFx, ((StgGrp328 *)s)->f40)->f3 = 0x41;
                PS1_P(StgFx, ((StgGrp328 *)s)->f40)->pos = rec->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            /* PS1-layout: rec + 0x180, s16 at s + 0x6 */
            Stage_pickup_drop_row(rec, (u8 *)rec + 0x180, ((StgGrp328 *)s)->f06);
            Sound_queue_command_at(0xA1, (StgPos *)((u8 *)rec + 0x180)); /* PS1-layout */
        }
    }
}

/* Calls Pool_defer_class20_free with the record pointer. */
void St00_defer_record_3C0_free_2864(StgRec *h) {
    u8 *p = (u8 *)h;
    Pool_defer_class20_free(p);
}

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as Stg_actor_wander_walk's): phase 0 takes +0xA = 1 (2 when bit 7 of +0x3 is set; the phase 1 code runs either way),
 * +0xAC = 0, the group's +0x4 = 0x1E and +0x8 = 0 and clears bit 7 of +0x3. Phase 1 counts the group's +0x4 down and sets group flag 1 when it goes below 0. Phase 2 sets group flag 0x20 and,
 * with bit 5 of +0x3 set, asks the scene flag numbered by +0x362 (Sce_flag_test), else tests the word +0x33C & 0xFFFFFF unless +0x80 is up to 0x31FFFF (then it counts as set); when set
 * the record goes to +0x9 = 3, +0xA = 0. */
/* NEEDED: retain the raw owner/group access forms of these three handlers.
 * The shared-field attempt at 5dbdcfa01f changed st00 bytes; these are the
 * access forms from its green parent 2f0550c44e. */
void Stg_actor_wait_or_wake(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 trigger;
    u32 countdown;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->anim_id = 0;
        *(s16 *)((u8 *)rec + 0x32C) = 0x1E; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
        rec->f03 &= 0x7F;
    case 1:
        countdown = *(u16 *)(group + 4) - 1; /* PS1-layout */
        *(u16 *)(group + 4) = countdown; /* PS1-layout */
        if ((s16)countdown < 0) {
            *(u16 *)group |= 1; /* PS1-layout */
        }
        break;
    case 2:
        *(u16 *)group |= 0x20; /* PS1-layout */
        if (rec->f03 & 0x20) {
            trigger = Sce_flag_test(*(u16 *)((u8 *)rec + 0x362)); /* PS1-layout */
        } else {
            if ((u32)rec->f80 <= 0x31FFFF) {
                goto set;
            }
            trigger = *(u32 *)((u8 *)rec + 0x33C) & 0xFFFFFF; /* PS1-layout */
        }
        if (trigger != 0) {
set:
            rec->f09 = 3;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        break;
    }
}


/* Mode 1 of the hopping +0x328 actor (entry 1 of its f09 table st00 St00_actor_mode_handlers): turns to face the player. State 0 sets the turn limit
 * f66 = |Bearing_step_yaw(pos, player, f56, 0x800)| >> 3 (an eighth of the angle to the player) and the counter +0x32C = 8; each
 * frame then turns f56 toward the player by at most f66 (the step kept at +0x36C) and counts down, setting group flag 1
 * ("mode done") once the counter is below 0. Wander walk and the approach send here after a wall or a height step. */
void Stg_actor_turn_to_player(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s16 step;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f66 = (u32)(Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0 ? -Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)
                                                                                      : Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)) >> 3;
        *(s16 *)(grp + 4) = 8; /* PS1-layout */
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
    case 1:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            *(u16 *)grp |= 1; /* PS1-layout */
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f66);
        *(s16 *)(grp + 0x44) = step; /* PS1-layout */
        rec->f56 = (rec->f56 + step) & 0xFFF;
        break;
    }
}

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as Stg_actor_approach_pick_attack's; the byte +0xA is the phase, 0 sets +0xAC = 1 and the group's +0x8 = 0 and falls into 1).
 * Phase 1 plays sound 0xB0 when +0xA6 is 1, turns +0x56 by the constant +0x66, moves the record (Actor_move_by_heading), takes Contact_move_actor's result into the group's +0x48 and the height
 * +0x16 from Record_height_probe. A height more than 0x20 from +0x2E restores the motion block from its second copy and, like a +0x48 with bits 0xF00, sends the record to +0x9 = 1, +0xA = 0 and
 * +0xE = 4 (group flag 0x10 set) or 2; otherwise group flag 0x10 set also sets flag 1. */
void Stg_actor_wander_walk(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 height;
    s32 ground_y;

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
        ground_y = rec->pos.y;
        if (ground_y - ((StgMove *)rec)->pos2.y >= 0 ? ground_y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - ground_y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (*(u16 *)group & 0x10) { /* PS1-layout */
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(s32 *)(group + 0x48) & 0xF00) { /* PS1-layout; the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (*(u16 *)group & 0x10) { /* PS1-layout */
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(u16 *)group & 0x10) { /* PS1-layout */
            *(u16 *)group |= 1; /* PS1-layout */
        }
        break;
    }
}
