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
void Actor_pose_build_yxz(u8 *arg0);
void St17_step_cursor_effect_group(u8 *arg0);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void St17_finish_entry_setup_idle(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St17_step_air_battle_area_00_idle(StgRec *arg0);
void St17_step_air_battle_area_01_idle(StgRec *arg0);
void St17_step_air_battle_area_02_idle(StgRec *arg0);
extern u32 St17_axis_motion_phases[];
void St17_dispatch_axis_motion_phase(ObjHdr *arg0);
void Stg_set_f89_low6(StgRec89 *arg0, s32 arg1);
extern u32 St17_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *arg0);
extern u32 St17_timed_model_animation_phases[];
void St17_dispatch_timed_model_animation_phase(ObjHdr *arg0);
void Stg_particle_start(StgRec *arg0);
void St17_defer_record_48_free_532C(StgRec *arg0);
extern u32 St17_particle_states[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St17_effect_row_kinds[];
void St17_effect_rows_run(ObjHdr *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Stg_start_first_script_cursor(void *arg0, StgInitA *arg1, s32 arg2);
void Stg_start_second_script_cursor(void *arg0, StgInitB *arg1, s32 arg2);
void Stg_step_model_row_script_pair_33_37_a(u8 *rec, void *cur);
extern u8 D_800C4C48[];

/* Group 6 mode 1 selects two scripts and changes from clip 4 to clip 5.
 * In the final mode, four animation frame cues write the top byte of the scene state. */
/* FAKEMATCH(ps1-split, edited body): the scene byte +7 (the top byte of SceneRec f04, the state word) goes in through PS1_SET_WORD_BYTE (a byte store inside a declared word, R1, user 2026-11-19); byte +9 and the counter word as SceneRec f09 / f10 (no hand casts); functest st17_St17_group_06_step_scene_scripts */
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
        if (scene->f09 == 3 && scene->f10 == 0xA) {
            Stg_start_second_script_cursor(obj, (StgInitB *)tab, 2);
            obj->f08 += 1;
        }
        break;
    case 2:
        if (scene->f09 == 3 && scene->f10 == 0x2D) {
            Stg_start_first_script_cursor(obj, (StgInitA *)tab, 2);
            Stg_start_second_script_cursor(obj, (StgInitB *)tab, 0);
        } else if (scene->f09 == 4 && scene->f10 == 1) {
            Stg_start_first_script_cursor(obj, (StgInitA *)tab, 1);
            Stg_start_second_script_cursor(obj, (StgInitB *)tab, 1);
            obj->anim_id = 5;
            obj->f08 += 1;
        }
        break;
    case 3:
        obj->prev_anim_id = 0xFF;
        if (scene->f09 == 4 && scene->f10 == 0xA) {
            obj->f08 += 1;
        }
        break;
    case 4:
        if (scene->f09 == 5) {
            counter = scene->f10;
            if (counter == 1) {
                Stg_start_second_script_cursor(obj, (StgInitB *)tab, 3);
            } else if (counter == 0x1E) {
                Stg_start_first_script_cursor(obj, (StgInitA *)tab, 3);
            }
        }
        switch (obj->fA4) {
        case 3:
            PS1_SET_WORD_BYTE(scene->f04, 3, 1); /* scene byte +7: the state word's top byte */
            break;
        case 0x11:
            PS1_SET_WORD_BYTE(scene->f04, 3, 2); /* scene byte +7: the state word's top byte */
            break;
        case 0x19:
            PS1_SET_WORD_BYTE(scene->f04, 3, 3); /* scene byte +7: the state word's top byte */
            break;
        case 0x20:
            PS1_SET_WORD_BYTE(scene->f04, 3, 4); /* scene byte +7: the state word's top byte */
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
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = St17_first_script_cursor_scripts[script_index];
}

extern u32 St17_second_script_cursor_scripts[];
/* Resets the second script cursor: f11 = 0, fF = 0, f10 = -1, f08 = St17_second_script_cursor_scripts[script_index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = St17_second_script_cursor_scripts[script_index];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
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

    idx = cursor->fE;
    /* NEEDED (formlint plain variants): reread cursor->f04 x3 cached in a new local of the field's
     * own type: 8 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f04)[idx + 1] == 0x7F) {
            cursor->fE = 0;
        } else {
            cursor->fE = idx + 1;
        }
    }
    cursor->fC = PS1_P(u8, cursor->f04)[cursor->fE];
    if ((s8)cursor->fC != cursor->fD) {
        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled((s8)cursor->fC, 0x33, 0x37, 5));
    }
    cursor->fD = cursor->fC;
    idx2 = cursor->f11;
    /* NEEDED (formlint plain variants): reread cursor->f08 x3 cached in a new local of the field's
     * own type: 7 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f08)[idx2 + 1] == 0x7F) {
            cursor->f11 = 0;
        } else {
            cursor->f11 = idx2 + 1;
        }
    }
    cursor->fF = PS1_P(u8, cursor->f08)[cursor->f11];
    if ((s8)cursor->fF != cursor->f10) {
        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled((s8)cursor->fF, 0x33, 0x37, 5));
    }
    cursor->f10 = cursor->fF;
}
