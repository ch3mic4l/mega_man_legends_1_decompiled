#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgmove.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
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
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_start_first_script_cursor_b(void *unused_owner, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_b(void *unused_owner, StgInitB *cursor, s32 script_index);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Stg_step_model_row_script_pair_33_37_b(u8 *rec, void *cur);
extern s32 D_800C4C58;

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD (unsigned), then switches on f08 with t = rec + 0x4E0.
 * 0: f00 |= 2, Table_lookup_entry_stage(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAC = 6, fAD = 0xFF, f78 = 0, t f02 = 0x37, t f00 = 0, Stg_start_first_script_cursor_b(rec, t, 0), Stg_start_second_script_cursor_b(rec, t, 0), f08++, then as 1.
 * 1: f08++ when t f00 == 0x92. 2: fAC = 7, t f02 = 0, f08++. 3: f08++ when fA7 == -1. 4: fAC = 8, f08++. 5: nothing.
 * Then t f00 += 1 and, by Scene_work.f10 (the scene counter, D_800C4C58): 0x1E, 0x37, 0x91: Stg_start_second_script_cursor_b(rec, t, 1); 0x87: Stg_start_first_script_cursor_b(rec, t, 1) and Stg_start_second_script_cursor_b(rec, t, 0); 0x2D, 0xAF: Stg_start_second_script_cursor_b(rec, t, 0).
 * Then Stg_step_model_row_script_pair_33_37_b(rec, t). If fAC differs from fAD, Actor_anim_select_yaw_pose(rec, fAC, t f02); else Actor_anim_tick_b(rec). */
void St17_group_06_step_clips_and_cued_scripts(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgInit *t;
    u8 a; /* byte-wide as fAC and fAD are: a u32 or s32 local gives 1 differing line (formlint) */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    t = (StgInit *)obj->f4E0;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, 0);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is stored again next, as in the original */
        obj->f15E = 0x4210;
        obj->anim_id = 6;
        obj->prev_anim_id = 0xFF;
        obj->f78 = 0;
        t->anim_entry = 0x37;
        t->frame = 0;
        Stg_start_first_script_cursor_b(obj, t, 0);
        Stg_start_second_script_cursor_b(obj, t, 0);
        obj->f08 += 1;
        /* fall through */
    case 1:
        if (t->frame == 0x92) {
            obj->f08 += 1;
        }
        break;
    case 2:
        obj->anim_id = 7;
        t->anim_entry = 0;
        obj->f08 += 1;
        break;
    case 3:
        if (obj->fA7 == -1) {
            obj->f08 += 1;
        }
        break;
    case 4:
        obj->anim_id = 8;
        obj->f08 += 1;
        break;
    case 5: /* empty arm kept: the jump table has six entries */
        break;
    }
    t->frame += 1;
    switch (Scene_work.record_frames) { /* the arms with identical bodies (0x1E, 0x37, 0x91) are separate blocks in the original: merged, cc1 compiles them to one shared block */
    case 0x1E:
        Stg_start_second_script_cursor_b(obj, t, 1);
        break;
    case 0x37:
        Stg_start_second_script_cursor_b(obj, t, 1);
        break;
    case 0x87:
        Stg_start_first_script_cursor_b(obj, t, 1);
        Stg_start_second_script_cursor_b(obj, t, 0);
        break;
    case 0x91:
        Stg_start_second_script_cursor_b(obj, t, 1);
        break;
    case 0xAF:
    case 0x2D:
        Stg_start_second_script_cursor_b(obj, t, 0);
        break;
    }
    Stg_step_model_row_script_pair_33_37_b((u8 *)obj, t);
    a = obj->anim_id;
    if (a != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, a, t->anim_entry);
        return;
    }
    Actor_anim_tick_b(obj);
}

extern u32 St17_first_script_cursor_scripts_b[];
/* Resets the first script cursor of cursor: fE = fC = 0, fD = -1, f04 = St17_first_script_cursor_scripts_b[script_index]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_b(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St17_first_script_cursor_scripts_b[script_index];
}

extern u32 St17_second_script_cursor_scripts_b[];
/* Resets the second script cursor of cursor: f11 = fF = 0, f10 = -1, f08 = St17_second_script_cursor_scripts_b[script_index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_b(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St17_second_script_cursor_scripts_b[script_index];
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
/* Steps the two byte scripts of cur (first at f04 and fE, second at f08 and f11): next byte 0x7E holds, 0x7F wraps to 0, else advances. When the byte read (fC, then fF) differs from the previous one (fD, then f10), calls Model_rows_copy_with_delta(rec f88, 0x110010, Math_pack_divmod_scaled(byte, 0x33, 0x37, 5)) (0x130012 for the second). */
void Stg_step_model_row_script_pair_33_37_b(u8 *rec, void *cur) {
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

/* The script cursors (two text streams) at 0x4 of the sub-record handed to St17_group_06_step_text_cursors and St17_group_09_step_text_cursors (PS1-layout). */
typedef struct {
    u8 pad0[4];
    s8 first_index, first_delay, second_index, second_delay;
    u32 first_script, second_script;
} StgTxtCur;
PS1_LAYOUT(StgTxtCur, 0x10);

extern u32 St17_text_pair_first_scripts[];

/* Restarts the first text script of the cursor record: index f4 and delay f5
 * to 0, script address f8 from St17_text_pair_first_scripts[script_index]. Group 06's copy (St17_group_06_step_text_cursors
 * steps the pair); _b (group 09, St17_text_pair_first_scripts_b) and _c (group 0B, St17_text_pair_first_scripts_c) are the same code. */
void St17_text_pair_select_first(StgTxtCur *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_script = St17_text_pair_first_scripts[script_index];
    cursor->first_delay = 0;
}

extern u32 St17_text_pair_second_scripts[];

/* Restarts the second text script of the cursor record: index f6 and delay f7
 * to 0, script address fC from St17_text_pair_second_scripts[script_index]. Group 06's copy; _b (group 09, St17_text_pair_second_scripts_b)
 * and _c (group 0B, St17_text_pair_second_scripts_c) are the same code. */
void St17_text_pair_select_second(StgTxtCur *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_script = St17_text_pair_second_scripts[script_index];
    cursor->second_delay = 0;
}

/* Step group 06's two timed text cursors. Decrement a pending delay,
 * hold at 0x7E or restart at 0x7F, then submit a glyph and its delay. */
void St17_group_06_step_text_cursors(u8 *obj_bytes, StgTxtCur *cursor) {
    /* The text pointer is re-read at every use (a local copy changes the register use and the load order). */
    if (cursor->first_delay == 0) {
        if (PS1_P(s8, cursor->first_script)[cursor->first_index] != 0x7E) {
            if (PS1_P(s8, cursor->first_script)[cursor->first_index] == 0x7F) {
                cursor->first_index = 0;
            }
            Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x110010, Math_pack_divmod_scaled(PS1_P(s8, cursor->first_script)[cursor->first_index], 0x33, 0x37, 5));
            cursor->first_delay = PS1_P(s8, cursor->first_script)[cursor->first_index + 1];
            cursor->first_index = cursor->first_index + 2;
        }
    } else {
        cursor->first_delay = cursor->first_delay - 1;
    }
    if (cursor->second_delay == 0) {
        if (PS1_P(s8, cursor->second_script)[cursor->second_index] != 0x7E) {
            if (PS1_P(s8, cursor->second_script)[cursor->second_index] == 0x7F) {
                cursor->second_index = 0;
            }
            Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x130012, Math_pack_divmod_scaled(PS1_P(s8, cursor->second_script)[cursor->second_index], 0x33, 0x37, 5));
            cursor->second_delay = PS1_P(s8, cursor->second_script)[cursor->second_index + 1];
            cursor->second_index = cursor->second_index + 2;
        }
    } else {
        cursor->second_delay = cursor->second_delay - 1;
    }
}

void Actor_anim_unpack_pose(u8 *rec);
void Actor_pose_build_yaw(u8 *rec);
void St17_group_06_step_text_cursors(u8 *, StgTxtCur *);
extern u8 D_800C4C48[];

/* Group 6 mode 3 saves the pose and updates the actor's movement.
 * During scene phase 6, selected ticks reset one of two timed text cursors. */
void St17_group_06_step_motion_and_timed_text(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgTxtCur *cursor;
    SceneRec *scene;
    s32 scene_counter;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    scene = (SceneRec *)D_800C4C48;
    cursor = (StgTxtCur *)actor->f4E0;
    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, 0);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->vel_x = 0;
        actor->vel_y = 0;
        actor->vel_z = 0;
        actor->f0C = 0;
        actor->f0D = 0;
        St17_text_pair_select_first(cursor, 0);
        St17_text_pair_select_second(cursor, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        actor->f08 += 1;
        break;
    case 2:
        actor->vel_z = 0x20;
        actor->f08 += 1;
        /* fall through */
    case 3:
        Actor_move_by_heading((u8 *)actor, actor->vel_z, 0, 0);
        Actor_anim_tick_b(actor);
        break;
    case 1:
    case 4:
        Actor_anim_unpack_pose((u8 *)actor);
        Actor_pose_build_yaw((u8 *)actor);
        break;
    }
    if (scene->second_selector == 6) {
        scene_counter = scene->record_frames;
        /* one test per value, in the original's order: grouped with || (identical bodies merged), cc1 compiles a different chain */
        if (scene_counter == 0x2D) {
            St17_text_pair_select_first(cursor, 1);
        } else if (scene_counter == 0x35) {
            St17_text_pair_select_first(cursor, 0);
        } else if (scene_counter == 0x41) {
            St17_text_pair_select_second(cursor, 2);
        } else if (scene_counter == 0x96) {
            St17_text_pair_select_second(cursor, 0);
        } else if (scene_counter == 0xA0) {
            St17_text_pair_select_first(cursor, 1);
        } else if (scene_counter == 0xA8) {
            St17_text_pair_select_first(cursor, 0);
        } else if (scene_counter == 0xC8) {
            St17_text_pair_select_first(cursor, 1);
        } else if (scene_counter == 0xD0) {
            St17_text_pair_select_first(cursor, 0);
        } else if (scene_counter == 0xDA) {
            St17_text_pair_select_second(cursor, 1);
        } else if (scene_counter == 0xE6) {
            St17_text_pair_select_second(cursor, 0);
        }
        St17_group_06_step_text_cursors((u8 *)actor, cursor);
    }
}

void St17_step_actor_script_pair(void *rec, void *block);
extern u32 St17_timed_paired_script_actor_handlers[];

/* Per-frame update of the timed paired-script actor (state table St17_timed_paired_script_actor_handlers, entry 0 St17_init_timed_paired_script_actor); St17_pool_40_kind_06_handlers +0x14. */
/* Per-frame step of a stage object: runs the handler St17_timed_paired_script_actor_handlers[f09], calls Actor_anim_tick_b when f0D is 0,
 * then calls St17_step_actor_script_pair with the record and the block at +0x4E0. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across dispatch and optional animation for the tail call (refused 2026-10-26, reaffirmed by R2). */
void St17_timed_paired_script_actor_update(ObjHdr *h) {
    u8 *sub = (u8 *)h + 0x4E0; /* PS1-layout */

    PS1_FN(StgFn, St17_timed_paired_script_actor_handlers[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)h);
    }
    St17_step_actor_script_pair((StgRec *)h, sub);
}

void Stg_init_script_pair_cursor(StgRec *unused, StgTabRec *t, s32 script_index);

/* State 0 of the timed paired-script actor (St17_timed_paired_script_actor_handlers[0], before St17_step_timed_paired_script_cues): sets scale, colour
 * 0x4210 and f00 mask 0x02, starts clip 1, cues paired script 6 on the +0x4E0 cursor (Stg_init_script_pair_cursor) and advances f09. */
void St17_init_timed_paired_script_actor(StgRec *obj) {
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f00 |= 0x2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
    Stg_init_script_pair_cursor(obj, (StgTabRec *)obj->f4E0, 6);
    obj->f0D = 0;
    obj->f09 += 1;
}

/* Runs the timed cues from St17_timed_paired_script_actor_handlers[1].
 * At fixed scene ticks, loads paired halfword scripts 0–5 and starts clips 2 and 3.
 * The cursor is passed to six C calls that the compiler merges onto one jal
 * (user ruling 2026-11-10 counts the C calls). */
void St17_step_timed_paired_script_cues(StgRec *actor) {
    StgTabRec *cursor = (StgTabRec *)actor->f4E0;

    switch (D_800C4C58) {
    case 0x1E:
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        Stg_init_script_pair_cursor(actor, cursor, 0);
        break;
    case 0x2D:
        Stg_init_script_pair_cursor(actor, cursor, 1);
        break;
    case 0x5F:
        Stg_init_script_pair_cursor(actor, cursor, 2);
        break;
    case 0x64:
        Stg_init_script_pair_cursor(actor, cursor, 3);
        break;
    case 0x78:
        Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
        break;
    case 0x8C:
        Stg_init_script_pair_cursor(actor, cursor, 4);
        break;
    case 0xBE:
        Stg_init_script_pair_cursor(actor, cursor, 5);
        break;
    }
}

extern u32 St17_first_model_row_sequences[];
extern u32 St17_second_model_row_sequences[];

/* Resets the halfword scripts of t: f04 = f00 = f0A = f06 = 0, f08 = f02 = -1, f0C = St17_first_model_row_sequences[script_index], f10 = St17_second_model_row_sequences[script_index]. */
void Stg_init_script_pair_cursor(StgRec *unused, StgTabRec *t, s32 script_index) {
    t->f04 = 0;
    t->f00 = 0;
    t->f0A = 0;
    t->f06 = 0;
    t->f08 = -1;
    t->f02 = -1;
    t->f0C = St17_first_model_row_sequences[script_index];
    t->f10 = St17_second_model_row_sequences[script_index];
}

/* Steps the two halfword scripts of the block at the record's +0x4E0 (St17_timed_paired_script_actor_update, every frame):
 * pointer f0C / index f04, then pointer f10 / index f0A; a next halfword of 0x3FFF holds, 0x7FFF wraps to 0, else advances.
 * When the value read (f00, f06) differs from the previous one (f02, f08), it goes to the model record at f88 through
 * Math_pack_divmod_scaled(value, 0x33, 0x37, 5) and Model_rows_copy_with_delta (pairs 0x110010, then 0x130012). The previous value is then updated. */
void St17_step_actor_script_pair(void *rec, void *block) {
    StgTabRec *scripts = (StgTabRec *)block;
    u32 val;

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
    val = *(u16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2);
    scripts->f00 = val;
    if ((s16)val != scripts->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x110010, Math_pack_divmod_scaled((s16)val, 0x33, 0x37, 5));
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
    val = *(u16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2);
    scripts->f06 = val;
    if ((s16)val != scripts->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x130012, Math_pack_divmod_scaled((s16)val, 0x33, 0x37, 5));
    }
    scripts->f08 = scripts->f06;
}

void Stg_start_first_script_cursor_c(void *unused_owner, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_c(void *unused_owner, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_rows_10_12_a(u8 *rec, void *cur);
extern u8 D_800C4C51;

/* Group 9 mode 1 saves the pose and starts the two byte-script cursors.
 * Scene phase 3 starts the first timed script change before later tick-based resets. */
void St17_group_09_step_early_scene_scripts(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgInit *cursor;
    u8 clip; /* NEEDED (formlint): u32 or s32 gives 1 differing line */

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    cursor = (StgInit *)actor->f4E0;
    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, 0);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* f15E is stored again next, as in the original */
        actor->f15E = 0x4210;
        actor->anim_id = 1;
        actor->f78 = 0;
        actor->prev_anim_id = 0xFF;
        cursor->anim_entry = 0;
        Stg_start_first_script_cursor_c(actor, cursor, 0);
        Stg_start_second_script_cursor_c(actor, cursor, 0);
        actor->f08 += 1;
        break;
    case 1:
        actor->prev_anim_id = 0xFF;
        if (D_800C4C51 == 3 && D_800C4C58 == 0xA) {
            Stg_start_first_script_cursor_c(actor, cursor, 2);
            actor->f08 += 1;
        }
        break;
    case 2:
        switch (D_800C4C58) { /* 0x1E and 0x46 have identical bodies, kept apart as in the original layout */
        case 0x1E:
            Stg_start_second_script_cursor_c(actor, cursor, 2);
            break;
        case 0x32:
            Stg_start_first_script_cursor_c(actor, cursor, 2);
            break;
        case 0x46:
            Stg_start_second_script_cursor_c(actor, cursor, 2);
            break;
        case 0x8C:
            Stg_start_first_script_cursor_c(actor, cursor, 2);
            /* fall through */
        case 0x3C:
            Stg_start_second_script_cursor_c(actor, cursor, 1);
            break;
        }
        break;
    }
    Stg_step_model_row_script_pair_rows_10_12_a((u8 *)actor, cursor);
    clip = actor->anim_id;
    if (clip != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, clip, cursor->anim_entry);
        return;
    }
    Actor_anim_tick_b(actor);
}

extern u32 St17_first_script_cursor_scripts_c[];
/* Resets the first script cursor of cursor: fE = fC = 0, fD = -1, f04 = St17_first_script_cursor_scripts_c[script_index]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_c(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St17_first_script_cursor_scripts_c[script_index];
}

extern u32 St17_second_script_cursor_scripts_c[];
/* Resets the second script cursor of cursor: f11 = fF = 0, f10 = -1, f08 = St17_second_script_cursor_scripts_c[script_index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_c(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St17_second_script_cursor_scripts_c[script_index];
}

/* Steps the two byte scripts of cur (first at f04 and fE, second at f08 and f11): next byte 0x7E holds, 0x7F wraps to 0, else advances. When the byte read (fC, then fF) differs from the previous one (fD, then f10), calls Model_rows_copy_with_delta(rec f88, 0x10000F, Math_pack_divmod_scaled(byte, 0x33, 0x37, 5)) (0x120011 for the second). */
void Stg_step_model_row_script_pair_rows_10_12_a(u8 *rec, void *cur) {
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
        Model_rows_copy_with_delta(obj->f88, 0x10000F, Math_pack_divmod_scaled((s8)cursor->first_value, 0x33, 0x37, 5));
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
        Model_rows_copy_with_delta(obj->f88, 0x120011, Math_pack_divmod_scaled((s8)cursor->second_value, 0x33, 0x37, 5));
    }
    cursor->second_previous = cursor->second_value;
}

void Stg_start_first_script_cursor_d(void *unused_owner, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_d(void *unused_owner, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_rows_10_12_b(u8 *rec, void *cur);

/* Group 9 mode 2 saves the pose and starts clip 1 and two byte scripts.
 * The phase 3 and 4 cues reset the cursors and select clip 2. */
/* FAKEMATCH(addr-across-call): the scene record's address is set before the switch and held across the calls to its f09 and f10 reads (refused 2026-11-09, st19 St19_step_actor_clip_07_script_cues) */
void St17_group_09_step_scene_scripts(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgInit *t;
    SceneRec *scene;
    u8 a; /* fAC's byte width: as u32 or s32 it is 1 differing line (formlint) */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    scene = (SceneRec *)D_800C4C48;
    obj->prev_anim_id = obj->anim_id;
    t = (StgInit *)obj->f4E0;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, 0);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is stored again next, as in the original */
        obj->f15E = 0x4210;
        obj->anim_id = 1;
        obj->f78 = 0;
        obj->prev_anim_id = 0xFF;
        t->anim_entry = 0;
        Stg_start_first_script_cursor_d(obj, t, 1);
        Stg_start_second_script_cursor_d(obj, t, 0);
        obj->f08 += 1;
        break;
    case 1:
        obj->prev_anim_id = 0xFF;
        if (D_800C4C51 == 3) {
            if (D_800C4C58 == 0x37) {
                Stg_start_first_script_cursor_d(obj, t, 3);
            } else if (D_800C4C58 == 0x41) {
                Stg_start_second_script_cursor_d(obj, t, 2);
                obj->f08 += 1;
            }
        }
        break;
    case 2:
        if (D_800C4C51 == 3 && D_800C4C58 == 0x73) {
            Stg_start_second_script_cursor_d(obj, t, 0);
        } else if (scene->second_selector == 4) {
            if (scene->record_frames == 1) {
                obj->anim_id = 2;
                Stg_start_first_script_cursor_d(obj, t, 1);
                Stg_start_second_script_cursor_d(obj, t, 1);
                obj->f08 += 1;
            }
        }
        break;
    case 3:
        switch (D_800C4C58) {
        case 0x28:
        case 0xA:
            Stg_start_second_script_cursor_d(obj, t, 3);
            break;
        case 0x4B:
        case 0x1E:
            Stg_start_second_script_cursor_d(obj, t, 1);
            break;
        case 0x5A:
            Stg_start_first_script_cursor_d(obj, t, 3);
            break;
        }
        break;
    }
    Stg_step_model_row_script_pair_rows_10_12_b((u8 *)obj, t);
    a = obj->anim_id;
    if (a != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, a, t->anim_entry);
        return;
    }
    Actor_anim_tick_b(obj);
}

extern u32 St17_first_script_cursor_scripts_d[];
/* Resets the first script cursor of cursor: fE = fC = 0, fD = -1, f04 = St17_first_script_cursor_scripts_d[script_index]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_d(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St17_first_script_cursor_scripts_d[script_index];
}

extern u32 St17_second_script_cursor_scripts_d[];
/* Resets the second script cursor of cursor: f11 = fF = 0, f10 = -1, f08 = St17_second_script_cursor_scripts_d[script_index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_d(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St17_second_script_cursor_scripts_d[script_index];
}

/* Steps the two byte scripts of cur (first at f04 and fE, second at f08 and f11): next byte 0x7E holds, 0x7F wraps to 0, else advances. When the byte read (fC, then fF) differs from the previous one (fD, then f10), calls Model_rows_copy_with_delta(rec f88, 0x10000F, Math_pack_divmod_scaled(byte, 0x33, 0x37, 5)) (0x120011 for the second). */
void Stg_step_model_row_script_pair_rows_10_12_b(u8 *rec, void *cur) {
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
        Model_rows_copy_with_delta(obj->f88, 0x10000F, Math_pack_divmod_scaled((s8)cursor->first_value, 0x33, 0x37, 5));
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
        Model_rows_copy_with_delta(obj->f88, 0x120011, Math_pack_divmod_scaled((s8)cursor->second_value, 0x33, 0x37, 5));
    }
    cursor->second_previous = cursor->second_value;
}

extern u32 St17_text_pair_first_scripts_b[];

/* Restarts the first text script of the cursor record: index f4 and delay f5
 * to 0, script address f8 from St17_text_pair_first_scripts_b[script_index]. The second copy of St17_text_pair_select_first
 * (suffix rule), group 09's; only the script table differs. */
void St17_text_pair_select_first_b(u8 *cursor_bytes, s32 script_index) {
    StgTxtCur *cursor = (StgTxtCur *)cursor_bytes;

    cursor->first_index = 0;
    cursor->first_script = St17_text_pair_first_scripts_b[script_index];
    cursor->first_delay = 0;
}

extern u32 St17_text_pair_second_scripts_b[];

/* Restarts the second text script of the cursor record: index f6 and delay f7
 * to 0, script address fC from St17_text_pair_second_scripts_b[script_index]. The second copy of St17_text_pair_select_second
 * (suffix rule), group 09's; only the script table differs. */
void St17_text_pair_select_second_b(u8 *cursor_bytes, s32 script_index) {
    StgTxtCur *cursor = (StgTxtCur *)cursor_bytes;

    cursor->second_index = 0;
    cursor->second_script = St17_text_pair_second_scripts_b[script_index];
    cursor->second_delay = 0;
}

/* Step group 09's two timed text cursors. Decrement a pending delay,
 * hold at 0x7E or restart at 0x7F, then submit a glyph and its delay. */
void St17_group_09_step_text_cursors(u8 *obj_bytes, u8 *record_bytes) {
    StgTxtCur *cursor = (StgTxtCur *)record_bytes;

    /* The text pointer is re-read at every use (a local copy changes the register use and the load order). */
    if (cursor->first_delay == 0) {
        if (PS1_P(s8, cursor->first_script)[cursor->first_index] != 0x7E) {
            if (PS1_P(s8, cursor->first_script)[cursor->first_index] == 0x7F) {
                cursor->first_index = 0;
            }
            Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x10000F, Math_pack_divmod_scaled(PS1_P(s8, cursor->first_script)[cursor->first_index], 0x33, 0x37, 5));
            cursor->first_delay = PS1_P(s8, cursor->first_script)[cursor->first_index + 1];
            cursor->first_index = cursor->first_index + 2;
        }
    } else {
        cursor->first_delay = cursor->first_delay - 1;
    }
    if (cursor->second_delay == 0) {
        if (PS1_P(s8, cursor->second_script)[cursor->second_index] != 0x7E) {
            if (PS1_P(s8, cursor->second_script)[cursor->second_index] == 0x7F) {
                cursor->second_index = 0;
            }
            Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x120011, Math_pack_divmod_scaled(PS1_P(s8, cursor->second_script)[cursor->second_index], 0x33, 0x37, 5));
            cursor->second_delay = PS1_P(s8, cursor->second_script)[cursor->second_index + 1];
            cursor->second_index = cursor->second_index + 2;
        }
    } else {
        cursor->second_delay = cursor->second_delay - 1;
    }
}

void St17_group_09_step_text_cursors(u8 *obj_bytes, u8 *record_bytes);

/* Group 9 mode 3 saves the pose and starts clip 3 and both text cursors.
 * Changes the two strings at selected scene ticks before advancing the cursors. */
/* FAKEMATCH(D7, edited body): sc, the scene base, is formed before the switch and read after its calls (D7, refused 2026-11-02); the +0x15C word goes through STG_SET_SCALEZ_COLOUR (11-07), the scene word as SceneRec f10, t as the f4E0 area (no hand casts); functest st17_St17_group_09_step_timed_text */
void St17_group_09_step_timed_text(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *tab;
    SceneRec *scene; /* the scene base, formed before the switch's calls and read after them */
    s32 counter;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    tab = obj->f4E0;
    scene = (SceneRec *)D_800C4C48; /* the scene base is formed before the first switch in the original; reading it at the use site changes the code */
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, 0);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* the word store, then f15E on top: both stay for the match (a single final word changes code generation) */
        obj->f15E = 0x4210;
        obj->f78 = 0;
        obj->vel_x = 0;
        obj->vel_y = 0;
        obj->vel_z = 0;
        obj->f0C = 0;
        obj->f0D = 0;
        St17_text_pair_select_first_b(tab, 0);
        St17_text_pair_select_second_b(tab, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
        obj->f08 += 1;
        break;
    case 1:
    case 3:
        Actor_anim_tick_b(obj);
        break;
    case 2:
        break;
    }
    /* the gotos into the shared case bodies are kept for matching: the structured condition chain changes nine lines */
    counter = scene->record_frames;
    if (counter == 0xA) {
        goto set_first;
    }
    if (counter == 0x55) {
        St17_text_pair_select_second_b(tab, 0);
        goto set_second;
    }
    if (counter == 0x69) {
set_first:
        St17_text_pair_select_second_b(tab, 1);
    } else if (counter == 0x96) {
        St17_text_pair_select_second_b(tab, 0);
    } else if (counter == 0xA0 || counter == 0xAA) {
set_second:
        St17_text_pair_select_first_b(tab, 1);
    }
    St17_group_09_step_text_cursors((u8 *)obj, tab);
}

/* Saves the previous pose and starts clip 1 on entry.
 * Waits while mode 1 is active, then steps the model in mode 2. */
void St17_step_gated_clip_01_actor(ObjHdr *header) {
    ((StgMove *)header)->pos2 = ((StgMove *)header)->pos;
    ((StgMove *)header)->fix2 = ((StgMove *)header)->fix;
    ((StgMove *)header)->rot2 = ((StgMove *)header)->rot;
    switch (((StgRec *)header)->f08) {
    case 0:
        ((StgRec *)header)->f00 |= 2;
        Table_lookup_entry_stage((u8 *)header, 0);
        ((StgRec *)header)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)header, 0x200, 0);
        ((StgRec *)header)->f15E = 0x4210;
        ((StgRec *)header)->f78 = 0;
        ((StgRec *)header)->vel_x = 0;
        ((StgRec *)header)->vel_y = 0;
        ((StgRec *)header)->vel_z = 0;
        ((StgRec *)header)->f0C = 0;
        ((StgRec *)header)->f0D = 0;
        Actor_anim_select_yaw_pose((u8 *)header, 1, 0);
        ((StgRec *)header)->f08 += 1;
        break;
    case 1:
        break;
    case 2:
        Actor_anim_tick_b((StgRec *)header);
        break;
    }
}

/* Group 0A actor row 1 (St17_pool_40_kind_0A_handlers[1], after St17_step_gated_clip_01_actor): on the first frame sets f00 mask 0x02, scale
 * and colour 0x4210 and starts clip 0; afterwards ticks the clip (Actor_anim_tick_b). */
void St17_step_clip_00_actor(ObjHdr *hdr) {
    if (((StgRec *)hdr)->f08 == 0) {
        ((StgRec *)hdr)->f00 |= 0x2;
        Table_lookup_entry_stage((u8 *)hdr, NULL);
        ((StgRec *)hdr)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)hdr, 0x200, 0x4210);
        ((StgRec *)hdr)->f78 = 0;
        Actor_anim_select_yaw_pose((u8 *)hdr, 0, 0);
        ((StgRec *)hdr)->f08 += 1;
    } else {
        Actor_anim_tick_b((StgRec *)hdr);
    }
}

typedef void StgFnArgs(StgRec *, void *, void *);
extern u32 St17_scene_model_script_states[];
void Stg_step_model_row_script_pair_2A_40_a(StgRec *, void *);

/* Per-frame step of an st17 object (queued-object table entry), as the st0a and st1a ones with another table: saves pos, fix, rot and
 * fAC, calls the state handler St17_scene_model_script_states[f08] and Stg_step_model_row_script_pair_2A_40_a with the cursor at +0x4E0, then Actor_anim_select_yaw_pose (animation change, the
 * cursor's f02 as third argument) if fAC changed, else Actor_anim_tick_b. */
/* FAKEMATCH(D7): the f4E0 cursor is held across the handler call and Stg_step_model_row_script_pair_2A_40_a, which take it as void * / another type, so the 2+ typed calls rule does not cover it (D7, refused 2026-11-02 / 11-08) */
void Stg_step_scene_model_scripts_and_animation(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 new_anim; /* byte-wide as fAC and fAD are: a wider local changes one line of the compare (formlint) */
    StgTabRec *cursor;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->prev_anim_id = rec->anim_id;
    cursor = (StgTabRec *)rec->f4E0;
    PS1_FN(StgFnArgs, St17_scene_model_script_states[rec->f08])(rec, D_800C4C48, cursor);
    Stg_step_model_row_script_pair_2A_40_a(rec, cursor);
    new_anim = rec->anim_id;
    if (new_anim != rec->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)h, (s32)new_anim, (s32)cursor->f02);
    } else {
        Actor_anim_tick_b((StgRec *)h);
    }
}

void Stg_start_first_script_cursor_e(void *unused_owner, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_e(void *unused_owner, StgInitB *cursor, s32 script_index);

/* St17_scene_model_script_states[0], the init step before St17_step_multi_phase_scene_actor (step 1): marks the record live, looks its entry up (Table_lookup_entry_stage), sets scale and colour,
 * animation 9, clears the first two halfwords of the StgInit cursor record it is given and starts its two scripts
 * (Stg_start_first_script_cursor_e index 6, Stg_start_second_script_cursor_e index 9), then moves to step 1 (f08++, f09 = 0). */
void St17_init_multi_phase_scene_actor(StgRec *rec, void *unused, void *cursor_arg) {
    StgInit *cursor = cursor_arg;

    rec->f00 |= 0x2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is stored again next, as in the original */
    rec->f15E = 0x4210;
    rec->anim_id = 9;
    rec->f78 = 0;
    rec->prev_anim_id = 0xFF;
    cursor->frame = 0;
    cursor->anim_entry = 0;
    Stg_start_first_script_cursor_e(rec, cursor, 6);
    Stg_start_second_script_cursor_e(rec, cursor, 9);
    rec->f09 = 0;
    rec->f08 += 1;
}
