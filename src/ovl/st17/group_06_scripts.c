#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Model_rows_copy_with_delta(u32, u32, s32);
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
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Stg_start_first_script_cursor(void *unused_owner, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor(void *unused_owner, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_33_37_a(u8 *rec, void *cur);
extern u8 D_800C4C48[];

/* Group 6 mode 1 selects two scripts and changes from clip 4 to clip 5.
 * In the final mode, four animation frame cues write the top byte of the scene state. */
/* The scene bytes +7 and +9 and the counter word are SceneRec f07 / f09 / f10 (plain stores and reads since m7-frenb1's SceneRec retype; MATCHING
 * since m7-frenb1fix1). Functest st17_St17_group_06_step_scene_scripts. */
void St17_group_06_step_scene_scripts(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTabRec *tab;
    SceneRec *scene;
    /* NEEDED (formlint plain variants): local anim: u8 -> u32: 1 differing lines. local anim: u8 -> s32:
     * 1 differing lines.
     */
    u8 anim;
    s32 counter;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    scene = (SceneRec *)D_800C4C48;
    obj->prev_anim_id = obj->anim_id;
    tab = (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, 0);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* the word store, then f15E on top: both stay for the match */
        obj->f15E = 0x4210;
        obj->anim_id = 4;
        obj->f78 = 0;
        obj->prev_anim_id = 0xFF;
        tab->f02 = 0;
        Stg_start_first_script_cursor(obj, (StgInitA *)tab, 0);
        Stg_start_second_script_cursor(obj, (StgInitB *)tab, 0);
        obj->f08 += 1;
        break;
    case 1:
        obj->prev_anim_id = 0xFF;
        if (scene->second_selector == 3 && scene->record_frames == 0xA) {
            Stg_start_second_script_cursor(obj, (StgInitB *)tab, 2);
            obj->f08 += 1;
        }
        break;
    case 2:
        if (scene->second_selector == 3 && scene->record_frames == 0x2D) {
            Stg_start_first_script_cursor(obj, (StgInitA *)tab, 2);
            Stg_start_second_script_cursor(obj, (StgInitB *)tab, 0);
        } else if (scene->second_selector == 4 && scene->record_frames == 1) {
            Stg_start_first_script_cursor(obj, (StgInitA *)tab, 1);
            Stg_start_second_script_cursor(obj, (StgInitB *)tab, 1);
            obj->anim_id = 5;
            obj->f08 += 1;
        }
        break;
    case 3:
        obj->prev_anim_id = 0xFF;
        if (scene->second_selector == 4 && scene->record_frames == 0xA) {
            obj->f08 += 1;
        }
        break;
    case 4:
        if (scene->second_selector == 5) {
            counter = scene->record_frames;
            if (counter == 1) {
                Stg_start_second_script_cursor(obj, (StgInitB *)tab, 3);
            } else if (counter == 0x1E) {
                Stg_start_first_script_cursor(obj, (StgInitA *)tab, 3);
            }
        }
        switch (obj->fA4) {
        case 3:
            scene->f07 = 1; /* scene byte +7, the top byte of main's state word D_800C4C4C */
            break;
        case 0x11:
            scene->f07 = 2; /* scene byte +7, the top byte of main's state word D_800C4C4C */
            break;
        case 0x19:
            scene->f07 = 3; /* scene byte +7, the top byte of main's state word D_800C4C4C */
            break;
        case 0x20:
            scene->f07 = 4; /* scene byte +7, the top byte of main's state word D_800C4C4C */
            break;
        }
        break;
    }
    Stg_step_model_row_script_pair_33_37_a((u8 *)obj, tab);
    anim = obj->anim_id;
    if (anim != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, anim, tab->f02);
        return;
    }
    Actor_anim_tick_b(obj);
}

extern u32 St17_first_script_cursor_scripts[];
/* Resets the first script cursor: fE = 0, fC = 0, fD = -1, f04 = St17_first_script_cursor_scripts[script_index]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St17_first_script_cursor_scripts[script_index];
}

extern u32 St17_second_script_cursor_scripts[];
/* Resets the second script cursor: f11 = 0, fF = 0, f10 = -1, f08 = St17_second_script_cursor_scripts[script_index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St17_second_script_cursor_scripts[script_index];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 first_script;        /* 0x04 */
    u32 second_script;        /* 0x08 */
    u8 first_value;          /* 0x0C */
    s8 first_previous;          /* 0x0D */
    s8 first_index;          /* 0x0E */
    u8 second_value;          /* 0x0F */
    s8 second_previous;         /* 0x10 */
    s8 second_index;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
/* Steps the two byte scripts (f04 indexed by fE, f08 indexed by f11): the next byte 0x7E holds the index, 0x7F wraps it to 0, anything else advances it.
 * The byte at the index goes to fC (fF); when it differs from fD (f10), Model_rows_copy_with_delta(rec f88, 0x110010 (0x130012), Math_pack_divmod_scaled(byte, 0x33, 0x37, 5)) is called. fD (f10) then takes the byte. */
void Stg_step_model_row_script_pair_33_37_a(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *cursor = (StgScriptCur *)cur;
    /* NEEDED (formlint plain variants): local idx: s8 -> s32: 16 differing lines.
     */
    s8 idx;
    /* NEEDED (formlint plain variants): local idx2: s8 -> s32: 18 differing lines, size 328 -> 320
     * B.
     */
    s8 idx2;

    idx = cursor->first_index;
    /* NEEDED (formlint plain variants): reread cursor->f04 x3 cached in a new local of the field's
     * own type: 8 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->first_script)[idx + 1] == 0x7F) {
            cursor->first_index = 0;
        } else {
            cursor->first_index = idx + 1;
        }
    }
    cursor->first_value = PS1_P(u8, cursor->first_script)[cursor->first_index];
    if ((s8)cursor->first_value != cursor->first_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled((s8)cursor->first_value, 0x33, 0x37, 5));
    }
    cursor->first_previous = cursor->first_value;
    idx2 = cursor->second_index;
    /* NEEDED (formlint plain variants): reread cursor->f08 x3 cached in a new local of the field's
     * own type: 7 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->second_script)[idx2 + 1] == 0x7F) {
            cursor->second_index = 0;
        } else {
            cursor->second_index = idx2 + 1;
        }
    }
    cursor->second_value = PS1_P(u8, cursor->second_script)[cursor->second_index];
    if ((s8)cursor->second_value != cursor->second_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled((s8)cursor->second_value, 0x33, 0x37, 5));
    }
    cursor->second_previous = cursor->second_value;
}
