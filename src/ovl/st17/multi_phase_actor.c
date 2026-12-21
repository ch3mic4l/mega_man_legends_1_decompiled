#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
#include "actorhelpers.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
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
void Stg_start_first_script_cursor_e(void *unused_owner, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_e(void *unused_owner, StgInitB *cursor, s32 script_index);
/* A message-script record (PS1-layout): two halfwords at the start, then the script cursors that Stg_start_first_script_cursor_e / Stg_start_second_script_cursor_e set up. */
typedef struct {
    s16 wait_ticks;        /* 0x00 */
    s16 anim_change_arg;        /* 0x02 */
    u8 pad4[0x10];
} StgMsgCur;
PS1_LAYOUT(StgMsgCur, 0x14);
/* Sequencer on f09, driven by the scene record (scene_rec: its f09 and f10 are tested) and the cursor record (cursor). A = Stg_start_first_script_cursor_e(rec, cursor, n), B = Stg_start_second_script_cursor_e(rec, cursor, n); step = f09++.
 * 0: fA4 == 0xE: fAD = 0xFF, cursor f02 = 0xE, step.
 * 1: fAD = 0xFF; scene f09 == 0, scene f10: 0x14 B(1); 0x28 B(0xB); 0x5F B(0); 0x78 A(1) B(0xA); 0x8C B(1); 0x96 B(0xA); 0xC8 B(1); 0xDC A(3) B(2) step.
 * 2: scene f09 == 1, f10 == 1: fAC = 0xA, f02 = 0, A(2), B(6), step.
 * 3: fA7 == -1: cursor f00 counts up to 0x1E, then f00 = 0 and step.
 * 4: fAC = 0xB, f02 = 0, A(0), B(0xB), step.
 * 5: scene f09 == 2, f10: 10 A(8) B(4); 25 B(0xB); 48 B(4). Scene f09 == 4, f10 == 1: fAC = 0xC, f02 = 0, A(2), B(0xC), step.
 * 6: fAD = 0xFF; f00 counts up to 0xA, then A(4), f00 = 0, step.
 * 7: scene f09 == 4, f10: 0x19 B(1); 0x37 B(0xC); 0x55 A(2) B(5); 0x7D B(0xC); 0xC3 B(1). Scene f09 == 5, f10 == 1: fAC = 0xD, f02 = 0, A(5), B(7), step.
 * 8: fA4 == 0xE: fAD = 0xFF, f02 = 0xE, A(7), B(0xD), step.
 * 9: fAD = 0xFF; scene f10: 0x32 A(5) B(7); 0x3C B(0xD); 0x64 B(7); 0x78 A(7) B(0xD) step.
 * 10: fA4 == 0x20: fAD = 0xFF, f02 = 0x20, step.
 * 11: fAD = 0xFF; scene f10 0xAA: A(5) B(7); 0xC8: A(7) B(0xD) step.
 * 12: scene f10 == 0xF3: A(5), B(8). */
void St17_step_multi_phase_scene_actor(StgRec *obj, void *scene, void *cur) {
    StgRec *scene_rec = (StgRec *)scene; /* main's scene record, read through the record view */
    StgMsgCur *cursor = (StgMsgCur *)cur;

    switch (obj->f09) {
    case 0:
        if (obj->fA4 == 0xE) {
            obj->prev_anim_id = 0xFF;
            cursor->anim_change_arg = 0xE;
            goto step;
        }
        break;
    case 1:
        obj->prev_anim_id = 0xFF;
        if (scene_rec->f09 == 0) {
            switch (scene_rec->f10) {
            case 0x14:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 1);
                break;
            case 0x28:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xB);
                break;
            case 0x5F:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0);
                break;
            case 0x78:
                Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 1);
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xA);
                break;
            case 0x8C:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 1);
                break;
            case 0x96:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xA);
                break;
            case 0xC8:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 1);
                break;
            case 0xDC:
                Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 3);
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 2);
                goto step;
            }
        }
        break;
    case 2:
        if (scene_rec->f09 == 1 && scene_rec->f10 == 1) {
            obj->anim_id = 0xA;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 2);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 6);
            goto step;
        }
        break;
    case 3:
        if (obj->fA7 == -1) {
            if (cursor->wait_ticks < 0x1E) {
                cursor->wait_ticks++;
                break;
            }
            cursor->wait_ticks = 0;
            goto step;
        }
        break;
    case 4:
        obj->anim_id = 0xB;
        cursor->anim_change_arg = 0;
        Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 0);
        Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xB);
        goto step;
    case 5:
        if (scene_rec->f09 == 2) {
            switch (scene_rec->f10) {
            case 10:
                Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 8);
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 4);
                break;
            case 25:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xB);
                break;
            case 48:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 4);
                break;
            }
        } else if (scene_rec->f09 == 4) {
            if (scene_rec->f10 == 1) {
                obj->anim_id = 0xC;
                cursor->anim_change_arg = 0;
                Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 2);
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xC);
                goto step;
            }
        }
        break;
    case 6:
        obj->prev_anim_id = 0xFF;
        if (cursor->wait_ticks < 0xA) {
            cursor->wait_ticks++;
            break;
        }
        Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 4);
        cursor->wait_ticks = 0;
        goto step;
    case 7:
        if (scene_rec->f09 == 4) {
            switch (scene_rec->f10) {
            case 0x19:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 1);
                break;
            case 0x37:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xC);
                break;
            case 0x55:
                Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 2);
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 5);
                break;
            case 0x7D:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xC);
                break;
            case 0xC3:
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 1);
                break;
            }
        } else if (scene_rec->f09 == 5) {
            if (scene_rec->f10 == 1) {
                obj->anim_id = 0xD;
                cursor->anim_change_arg = 0;
                Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 5);
                Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 7);
                goto step;
            }
        }
        break;
    case 8:
        if (obj->fA4 == 0xE) {
            obj->prev_anim_id = 0xFF;
            cursor->anim_change_arg = 0xE;
            /* the same two calls as case 9 / 0x78 and case 11 / 0xC8, repeated per arm: a goto into one of them changes the call setup */
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 7);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xD);
            goto step;
        }
        break;
    case 9:
        obj->prev_anim_id = 0xFF;
        switch (scene_rec->f10) {
        case 0x32:
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 5);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 7);
            break;
        case 0x3C:
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xD);
            break;
        case 0x64:
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 7);
            break;
        case 0x78:
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 7);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xD);
            goto step;
        }
        break;
    case 10:
        if (obj->fA4 == 0x20) {
            obj->prev_anim_id = 0xFF;
            cursor->anim_change_arg = 0x20;
            goto step;
        }
        break;
    case 11:
        obj->prev_anim_id = 0xFF;
        if (scene_rec->f10 == 0xAA) {
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 5);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 7);
        } else if (scene_rec->f10 == 0xC8) {
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 7);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 0xD);
step:
            obj->f09++;
        }
        break;
    case 12:
        if (scene_rec->f10 == 0xF3) {
            Stg_start_first_script_cursor_e(obj, (StgInitA *)cursor, 5);
            Stg_start_second_script_cursor_e(obj, (StgInitB *)cursor, 8);
        }
        break;
    }
}

extern u32 St17_first_script_cursor_scripts_e[];
/* Resets the first script cursor: fE = 0, fC = 0, fD = -1, f04 = St17_first_script_cursor_scripts_e[script_index]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_e(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St17_first_script_cursor_scripts_e[script_index];
}

extern u32 St17_second_script_cursor_scripts_e[];
/* Resets the second script cursor: f11 = 0, fF = 0, f10 = -1, f08 = St17_second_script_cursor_scripts_e[script_index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_e(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St17_second_script_cursor_scripts_e[script_index];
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
 * The byte at the index goes to fC (fF); when it differs from fD (f10), Model_rows_copy_with_delta(rec f88, 0x110010 (0x130012), Math_pack_divmod_scaled(byte, 0x2A, 0x40, 6)) is called. fD (f10) then takes the byte. */
void Stg_step_model_row_script_pair_2A_40_a(StgRec *obj, void *cur) {
    StgScriptCur *cursor = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = cursor->first_index;
    /* `cursor->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->first_script)[idx + 1] == 0x7F) {
            cursor->first_index = 0;
        } else {
            cursor->first_index = idx + 1;
        }
    }
    cursor->first_value = PS1_P(u8, cursor->first_script)[cursor->first_index];
    if ((s8)cursor->first_value != cursor->first_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled((s8)cursor->first_value, 0x2A, 0x40, 6));
    }
    cursor->first_previous = cursor->first_value;
    idx2 = cursor->second_index;
    /* `cursor->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->second_script)[idx2 + 1] == 0x7F) {
            cursor->second_index = 0;
        } else {
            cursor->second_index = idx2 + 1;
        }
    }
    cursor->second_value = PS1_P(u8, cursor->second_script)[cursor->second_index];
    if ((s8)cursor->second_value != cursor->second_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled((s8)cursor->second_value, 0x2A, 0x40, 6));
    }
    cursor->second_previous = cursor->second_value;
}
