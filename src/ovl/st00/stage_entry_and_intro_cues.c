/* st00 (ST00.BIN): STAGE_OPENING_RUIN, the game's save label "No data." (docs/stages.md). */
/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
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
#include "ovl/stgrect.h"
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
void Pool_defer_classC0_free(u8 *rec);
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
extern s8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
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

void Pool_release_small_effect(u8 *rec);

void Pool_defer_classE0_free(u8 *rec);

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class40_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

/* The title controller's draw set-up (Stg_entry_setup): main's data and the stage chunk's tables. */
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
extern u32 Pool_player_in_use;
extern u32 St00_entry_backdrop_lists[], St00_entry_spawn_lists[], St00_entry_scratchpad50_words[], St00_entry_environment_records[], St00_entry_environment_indices[], St00_environment_blocks[], St00_entry_map_rows[];
void Sce_flag_set(u32);
void Backdrop_load_layers(u32 *);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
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

/* Stores the addresses of St00_pool_20_handler_rows, St00_pool_40_handler_rows, St00_pool_60_handlers, St00_effect_kind_handlers, St00_pool_C0_handlers and St00_pool_E0_handlers into the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St00_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St00_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St00_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St00_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St00_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St00_pool_E0_handlers);
}

/* Set up the draw parameters for the entry D_800C1B61 selects (as st01's Stg_entry_setup): its rectangle in scratchpad 0x40..0x47,
 * its table word at 0x48, 0x8015C000 at 0x4C and the table word at 0x50, then draw. Entries 0 and 4 stop the player (sound 0x604 /
 * 0x605), 1 sets its mode bits 0..1 and the 0x44E flag byte, 2 and 3 only the flag byte. The rectangle fields are read as each store
 * needs them (no read follows a write of the same data, 11-02 field-order ruling); `val` holds the entry's offset, then its word. */
/* PS1EXACT(M27/P5/M15): STAGE_RECT_* uses a fixed game address and carries the word cast from byte storage across the 0x4C store. */
void Stg_entry_setup(void) {
    s32 i;
    s32 val;
    s32 entry;
    s32 x, y, w, h;
    PL_WORK *pl;
    Backdrop_load_layers(PS1_P(void, St00_entry_backdrop_lists[D_800C1B61[0]]));
    i = D_800C1B61[0];
    val = i * 8;
    w = STAGE_RECT_W(val);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(val);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(val);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(val);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    val = STAGE_RECT_WORD(val);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = val;
    pl = (PL_WORK *)Player_work;
    switch (i) {
    case 0:
        PC_HOOK(key_take, pl, 0);
        Pool_player_in_use = 1u << 31; /* bit 31 (not an address) */
        PS1_SET_BYTE_QUAD(pl->kind, pl->f09, pl->f0A, pl->f0B, 0, 0, 0, 0);
        pl->f00 &= 0xFC;
        Sce_flag_set(0x604);
        break;
    case 1:
        pl->f44E = 1;
        pl->f00 |= 3;
        break;
    case 2:
    case 3:
        pl->f44E = 1;
        break;
    case 4:
        PS1_SET_BYTE_QUAD(pl->kind, pl->f09, pl->f0A, pl->f0B, 0, 0, 0, 0);
        pl->f00 &= 0xFC;
        Sce_flag_set(0x605);
        break;
    default:
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St00_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(void, St00_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St00_environment_blocks[St00_entry_environment_indices[entry] * 2], (u8 *)&St00_entry_environment_records[entry * 10]);
    Map_overlay_select_stage_row(St00_entry_map_rows[D_800C1B61[0]]);
}

/* Walks the 4-byte entries of St00_event_transitions (a halfword flag, a byte value) until the flag 0xFFFF: at the first entry whose flag
 * Sce_flag_test reports nonzero, calls Scene_start_transition(value) and stops; calls nothing when none is set. */
void St00_start_transition_from_event(void) {
    Ent4 *p = St00_event_transitions;
    while (p->flag != 0xFFFF) {
        if (Sce_flag_test(p->flag) != 0) {
            Scene_start_transition(p->val);
            return;
        }
        p++;
    }
}

/* main's Scene_draw_color_overlay is the same code.
 * A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void Stg_draw_color_overlay(u8 r, u8 g, u8 b, u16 t) {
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
    SetDrawMode(dm, 0, 0, (t << 5) | 0xF, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, dm);
}

/* Title controller, by its counter f10: at 0 it sets St00_title_overlay_enabled = 1, St00_title_overlay_red, St00_title_overlay_green and St00_title_overlay_blue = 0x40, St00_title_overlay_blend_mode = 2, the
 * object's f15E = 0x4210 and the second object's f40 = 0x808080; at 0x1A9 the object takes f09 = 6, state 0; at 0x1D1 the second object
 * takes f09 = 2, state 0. */
void Title_step_intro_cue_00_overlay_and_actor_modes(TitleCtl *c) {
    if (c->record_frames == 0) {
        St00_title_overlay_enabled = 1;
        St00_title_overlay_blue = 0x40;
        St00_title_overlay_green = 0x40;
        St00_title_overlay_red = 0x40;
        PS1_P(StgRec, c->slots[0])->f15E = 0x4210; /* formlint: reread `c->obj` x3 cached in a new local of the field's own type would give 12 differing lines, 184 -> 168 B */
        St00_title_overlay_blend_mode = 2;
        PS1_P(StgRec, c->slots[3])->f40 = 0x808080; /* formlint: reread `c->obj2` x3 cached in a new local of the field's own type would give 15 differing lines, 184 -> 164 B */
    }
    if (c->record_frames == 0x1A9) {
        PS1_P(StgRec, c->slots[0])->f09 = 6;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
    if (c->record_frames == 0x1D1) {
        PS1_P(StgRec, c->slots[3])->f09 = 2;
        PS1_P(StgRec, c->slots[3])->state = 0;
    }
}

/* Title controller, at its counter f10 == 0: clears St00_title_overlay_enabled, sets the object's fix.x = 0, f56 = 0x800, f09 = 1, state 0, and the second
 * object's f09 = 0, state 0, f38.x = 0, f40 = 0x808080. */
void St00_step_title_cue_01_reset_actors(TitleCtl *c) {
    if (c->record_frames == 0) {
        St00_title_overlay_enabled = 0;
        ((StgMove *)PS1_P(StgRec, c->slots[0]))->fix.x = 0; /* formlint: reread `c->obj` x4 cached in a new local of the field's own type would give 11 differing lines, 124 -> 104 B */
        PS1_P(StgRec, c->slots[0])->f56 = 0x800;
        PS1_P(StgRec, c->slots[0])->f09 = 1;
        PS1_P(StgRec, c->slots[0])->state = 0;
        PS1_P(StgRec, c->slots[3])->f09 = 0; /* formlint: reread `c->obj2` x4 cached in a new local of the field's own type would give 8 differing lines, 124 -> 100 B */
        PS1_P(StgRec, c->slots[3])->state = 0;
        PS1_P(StgRec, c->slots[3])->f38.x = 0;
        PS1_P(StgRec, c->slots[3])->f40 = 0x808080;
    }
}

/* Title controller: at its counter f10 == 0x1E the object takes f09 = 2, state 0. */
void St00_step_intro_cue_02_slot0_mode_2(TitleCtl *c) {
    if (c->record_frames == 0x1E) {
        PS1_P(StgRec, c->slots[0])->f09 = 2; /* formlint: reread `c->obj` x2 cached in a new local of the field's own type would give 6 differing lines, 48 -> 40 B */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* The intro table (St00_title_scene_cues) selects this callback for selectors 0 and 0x03.
 * The script counts the frames in this row without changing any actor here. */
void St00_idle_intro_cue_03(TitleCtl *scene) {
}

/* A title cue entry (slot 9 of the cue table St00_title_scene_cues, which St00_init_title_scene_records installs):
 * on the cue's tick 0 (c->f10 == 0) the cued record c->obj gets f09 = 0 and state = 0, so its step
 * starts over. Copies: Title_cue_reset_actor_state_b (slot 31), _c (St00_ruin_exit_scene_cues slot 19). */
void Title_cue_reset_actor_state(TitleCtl *c) {
    if (c->record_frames == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[0])->f09 = 0;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Title controller: at its counter f10 == 0 the object takes f09 = 2, state 0, fix.x = 0, fix.y = 0xFEF00000, fix.z = 0xD590000; at 0x14
 * it takes state 0, f09 = 0. */
void St00_step_title_cue_05_place_actor(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->slots[0]);

    if (c->record_frames == 0) { /* formlint: reread `c->f10` x2 cached in a new local of the field's own type would give 14 differing lines */
        o->f09 = 2;
        ((StgMove *)o)->fix.y = 0xFEF00000;
        o->state = 0;
        ((StgMove *)o)->fix.x = 0;
        ((StgMove *)o)->fix.z = 0xD590000;
    }
    if (c->record_frames == 0x14) {
        o->state = 0;
        o->f09 = 0;
    }
}

/* Title controller: at its counter f10 == 0x1E the object takes f09 = 3, state 0; at 0x60 it takes a record from Pool_take_small_effect and fills
 * it (kind 1, f2 2, f3 1, f0C 2, f0D 0, f0E 0, f1C 0x10, f1E -0x194, f20 0xDF0). */
void St00_step_intro_cue_06_slot0_mode_3_and_effect(TitleCtl *c) {
    StgFx *fx;

    if (c->record_frames == 0x1E) { /* formlint: reread `c->f10` x2 cached in a new local of the field's own type would give 4 differing lines, 144 -> 140 B */
        PS1_P(StgRec, c->slots[0])->f09 = 3; /* formlint: reread `c->obj` x2 cached in a new local of the field's own type would give 6 differing lines, 144 -> 136 B */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
    if (c->record_frames == 0x60) {
        fx = (StgFx *)Pool_take_small_effect();
        fx->flag = 1;
        fx->kind = 2;
        fx->f0C = 2;
        fx->f1C = 0x10;
        fx->f1E = -0x194;
        fx->f3 = 1;
        fx->f0D = 0;
        fx->f0E = 0;
        fx->f20 = 0xDF0;
    }
}

extern s8 D_800A2D0B;

/* Set the first actor to modes 4, 5 and 7 on its cue frames.
 * Set D_800A2D0B at frame 0x78, then switch the f2C actor
 * to mode 1 at frame 0x172. */
void Title_step_intro_cue_07_advance_actor_modes(TitleCtl *scene) {
    StgRec *actor = PS1_P(StgRec, scene->slots[0]);

    /* NEEDED: caching scene->f10 changes 21 listing lines (140 -> 132 B). */
    if (scene->record_frames == 0) {
        actor->f09 = 4;
        actor->state = 0;
    }
    if (scene->record_frames == 0x78) {
        D_800A2D0B = 1;
    }
    if (scene->record_frames == 0xD2) {
        actor->f09 = 5;
        actor->state = 0;
    }
    if (scene->record_frames == 0x136) {
        actor->f09 = 7;
        actor->state = 0;
    }
    if (scene->record_frames == 0x172) {
        PS1_P(StgRec, scene->slots[2])->f09 = 1;
    }
}

/* Title controller: at its counter f10 == 0x32 the object takes f09 = 8, state 0 and its fix.y grows by 0x500000. */
void St00_step_title_cue_08_lower_actor(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->slots[0]);

    if (c->record_frames == 0x32) {
        o->f09 = 8;
        o->state = 0;
        ((StgMove *)o)->fix.y += 0x500000;
    }
}

/* Title controller: at its counter f10 == 0x3C the record at f2C takes f09 = 2, state 0. */
void St00_step_intro_cue_09_slot2_mode_2(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->slots[2]);

    if (c->record_frames == 0x3C) {
        o->f09 = 2;
        o->state = 0;
    }
}

/* Allocates three title actors at timer zero. Starts them at three
 * staggered ticks, then advances the controller to state 9 and signals
 * the next part of the sequence. */
void St00_step_title_actor_cues(TitleCtl *ctl) {
    StgPoolSlot *p;

    if (ctl->record_frames == 0) {
        p = (StgPoolSlot *)Pool_take_classC0_object();
        p->kind = 1;
        p->f2 = 3;
        p->f4 = 0;
        p->f3 = 2;
        p->f5 = 0;
        p = (StgPoolSlot *)Pool_take_classC0_object();
        p->kind = 1;
        p->f2 = 3;
        p->f4 = 0;
        p->f3 = 3;
        p->f5 = 0;
        p = (StgPoolSlot *)Pool_take_classC0_object();
        p->kind = 1;
        p->f2 = 4;
        p->f4 = 0;
        p->f3 = 0;
        p->f5 = 0;
    }
    if (ctl->record_frames == 0x1A) {
        PS1_P(StgRec, ctl->slots[8])->f09 = 1; /* f44 read twice: one cached local gives 8 differing lines, 340 -> 332 B (formlint) */
        PS1_P(StgRec, ctl->slots[8])->state = 0;
    }
    if (ctl->record_frames == 0x21) {
        PS1_P(StgRec, ctl->slots[9])->f09 = 1; /* f48 read twice: one cached local gives 8 differing lines, 340 -> 332 B (formlint) */
        PS1_P(StgRec, ctl->slots[9])->state = 0;
    }
    if (ctl->record_frames == 0x28) {
        PS1_P(StgRec, ctl->slots[7])->f09 = 1; /* f40 read twice: one cached local gives 8 differing lines, 340 -> 332 B (formlint) */
        PS1_P(StgRec, ctl->slots[7])->state = 0;
    }
    if (ctl->record_frames == 0x31) {
        PS1_P(StgRec, ctl->slots[0])->f09 = 9; /* obj read twice: one cached local gives 7 differing lines, 340 -> 332 B (formlint) */
        PS1_P(StgRec, ctl->slots[0])->state = 0;
        D_80122424 = 1;
    }
}

/* Title controller: at its counter f10 == 0 bit 1 of the f2C record's f00 is cleared and the object takes f09 = 0xA, state 0. */
void St00_cue_main_object_mode_A(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[2])->f00 &= 0xFD;
        PS1_P(StgRec, c->slots[0])->f09 = 0xA; /* formlint: reread `c->obj` x2 cached in a new local of the field's own type would give 3 differing lines, 72 -> 64 B */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Title controller, by its counter f10: at 0 the object takes f09 = 0xB, state 0, fix.x = 0, fix.y = 0, f56 = 0; at 1, 0xD and 0x19 the
 * records at f34, f38 and f3C take f09 = 1, state 0; at 0x44 the second object takes f09 = 3, state 0. */
void St00_cue_scene_object_modes(TitleCtl *c) {
    if (c->record_frames == 0) {
        StgRec *o = PS1_P(StgRec, c->slots[0]);
        o->f09 = 0xB;
        o->state = 0;
        ((StgMove *)o)->fix.x = 0;
        ((StgMove *)o)->fix.y = 0;
        o->f56 = 0;
    }
    if (c->record_frames == 1) {
        PS1_P(StgRec, c->slots[4])->f09 = 1; /* formlint: reread `c->f34` x2 cached in a new local of the field's own type would give 6 differing lines, 212 -> 204 B */
        PS1_P(StgRec, c->slots[4])->state = 0;
    }
    if (c->record_frames == 0xD) {
        PS1_P(StgRec, c->slots[5])->f09 = 1; /* formlint: reread `c->f38` x2 cached in a new local of the field's own type would give 6 differing lines, 212 -> 204 B */
        PS1_P(StgRec, c->slots[5])->state = 0;
    }
    if (c->record_frames == 0x19) {
        PS1_P(StgRec, c->slots[6])->f09 = 1; /* formlint: reread `c->f3C` x2 cached in a new local of the field's own type would give 6 differing lines, 212 -> 204 B */
        PS1_P(StgRec, c->slots[6])->state = 0;
    }
    if (c->record_frames == 0x44) {
        PS1_P(StgRec, c->slots[3])->f09 = 3; /* formlint: reread `c->obj2` x2 cached in a new local of the field's own type would give 6 differing lines, 212 -> 204 B */
        PS1_P(StgRec, c->slots[3])->state = 0;
    }
}

/* Title controller: at its counter 0 the second object takes f09 = 3 and state 0. */
void St00_title_set_actor2_mode_3(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[3])->f09 = 3; /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        PS1_P(StgRec, c->slots[3])->state = 0;
    }
}

/* Title controller: at its counter 0 the sprite object takes f09 = 0xC, state 0 and its z moves by 0xC80000. */
void St00_step_intro_cue_10_slot0_mode_C_shift_z(TitleCtl *c) {
    StgRec *o;
    if (c->record_frames == 0) {
        o = PS1_P(StgRec, c->slots[0]);
        o->f09 = 0xC;
        o->state = 0;
        ((StgMove *)o)->fix.z += 0xC80000;
    }
}

/* Clears the scene signal at tick 6 and emits two type 0x83
 * effects around the title sprite during the opening ticks. */
void St00_step_title_sprite_effects(TitleCtl *ctl) {
    StgRec *o;
    StgFx *effect;
    if (ctl->record_frames == 6) {
        D_80122424 = 0;
    }
    /* NEEDED (formlint): f10: caching the timer changes 5 listing lines and size 304 -> 292 B. */
    if (ctl->record_frames < 0x1F) {
        o = PS1_P(StgRec, ctl->slots[0]);
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0x83;
            effect->f3 = 0;
            effect->f1C = (u16)o->pos.x + (rand() & 0x3F) - 0x1F;
            effect->f1E = (u16)o->pos.y + (rand() & 0x1F) - 0xF;
            effect->f20 = (u16)o->pos.z + (rand() & 0x3F) - 0x1F;
        }
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0x83;
            effect->f3 = 0;
            effect->f1C = (u16)o->pos.x + (rand() & 0x3F) - 0x1F;
            effect->f1E = (u16)o->pos.y + (rand() & 0x1F) - 0xF;
            effect->f20 = (u16)o->pos.z + (rand() & 0x3F) - 0x1F;
        }
    }
}

/* Slot 31 of the title cue table St00_title_scene_cues: the same code as Title_cue_reset_actor_state (on tick 0
 * the cued record c->obj gets f09 = 0 and state = 0). */
void Title_cue_reset_actor_state_b(TitleCtl *c) {
    if (c->record_frames == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->slots[0])->f09 = 0;
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Title controller: at its counter f10 == 0 the object takes f09 = 0xB, state 0. */
void St00_step_intro_cue_13_slot0_mode_B(TitleCtl *c) {
    if (c->record_frames == 0) {
        PS1_P(StgRec, c->slots[0])->f09 = 0xB; /* formlint: reread `c->obj` x2 cached in a new local of the field's own type would give 6 differing lines, 48 -> 40 B */
        PS1_P(StgRec, c->slots[0])->state = 0;
    }
}

/* Title controller state 5: sets up the 16 records of St00_title_spawn_records (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at St00_title_scene_cues. */
void St00_init_title_scene_records(TitleCtl *c) {
    s32 i;
    StgRec *r;
    StgFx *fx;
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St00_title_camera_commands);
    for (i = 0; i < 0x10; i++) {
        r = (StgRec *)Scene_spawn_record((u8 *)&St00_title_spawn_records[i * 5]);
        if (i != 0) {
            Table_lookup_entry_stage((u8 *)r, &D_8011B377[i]);
            r->f40 = 0x808080;
        }
    }
    PS1_P(StgRec, c->slots[1])->f40 = 0x808080;
    PS1_P(StgRec, c->slots[15])->f40 = 0x2808080;
    PS1_P(StgRec, c->slots[3])->f40 = 0;
    fx = (StgFx *)Pool_take_small_effect();
    fx->flag = 1;
    fx->kind = 2;
    fx->f0C = 2;
    fx->f1E = -0x194;
    fx->f3 = 0;
    fx->f0D = 0;
    fx->f0E = 0;
    fx->f1C = 0;
    fx->f20 = 0xE00;
    c->f64 = PS1_A(fx);
    St00_title_overlay_enabled = 0;
    c->script_record = PS1_A(St00_title_scene_cues);
}

/* If D_80122424 is 1, adds 0x20000 to Camera_motion_pos_y when bit 1 of the halfword at scratchpad 2 is set, else subtracts 0x20000; then, unless
 * the controller's f08 is 0xFF, calls entry 1 of its callback record with the controller. */
void St00_step_cue_callback_with_scroll_sway(TitleCtl *c) {
    if (D_80122424 == 1) {
        if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 2) {
            Camera_motion_pos_y[0] += 0x20000;
        } else {
            Camera_motion_pos_y[0] += 0xFFFE0000;
        }
    }
    if (c->first_selector != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, c->script_record)[1])(c);
    }
}
