#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void St17_step_cursor_effect_group(u8 *record_bytes);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *motion_bytes);
void Pool_defer_classC0_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void St17_finish_entry_setup_idle(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St17_step_air_battle_area_00_idle(StgRec *unused_0);
void St17_step_air_battle_area_01_idle(StgRec *unused_0);
void St17_step_air_battle_area_02_idle(StgRec *unused_0);
extern u32 St17_axis_motion_phases[];
void St17_dispatch_axis_motion_phase(ObjHdr *hdr);
void Stg_set_f89_low6(StgRec89 *obj, s32 value);
extern u32 St17_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *h);
extern u32 St17_timed_model_animation_phases[];
void St17_dispatch_timed_model_animation_phase(ObjHdr *hdr);
void Stg_particle_start(StgRec *obj);
void St17_defer_record_48_free_532C(StgRec *rec);
extern u32 St17_particle_states[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St17_effect_row_kinds[];
void St17_effect_rows_run(ObjHdr *h);
extern u32 St17_first_script_cursor_scripts[];
void Stg_start_first_script_cursor(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts[];
void Stg_start_second_script_cursor(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_b[];
void Stg_start_first_script_cursor_b(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_b[];
void Stg_start_second_script_cursor_b(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_c[];
void Stg_start_first_script_cursor_c(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_c[];
void Stg_start_second_script_cursor_c(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_d[];
void Stg_start_first_script_cursor_d(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_d[];
void Stg_start_second_script_cursor_d(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_e[];
void Stg_start_first_script_cursor_e(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_e[];
void Stg_start_second_script_cursor_e(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_f[];
void Stg_start_first_script_cursor_f(void *unused_0, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_f[];
void Stg_start_second_script_cursor_f(void *unused_0, StgInitB *cursor, s32 script_index);
extern u32 St17_group_orbit_actor_states[];
void St17_dispatch_group_orbit_actor(ObjHdr *hdr);
extern u32 St17_orbit_approach_states[];
void Stg_dispatch_state(StgRec *obj);
extern u32 St17_orbit_vertical_states[];
void Stg_dispatch_state_b(StgRec *obj);
void St17_step_cursor_effect_group_and_anim(StgRec *h);
void St17_descender_tick_anim_pose_yxz(StgRec *h, s32 *unused_1);
extern u32 St17_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *hdr);
void Stg_idle_homing_shot_2(StgRec *unused_0);
void Stg_play_sound_144_at_pos(StgRec *obj);
void Stg_homing_shot_launch_sound_141(StgRec *obj);
void Stg_idle_homing_shot_sound_0(StgRec *unused_0);
void Stg_homing_shot_delayed_sound_142(StgRec *obj);
void St17_spawn_kind5_effect_at_pos_03F4(StgRec *obj);
void St17_spawn_kind5_effect_at_pos_0414(StgRec *obj);
extern u32 St17_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *h);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx);
extern u32 St17_homing_orb_handlers[];
void St17_dispatch_homing_orb(ObjHdr *hdr);
extern u32 St17_spark_emission_kinds[];
void Stg_dispatch_subtype(ObjHdr *h);
extern u32 St17_flash_and_sphere_kinds[];
void Stg_dispatch_subtype_b(ObjHdr *h);
extern u32 St17_screen_flash_states[];
void St17_dispatch_screen_flash(StgFx *hdr);
void St17_wait_for_screen_flash(StgRec *effect);
extern u32 St17_timed_sphere_states[];
void St17_dispatch_timed_sphere_effect(StgFx *hdr);
extern u32 St17_anim_handlers[];
void Stg_anim_run(ObjHdr *hdr);
s32 Stg_anim_advance(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void Stg_anim_update(StgRec *obj);
void func_80114D30(void);
extern u32 St17_entry_variant_states[];
void St17_dispatch_entry_variant(ObjHdr *hdr);
extern u32 St17_air_battle_subtypes[];
void Stg_dispatch_subtype_c(StgRec *h);
void St17_defer_record_24_free_5014(StgRec *rec);
extern u32 St17_record_scroll_subtypes[];
void Stg_dispatch_subtype_d(ObjHdr *h);
extern u32 St17_cd_scene_phases[];
void Stg_dispatch_f04(StgRec *obj);
u8 *Scene_spawn_record(u8 *spawn_record);
void St17_request_entry_2arg(s32 unused, s32 mode);
extern u8 D_800BBA90;
extern u8 St17_entry_2_spawn_records[];
void St17_cue_02_00_request_entry_2(StgRec *controller);
extern u32 St17_scene_data_03_phases[];
void Stg_dispatch_f04_b(StgRec *obj);
void St17_step_scene_03_timeline_cue_04_idle(StgRec *);
void St17_step_scene_03_timeline_cue_05_idle(StgRec *);
void St17_step_scene_03_timeline_cue_01_group_01_idle(StgRec *);
void St17_step_scene_03_timeline_cue_02_group_01_idle(StgRec *);
void St17_cue_timeline_03_spawn_record_1AA8(StgRec *obj);
extern u32 St17_sequence_pair_first_scripts_2B78[];
void Stg_sequence_pair_select_first_2B78(s32 script_index);
extern u32 St17_sequence_pair_second_scripts_2B78[];
void Stg_sequence_pair_select_second_2B78(s32 script_index);
extern u32 St17_scene_data_06_phases[];
void Stg_dispatch_f04_c(StgRec *obj);
void St17_step_scene_06_timeline_cue_00_idle(StgRec *);
void St17_step_scene_06_timeline_cue_01_idle(StgRec *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32 file);
s32 Cd_is_busy(void);
s32 Cd_is_reading(void);
void Fade_start_task(u32);
void Pool_apply_flags(s32 a, s32 b);
void Scene_advance_script_record(void);
extern s16 Fade_timer;

/* Positions and hides linked actors on timed steps of the scene.
 * Queues the CD requests before returning control to the timeline. */
void St17_step_timeline_linked_actors_and_cd(StgRec *controller) {
    StgMove *obj;
    StgRec *linked;

    switch (controller->f06) {
    case 0: {
        s32 clear = ~2; /* Matching form: the mask is kept in a register for both bit clears (an immediate andi 0xFD otherwise). */

        ((PL_WORK *)Player_work)->f00 &= clear;
        linked = PS1_P(StgRec, controller->f24);
        linked->f00 &= clear;
        linked = PS1_P(StgRec, controller->f24); /* Matching form: the field is read twice (reusing the first pointer changes 31 listing lines and the size). */
        linked->f08 += 1;
        obj = PS1_P(StgMove, controller->f28);
        obj->pos.x = -0x1000;
        obj->pos.y = -0x2800;
        obj->pos.z = 0x400;
        obj->fix.x = 0xF0000000;
        obj->fix.y = 0xD8000000;
        obj->fix.z = 0x04000000;
        controller->f06 = controller->f06 + 1;
        return;
    }
    case 1:
        if (controller->f10 == 0x50) {
            controller->state |= 0x80;
            Fade_start_task(0xE);
            controller->f05 = 2;
            controller->f06 = controller->f06 + 1;
        }
        return;
    case 2:
        if (Fade_timer == 0) {
            Pool_apply_flags(4, 0x80);
            controller->f28 = 0;
            controller->f06 = controller->f06 + 1;
        }
        break;
    case 3:
        if (controller->f10 < 0xB4) {
            return;
        }
        controller->f06 = controller->f06 + 1;
        return;
    case 4:
        Cd_enqueue_6(0xB1);
        controller->f06 = controller->f06 + 1;
        return;
    case 5:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010007);
            controller->f06 = controller->f06 + 1;
        }
        break;
    case 6:
        if (Cd_is_reading() != 0) {
            controller->f06 = 0;
            Fade_start_task(7);
            Scene_advance_script_record();
        }
        break;
    }
}

extern u8 St17_scene_06_wait_spawn_record[];
/* Entry 6 in the timeline for scene data 0x06. Start the actors described by
 * St17_scene_06_wait_spawn_record, then wait for Fade_timer to clear before setting phase 3 and
 * clearing state bit 0x80. */
void St17_step_timeline_06_spawn_wait(StgRec *obj) {
    switch (obj->f06) {
    case 0:
        Scene_spawn_record(St17_scene_06_wait_spawn_record);
        obj->f06++;
        break;
    case 1:
        if (Fade_timer == 0) {
            obj->f05 = 3;
            obj->state &= 0x7F;
        }
        break;
    case 2:
        break;
    }
}

void St17_set_stage17_entry_request_saved_pose_b(u8 *unused_0, s32 entry);
extern u8 Stage_request[];
extern u8 St17_scene_06_actor_spawn_record[];

/* Timeline 06 group 1, cue 1 spawns from St17_scene_06_actor_spawn_record at age zero,
 * clears mask 0x02 in the f28 actor and sets shared controller mode 0. */
void St17_cue_timeline_06_spawn_actor(StgRec *cue) {
    u8 *actor_flags;

    if (cue->f10 == 0) {
        actor_flags = PS1_P(u8, cue->f28);
        *actor_flags &= 0xFD;
        Scene_spawn_record(St17_scene_06_actor_spawn_record);
        St17_set_stage17_entry_request_saved_pose_b(Stage_request, 0);
    }
}

/* Timeline 06 (St17_scene_06_after_load_cues) group 1, cue 2: at f10 == 0, spawns the record St17_scene_06_cue_2_spawn_record through Scene_spawn_record. */
void St17_cue_timeline_06_spawn_record_2074(StgRec *obj) {
    if (obj->f10 == 0) {
        Scene_spawn_record(St17_scene_06_cue_2_spawn_record);
    }
}

/* Timeline 06 (St17_scene_06_after_load_cues) group 1, cue 3: at f10 == 0, spawns the record St17_scene_06_cue_3_spawn_record through Scene_spawn_record. */
void St17_cue_timeline_06_spawn_record_2060(StgRec *obj) {
    if (obj->f10 == 0) {
        Scene_spawn_record(St17_scene_06_cue_3_spawn_record);
    }
}

/* The scene 06 timeline cue table selects this empty callback.
 * St17_scene_06_after_load_cues word 21. */
void St17_step_scene_06_timeline_cue_04_group_01_idle(StgRec *unused_0) {}

void Pool_defer_class40_free(u8 *rec);

/* At entry, releases three scene links, repositions the f28 actor and
 * starts shared controller mode 3. At tick 0xC8, marks the cue finished
 * and requests fade 0xA. */
void St17_finish_timeline_06_actor_sequence(StgRec *cue) {
    StgMove *actor;

    if (cue->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, cue->f2C));
        cue->f2C = 0;
        Pool_defer_class40_free(PS1_P(u8, cue->f30));
        cue->f30 = 0;
        Pool_defer_class40_free(PS1_P(u8, cue->f34));
        actor = PS1_P(StgMove, cue->f28);
        cue->f34 = 0;
        actor->pos.y = -0x100;
        actor->pos.x = 0;
        actor->pos.z = 0;
        actor->fix.x = 0;
        *(u32 *)((u8 *)actor + 0x20) = (u32)0xFF << 0x18; /* PS1-layout */
        actor->fix.z = 0;
        actor->flags |= 2;
        St17_set_stage17_entry_request_saved_pose_b(Stage_request, 3);
    }
    if (cue->f10 == 0xC8) {
        cue->state |= 0x80;
        Fade_start_task(0xA);
    }
}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;

/* Requests stage 0x17 at entry `entry`, placed at the player's saved pose (PL_WORK savedPos x, y, z
 * and savedRot y into D_800C3560, D_800C3562, D_800C3564, D_800C356A): the same code as
 * St17_set_stage17_entry_request_saved_pose_a in air_battle_timeline.c. The first argument is unused. */
void St17_set_stage17_entry_request_saved_pose_b(u8 *unused_0, s32 entry) {
    Stage_request_entry = entry;
    D_800C356C[0] = -1;
    Stage_request_stage = 0x17;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
    D_800C3560[0] = Player_work_saved_pos;
    D_800C3562[0] = D_800B55EA;
    D_800C3564[0] = D_800B55EC;
    D_800C356A[0] = D_800B55F2;
}

extern u8 St17_sequence_pair_first_position_2B88;
extern u8 St17_sequence_pair_first_previous_value_2B88;
extern u8 St17_sequence_pair_cursor_2B88[0x10];
extern u32 St17_sequence_pair_first_scripts_2B88[];
extern u32 St17_sequence_pair_first_script_2B88;
/* Reset the first shared byte-script cursor and select its script from St17_sequence_pair_first_scripts_2B88.
 * The script contents are not identified. */
void Stg_sequence_pair_select_first_2B88(s32 script_index) {
    u32 *p = &St17_sequence_pair_first_scripts_2B88[script_index];

    St17_sequence_pair_first_position_2B88 = 0;
    St17_sequence_pair_first_previous_value_2B88 = 0;
    St17_sequence_pair_cursor_2B88[0] = 0;
    St17_sequence_pair_first_script_2B88 = *p;
}

extern u8 St17_sequence_pair_second_position_2B88;
extern u8 St17_sequence_pair_second_previous_value_2B88;
extern u8 St17_sequence_pair_second_value_2B88;
extern u32 St17_sequence_pair_second_scripts_2B88[];
extern u32 St17_sequence_pair_second_script_2B88;
/* Reset the second shared byte-script cursor and select its script from St17_sequence_pair_second_scripts_2B88.
 * The script contents are not identified. */
void Stg_sequence_pair_select_second_2B88(s32 script_index) {
    u32 *p = &St17_sequence_pair_second_scripts_2B88[script_index];

    St17_sequence_pair_second_position_2B88 = 0;
    St17_sequence_pair_second_previous_value_2B88 = 0;
    St17_sequence_pair_second_value_2B88 = 0;
    St17_sequence_pair_second_script_2B88 = *p;
}

/* The two byte-script cursors at 0x80122B88 (PS1-layout view over St17_sequence_pair_cursor_2B88..St17_sequence_pair_second_script_2B88): current bytes, the two index bytes (2 and 5) and the script addresses (8 and 0xC). */
typedef struct {
    u8 first_value;
    u8 f1;
    s8 idx0;
    u8 second_value;
    u8 f4;
    s8 idx1;
    u8 pad[2];
    u32 script0;
    u32 script1;
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);

/* The step that goes with Stg_sequence_pair_select_first_2B88 / _second_2B88: advances both byte-script
 * cursors of the block St17_sequence_pair_cursor_2B88 (0x7E holds, 0x7F restarts at 0, else +1), stores each cursor's
 * current byte and copies them to player f168/f169. The script contents are not identified. */
void Stg_sequence_pair_step_player(void) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgScriptCur *c = (StgScriptCur *)St17_sequence_pair_cursor_2B88; /* PS1-layout */
    s8 t; /* matching: t stays a signed byte (widening it changes twenty listing lines, including load/store scheduling, and shrinks the function from 232 to 224 bytes) */
    s32 n;

    t = PS1_P(s8, St17_sequence_pair_first_script_2B88)[(s8)PS1_RAM_REF(u8, St17_sequence_pair_first_position_2B88) + 1];
    if (t != 0x7E) {
        if (t == 0x7F) {
            PS1_RAM_REF(u8, St17_sequence_pair_first_position_2B88) = 0;
        } else {
            PS1_RAM_REF(u8, St17_sequence_pair_first_position_2B88) = (s8)PS1_RAM_REF(u8, St17_sequence_pair_first_position_2B88) + 1;
        }
    }
    c->first_value = PS1_P(u8, c->script0)[c->idx0];
    c->f1 = c->first_value;
    /* `c->script1` is read 2 times: cached in a local it gives 9 differing lines (232 -> 228 B) (formlint) */
    t = PS1_P(s8, c->script1)[c->idx1 + 1];
    if (t != 0x7E) {
        if (t == 0x7F) {
            c->idx1 = 0;
        } else {
            c->idx1 = c->idx1 + 1;
        }
    }
    n = PS1_P(u8, c->script1)[c->idx1];
    c->second_value = n;
    pl->f168 = c->first_value;
    c->f4 = n;
    pl->f169 = c->second_value; /* matching form: f3 is read back from memory after the stores (the plain `n` changes the register use) */
}


/* Reset the shared stage controller, set Stage_request_entry from the supplied mode,
 * and clear its four shared halfwords. The controller fields retain offset names. */
void St17_request_entry(s8 mode) {
    D_800C356C[0] = -1;
    Stage_request_stage = 0x17;
    Stage_request_entry = mode;
    D_800C3560[0] = 0;
    D_800C3562[0] = 0;
    D_800C3564[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3570[0] = D_800C3571[0] = 0xFF;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A full-screen semi-transparent tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE) at +0x28 in the primitive buffer (pointer in
 * scratchpad 0x70), both linked at the head of the display buffer's ordering table; red is 0 on some frames (scratchpad 0x2 bits). */
void St17_draw_screen_tint(void) {
    TILE *tile;
    DR_MODE *draw_mode;
    StgDB *display;
    u32 timing_flags;
    u8 *prim_base;

    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    timing_flags = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    tile->w = 0x140;
    tile->y0 = 0; /* Matching form: y0 before x0 (the other order changes two lines). */
    tile->x0 = 0;
    tile->h = 0xF0;
    if ((timing_flags & 0x10) ? (timing_flags & 7) : (timing_flags & 3)) {
        tile->r0 = 0;
    } else {
        tile->r0 = 0x64;
    }
    tile->g0 = 0x64;
    tile->b0 = 0x64;
    tile->code |= 2;
    prim_base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    draw_mode = (DR_MODE *)(prim_base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(draw_mode);
    SetDrawMode(draw_mode, 0, 0, 0x4F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    display = PS1_P(StgDB, D_80098934[0]);
    addPrim(&display->ot, tile);
    addPrim(&display->ot, draw_mode);
}

/* The tint scene cue table selects this empty callback.
 * St17_scene_2A_after_load_cues word 1. */
void St17_step_tint_scene_cue_00_idle(StgRec *unused_0) {}
extern u8 St17_tint_scene_cue_01_spawn_record[];
extern u16 St17_tint_scene_cue_01_emitter_positions[12]; /* three tint rows of four halfwords */

u8 * Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
void St17_draw_screen_tint(void);

/* Requests entry 0 and starts the linked actor on tick zero. Sets up
 * three effect emitters on tick 1 and advances the other actor on ticks
 * 21 and 31. Draws the screen tint on every call. */
void St17_step_tint_scene_cue_01(StgRec *controller) {
    StgRec *linked_actor;

    switch (controller->f10) {
    case 0:
        St17_request_entry(0);
        linked_actor = PS1_P(StgRec, controller->f24);
        linked_actor->f00 &= 0xFD;
        linked_actor = PS1_P(StgRec, controller->f24); /* matching form: f24 read twice (a cached local changes 22 lines and shrinks the function from 332 to 316 B) */
        linked_actor->f08 += 1;
        Scene_spawn_record(St17_tint_scene_cue_01_spawn_record);
        Pool_apply_flags(0x60, 0x80);
        break;
    case 1:
        Stg_particle_emitter_spawn_warmed(St17_tint_scene_cue_01_emitter_positions, 4, 1, 0x14, -3, 0);
        Stg_particle_emitter_spawn_warmed(St17_tint_scene_cue_01_emitter_positions + 4, 5, 2, 0x14, -4, 0);
        Stg_particle_emitter_spawn_warmed(St17_tint_scene_cue_01_emitter_positions + 8, 0xA, 3, 0x14, -6, 0);
        break;
    case 21:
    case 31:
        linked_actor = PS1_P(StgRec, controller->f28);
        linked_actor->f08 += 1;
        break;
    }
    St17_draw_screen_tint();
}
extern u8 St17_tint_scene_cue_02_spawn_record[];
extern u16 St17_tint_scene_cue_02_emitter_positions[];

/* Returns the linked actor to its pool and spawns the next actor on
 * tick zero. Sets up two effect emitters on tick 1 and draws the
 * screen tint on every call. */
void St17_step_tint_scene_cue_02(StgRec *controller) {
    switch (controller->f10) {
    case 0:
        Pool_defer_class40_free(PS1_P(u8, controller->f28));
        Scene_spawn_record(St17_tint_scene_cue_02_spawn_record);
        Pool_apply_flags(0x60, 0x80);
        break;
    case 1:
        Stg_particle_emitter_spawn_warmed(St17_tint_scene_cue_02_emitter_positions, 0xA, 3, 0x14, -5, 0);
        Stg_particle_emitter_spawn_warmed(St17_tint_scene_cue_02_emitter_positions + 4, 5, 1, 0x14, -6, 0);
        break;
    case 2:
        break;
    }
    St17_draw_screen_tint();
}

extern u8 St17_tint_scene_cue_03_spawn_record[];
extern u16 St17_tint_scene_cue_03_emitter_position[4]; /* one tint row */

/* Returns the f2C actor to its pool and spawns the next actor on
 * tick zero. Sets up an effect emitter on tick 1 and advances the f30
 * actor on tick 20. Draws the screen tint on every call. */
void St17_step_tint_scene_cue_03(StgRec *controller) {
    StgRec *linked_actor;

    switch (controller->f10) {
    case 0:
        Pool_defer_class40_free(PS1_P(u8, controller->f2C));
        Scene_spawn_record(St17_tint_scene_cue_03_spawn_record);
        Pool_apply_flags(0x60, 0x80);
        break;
    case 1:
        Stg_particle_emitter_spawn_warmed(St17_tint_scene_cue_03_emitter_position, 0xA, 3, 0x14, -5, 0);
        break;
    case 20:
        linked_actor = PS1_P(StgRec, controller->f30);
        linked_actor->f08 += 1;
        break;
    }
    St17_draw_screen_tint();
}

extern u8 St17_scene_handoff_spawn_records[0x28];
extern s32 St17_scene_2A_skip_state;

/* Requests entry 3, changes the linked actor state and clears pools 0x20 and 0x40.
 * Waits for the scene flag to clear, then runs both St17_scene_handoff_spawn_records records after a 30-tick delay. */
void St17_step_scene_handoff_wait(StgRec *record) {
    StgRec *linked;

    switch (record->f06) {
    case 0:
        Pool_defer_class40_free(PS1_P(u8, record->f30));
        St17_request_entry(3);
        linked = PS1_P(StgRec, record->f24);
        linked->f00 |= 2;
        linked = PS1_P(StgRec, record->f24); /* Matching form: the field is read twice (one read for both stores changes the listing). */
        linked->f08 += 1;
        Pool_apply_flags(0x60, 0x80);
        record->f06 = record->f06 + 1;
        return;
    case 1:
        if (record->f10 == 0xAA) {
            St17_scene_2A_skip_state |= 0x80;
            Fade_start_task(0xF);
            record->f06 = record->f06 + 1;
        }
        return;
    case 2:
        if (Fade_timer == 0) {
            Pool_defer_class40_free(PS1_P(u8, record->f24));
            record->state = 0x1E;
            record->f06 = record->f06 + 1;
        }
        break;
    case 3:
        if (record->state != 0) {
            record->state = record->state - 1;
            return;
        }
        Scene_spawn_record(St17_scene_handoff_spawn_records);
        Scene_spawn_record(St17_scene_handoff_spawn_records + 0x14);
        Fade_start_task(7);
        record->f06 = 0;
        Scene_advance_script_record();
        break;
    }
}

u8 *Pool_take_small_effect(void);

/* Places and links the player, then creates one 0x12 effect and nine 0x16 effects.
 * Waits for CD setup before clearing the scene hold bit. */
void St17_step_phase_05_player_and_effect_setup(StgRec *scene) {
    StgFx *effect;
    s32 effect_index;

    switch (scene->f06) {
    case 0: {
        PL_WORK *player = (PL_WORK *)Player_work;

        player->kind = 3;
        player->f09 = 1; /* stored here, not where the asm stores it (after savedRot.y): that order changes 10 lines (the 1 loads after 0x800) */
        player->savedPos.x = 0xA40;
        player->savedPos.y = -0x186B;
        player->savedPos.z = -0xB3C;
        player->savedFix.x = 0x0A400000;
        player->savedFix.y = 0xE7950000;
        player->savedFix.z = 0xF4C40000;
        player->savedRot.y = 0x800;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x84;
        player->carry = 1;
        player->f74 = 0;
        player->f00 |= 3;
        player->fBD |= 0x10;
        /* fixed store order: f170 first changes 7 lines (its store moves above the f00 read) */
        player->carry_addr = scene->f28;
        player->f170 = 0;
        Stg_sequence_pair_select_first_2B88(0);
        Stg_sequence_pair_select_second_2B88(0);
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0x12;
        }
        for (effect_index = 0; effect_index < 9; effect_index++) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 1;
                effect->kind = 0x16;
                effect->f0C = effect_index;
            }
        }
        scene->f06++;
        break;
    }
    case 1:
        if (Fade_timer == 0) {
            St17_scene_2A_skip_state &= ~0x80;
            scene->f06++;
        }
        break;
    case 2: /* kept: without it the compare tree takes case 0 as its root (22 lines) */
        break;
    }
    Stg_sequence_pair_step_player();
}

void Stg_sequence_pair_step_player(void);
extern u8 D_800B55F8;

typedef struct {
    STG_REC_HEAD_PREFIX
} St17SceneActor;
PS1_LAYOUT(St17SceneActor, 0xF);

/* Phase 6 of the scene that sets flag 0x2A. On entry, advance both linked actors,
 * then advance the second actor again at tick 0x1E. Selects byte scripts at ticks 0xA,
 * 0xA0 and 0xD2 and steps both scripts each tick. */
void St17_step_scene_2A_actor_and_script_cues(StgRec *scene) {
    St17SceneActor *actor;

    switch (scene->f10) {
    case 0:
        actor = PS1_P(St17SceneActor, scene->f28);
        actor->f08++;
        actor = PS1_P(St17SceneActor, scene->f2C);
        actor->f08++;
        break;
    case 0xA:
        Stg_sequence_pair_select_first_2B88(3);
        break;
    case 0x1E:
        actor = PS1_P(St17SceneActor, scene->f2C);
        actor->f08++;
        break;
    case 0xA0:
        D_800B55F8 = 0x83;
        Stg_sequence_pair_select_first_2B88(1);
        Stg_sequence_pair_select_second_2B88(1);
        break;
    case 0xD2:
        Stg_sequence_pair_select_first_2B88(2);
        Stg_sequence_pair_select_second_2B88(2);
        break;
    }
    Stg_sequence_pair_step_player();
}

/* The tint scene cue table selects this empty callback.
 * St17_scene_2A_after_load_cues word 15. */
void St17_step_tint_scene_cue_07_idle(StgRec *unused_0) {}

extern u8 St17_saved_player_byte_170;
extern u8 D_800B5320;
extern u32 D_800BC7F0;
extern u8 St17_scene_2A_spawn_record[];
extern u8 St17_scene_2A_camera_commands[];
extern u8 St17_scene_2A_cues[];
s32 Actor_end_check(u8 *);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);

/* Step 0 of St17_scene_2A_phases. Save the player mode, install the initial tables and
 * spawn the scene actors. After the player check and Fade_timer wait, queue
 * stream 0x20010005 and advance to the script step. */
void St17_prepare_scene_2A_stream(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 saved_mode;

    switch (obj->f05) {
    case 0:
        pl->f00 &= 0xFD;
        saved_mode = D_800B5320;
        D_800B5320 = 0;
        St17_saved_player_byte_170 = saved_mode;
        Pool_apply_flags(0x7E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St17_scene_2A_camera_commands);
        ((StgHdlRec *)obj)->script_record = PS1_A(St17_scene_2A_cues); /* PS1-layout: the word at 0xA4 overlaps StgRec's fA4 byte */
        STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0);
        Scene_spawn_record(St17_scene_2A_spawn_record);
        obj->f05 = obj->f05 + 1;
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            Fade_start_task(1);
            obj->f05 = obj->f05 + 1;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            St17_scene_2A_skip_state = 0;
            Cd_enqueue_4_id(0x20010005);
            obj->f05 = 0;
            obj->f06 = 0;
            obj->f07 = 0;
            obj->f04 = obj->f04 + 1;
        }
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

s32 Scene_check_skip_request(void);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St17_scene_2A_after_load_camera_commands[];
extern u32 St17_scene_2A_after_load_cues[];

/* Step 1 of St17_scene_2A_phases. Wait for the CD stream, install the scene tables,
 * then run handler 1. Completion or an accepted skip advances to the
 * step that sets scene flag 0x2A. */
void St17_step_scene_2A_script(StgRec *obj) {
    switch (obj->f05) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St17_scene_2A_after_load_camera_commands);
            ((StgHdlRec *)obj)->script_record = PS1_A(St17_scene_2A_after_load_cues); /* PS1-layout: the word at 0xA4 overlaps StgRec's fA4 byte */
            obj->f05 = obj->f05 + 1;
        }
        break;
    case 1:
        if (obj->f08 != 0xFF) {
            if (Scene_check_skip_request() != 0 && !(St17_scene_2A_skip_state & 0x80)) {
                St17_scene_2A_skip_state = 1;
                obj->f05 = 0;
                obj->f04 = obj->f04 + 1;
            }
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)obj)->script_record)[1])(obj);
        } else {
            obj->f05 = 0;
            obj->f04 = obj->f04 + 1;
        }
        Camera_step_scene_script();
        break;
    }
    Scene_step_script_record();
}

void Cd_enqueue_2(s32, s32, s32);
void Game_advance_pending_chapter(void);
void Sce_flag_set(u32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern s8 D_800A395C;

/* Queues a CD request and waits for the shared stage controller.
 * Updates the player, sets scene flag 0x2A and clears the scene record's active byte. */
void St17_finish_scene_and_set_flag_2A(StgRec *scene) {
    PL_WORK *pl;

    switch (scene->f05) {
    case 0:
        Cd_enqueue_2(0, 1, 0);
        scene->f05 = scene->f05 + 1;
        return;
    case 1:
        D_800C356C[0] = 1;
        Stage_request_stage = 0x1B;
        Stage_request_entry = 8;
        D_800C3560[0] = 0x70;
        D_800C3562[0] = -1;
        D_800C3564[0] = 0xD8;
        D_800C356A[0] = 0xC00;
        D_800C3571[0] = 0xA;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        scene->f05 = scene->f05 + 1;
        return;
    case 2:
        if (D_800C356C[0] == 2) {
            Fog_first_setup();
            pl = (PL_WORK *)Player_work;
            Actor_work_clear((u8 *)pl);
            pl->f168 = 0;
            pl->f169 = 0;
            D_800A395C = 1;
            pl->f00 |= 3;
            pl->f170 = St17_saved_player_byte_170;
            Camera_reset_to_player();
            D_800C356C[0] = D_800C356C[0] + 1;
            Game_advance_pending_chapter();
            Sce_flag_set(0x2A);
            scene->f00 = 0;
        }
        return;
    }
}

extern u32 St17_scene_2A_phases[];

/* Runs the handler of a stage record: calls the function that the table St17_scene_2A_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_d(StgRec *obj) {
    PS1_FN(StgFn, St17_scene_2A_phases[obj->f04])(obj);
}
