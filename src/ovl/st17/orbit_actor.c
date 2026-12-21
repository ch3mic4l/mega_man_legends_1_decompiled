#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgmove.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "nearobj.h"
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
void Stg_start_first_script_cursor_f(void *unused_0, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_f(void *unused_0, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_2A_40_b(u8 *, void *);
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
extern u8 D_800C4C48[];

/* Group 0xB mode 2 saves the transform and updates two byte-script cursors.
 * Scene phase and tick select scripts and clips before the animation update. */
/* FAKEMATCH(addr-across-call): the scene record's address is set before the switch and held across the calls to its f09 and f10 reads (refused 2026-11-09, st19 St19_step_actor_clip_07_script_cues) */
void St17_group_0B_step_scene_scripts(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgInit *t;
    SceneRec *scene;
    s32 a;
    s32 v;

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
        Stg_start_first_script_cursor_f(obj, t, 5);
        Stg_start_second_script_cursor_f(obj, t, 5);
        obj->f08 += 1;
        break;
    case 1:
        if (obj->fA4 == 0x1D) {
            Stg_start_first_script_cursor_f(obj, t, 6);
            obj->prev_anim_id = 0xFF;
            t->anim_entry = 0x1D;
            obj->f08 += 1;
        }
        break;
    case 2:
        obj->prev_anim_id = 0xFF;
        v = scene->record_frames;
        if (v == 0x32) {
            Stg_start_second_script_cursor_f(obj, t, 0xA);
        } else if (v == 0x5A) {
            Stg_start_first_script_cursor_f(obj, t, 0);
            Stg_start_second_script_cursor_f(obj, t, 6);
            obj->f08 += 1;
        } else if (v == 0xA0) {
            obj->f08 += 1;
        }
        break;
    case 3:
        switch (scene->second_selector) {
        case 1:
            break;
        case 2:
            if (scene->record_frames == 1) {
                obj->anim_id = 2;
                t->anim_entry = 0;
                Stg_start_second_script_cursor_f(obj, t, 0);
                obj->f08 += 1;
            }
            break;
        }
        break;
    case 4:
        switch (scene->record_frames) {
        case 0xA:
            Stg_start_first_script_cursor_f(obj, t, 7);
            Stg_start_second_script_cursor_f(obj, t, 7);
            break;
        case 0x3C:
            Stg_start_first_script_cursor_f(obj, t, 8);
            Stg_start_second_script_cursor_f(obj, t, 8);
            break;
        case 0x82:
            Stg_start_first_script_cursor_f(obj, t, 2);
            Stg_start_second_script_cursor_f(obj, t, 2);
            obj->anim_id = 3;
            t->anim_entry = 0;
            obj->f08 += 1;
            break;
        }
        break;
    case 5:
        if (scene->second_selector == 2) {
            v = scene->record_frames;
            if (v == 0x96) {
                Stg_start_first_script_cursor_f(obj, t, 8);
                Stg_start_second_script_cursor_f(obj, t, 8);
            } else if (v == 0xC8) {
                Stg_start_first_script_cursor_f(obj, t, 2);
                Stg_start_second_script_cursor_f(obj, t, 2);
            }
        } else if (scene->second_selector == 3) {
            if (scene->record_frames == 1) {
                obj->anim_id = 4;
                t->anim_entry = 0;
                obj->f08 += 1;
            }
        }
        break;
    case 6:
        v = scene->record_frames;
        if (v == 1) {
            Stg_start_first_script_cursor_f(obj, t, 9);
            Stg_start_second_script_cursor_f(obj, t, 9);
        } else if (v == 0x3C) {
            Stg_start_first_script_cursor_f(obj, t, 4);
            Stg_start_second_script_cursor_f(obj, t, 4);
        }
        break;
    }
    Stg_step_model_row_script_pair_2A_40_b((u8 *)obj, t);
    /* NEEDED (formlint plain variants): cast (u8) removed: 1 differing lines.
     */
    a = (u8)obj->anim_id;
    if (a != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, a, t->anim_entry);
        return;
    }
    Actor_anim_tick_b(obj);
}

extern u32 St17_first_script_cursor_scripts_f[];
/* Reset the first byte-script cursor and select its script from St17_first_script_cursor_scripts_f.
 * The owner argument is unused; the script contents are not identified. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_f(void *unused_0, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St17_first_script_cursor_scripts_f[script_index];
}

extern u32 St17_second_script_cursor_scripts_f[];
/* Reset the second byte-script cursor and select its script from St17_second_script_cursor_scripts_f.
 * The owner argument is unused; the script contents are not identified. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_f(void *unused_0, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St17_second_script_cursor_scripts_f[script_index];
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
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Model_rows_copy_with_delta(u32, u32, s32);
/* The same function as st17's Stg_step_model_row_script_pair_2A_40_a (identical asm: tools/families.py).
 * The same function as st0a's Stg_step_model_row_script_pair_2A_40 (identical asm: tools/families.py). */
void Stg_step_model_row_script_pair_2A_40_b(u8 *h, void *cur) {
    StgRec *obj = (StgRec *)h;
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

/* A two-line text cursor (PS1-layout): per line a byte index into the string at f08 / f0C, and a delay; 0x7E ends a line's text, 0x7F wraps it. */
typedef struct {
    u8 pad00[4];
    s8 first_index;     /* 0x04, index into the text at f08 */
    s8 first_delay;     /* 0x05, delay, counts down */
    s8 second_index;     /* 0x06, index into the text at f0C */
    s8 second_delay;     /* 0x07, delay */
    u32 first_script;    /* 0x08, address of the first text */
    u32 second_script;    /* 0x0C, address of the second text */
} St17TextCur;
PS1_LAYOUT(St17TextCur, 0x10);

extern s32 St17_text_pair_first_scripts_c[];

/* Reset the first text cursor and delay, and select its script from St17_text_pair_first_scripts_c: the third copy of
 * St17_text_pair_select_first (suffix rule), group 0B's; only the script table differs. The script
 * contents are not identified. */
void St17_text_pair_select_first_c(u8 *record_bytes, s32 script_index) {
    St17TextCur *cur = (St17TextCur *)record_bytes;

    cur->first_index = 0;
    cur->first_script = St17_text_pair_first_scripts_c[script_index];
    cur->first_delay = 0;
}

extern s32 St17_text_pair_second_scripts_c[];

/* Reset the second text cursor and delay, and select its script from St17_text_pair_second_scripts_c: the third copy of
 * St17_text_pair_select_second (suffix rule), group 0B's; only the script table differs. The script
 * contents are not identified. */
void St17_text_pair_select_second_c(u8 *record_bytes, s32 script_index) {
    St17TextCur *cur = (St17TextCur *)record_bytes;

    cur->second_index = 0;
    cur->second_script = St17_text_pair_second_scripts_c[script_index];
    cur->second_delay = 0;
}

/* Step group 0B's two timed text cursors. Decrement a pending delay,
 * hold at 0x7E or restart at 0x7F, then submit a glyph and its delay. */
void St17_group_0B_step_text_cursors(void *obj_bytes, void *cursor) {
    St17TextCur *text_cursor = (St17TextCur *)cursor;
    s32 command;

    if (text_cursor->first_delay == 0) {
        command = *(s8 *)(PS1_P(u8, text_cursor->first_script) + text_cursor->first_index);
        if (command != 0x7E) {
            if (command == 0x7F) {
                text_cursor->first_index = 0;
            }
            Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x110010, Math_pack_divmod_scaled(*(s8 *)(PS1_P(u8, text_cursor->first_script) + text_cursor->first_index), 0x2A, 0x40, 6));
            text_cursor->first_delay = PS1_P(u8, text_cursor->first_script)[text_cursor->first_index + 1];
            text_cursor->first_index = (u8) text_cursor->first_index + 2;
        }
    } else {
        text_cursor->first_delay = text_cursor->first_delay - 1;
    }
    if (text_cursor->second_delay == 0) {
        command = *(s8 *)(PS1_P(u8, text_cursor->second_script) + text_cursor->second_index);
        if (command != 0x7E) {
            if (command == 0x7F) {
                text_cursor->second_index = 0;
            }
            Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x130012, Math_pack_divmod_scaled(*(s8 *)(PS1_P(u8, text_cursor->second_script) + text_cursor->second_index), 0x2A, 0x40, 6));
            text_cursor->second_delay = PS1_P(u8, text_cursor->second_script)[text_cursor->second_index + 1];
            text_cursor->second_index = (u8) text_cursor->second_index + 2;
        }
    } else {
        text_cursor->second_delay = text_cursor->second_delay - 1;
    }
}

extern s32 D_800C4C58;
extern u8 D_800C4C51;

/* Group 0xB mode 3 starts clip 5 and two text cursors at phase 2 tick 1.
 * Later phase 2 cues replace one or both text strings and advance both cursors. */
/* FAKEMATCH(D7, addr-across-call): the raw +0x4E0 cursor is formed at entry and passed to calls after Table_lookup_entry_stage and Actor_anim_select_yaw_pose (D7, refused 2026-10-26 / 11-02), and the scene record's address is held across those calls to the word read at +0x10 (addr-across-call, refused 2026-11-02 / 11-03) */
void St17_group_0B_step_timed_text(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *cur = (u8 *)obj + 0x4E0; /* PS1-layout */
    u8 *scene; /* the scene record's address is loaded into a register before the tests, as in the original */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    scene = D_800C4C48;
    if (D_800C4C51 == 2) {
        if (D_800C4C58 == 1) {
            obj->f00 |= 2;
            Table_lookup_entry_stage((u8 *)obj, NULL);
            obj->scale_xy = 0x02000200;
            STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* then f15E again: the original stores the word, then the colour */
            obj->f15E = 0x4210;
            obj->f78 = 0;
            obj->vel_x = 0;
            obj->vel_y = 0;
            obj->vel_z = 0;
            obj->f0C = 0;
            obj->f0D = 0;
            St17_text_pair_select_first_c(cur, 0);
            St17_text_pair_select_second_c(cur, 0);
            Actor_anim_select_yaw_pose((u8 *)obj, 5, 0);
        } else if ((u32)(D_800C4C58 - 0x16) < 0x28 || D_800C4C58 >= 0x1AF) {
            Actor_anim_tick_b(obj);
        }
        switch (*(s32 *)(scene + 0x10)) { /* PS1-layout: the word at +0x10 of the scene record is D_800C4C58 */
        case 0x14:
        case 0x69:
        case 0xB4:
        case 0x12C:
        case 0x1AE:
            St17_text_pair_select_second_c(cur, 1);
            break;
        case 0x10E:
        case 0x4B:
        case 0x1F4:
            St17_text_pair_select_first_c(cur, 1);
            /* falls through */
        case 0xA5:
        case 0x17C:
            St17_text_pair_select_second_c(cur, 0);
            break;
        case 0x19A:
            St17_text_pair_select_first_c(cur, 1);
            break;
        }
        St17_group_0B_step_text_cursors(obj, cur);
    }
}

void Stg_step_model_row_halfword_script_pair_2A_40(void *obj_bytes, void *cursor);
extern u32 St17_group_0B_actor_handlers[];

/* Per-frame update of the group 0x0B cue actor (state table St17_group_0B_actor_handlers, entry 0 St17_group_0B_init_scene_variant_actor); St17_pool_40_kind_0B_handlers +0x10. */
/* Dispatch the object f09 handler, advance animation when f0D is zero,
 * then step the paired halfword scripts through Stg_step_model_row_halfword_script_pair_2A_40. The object kind is unknown. */
/* FAKEMATCH(D7): the +0x4E0 payload address is held across dispatch and optional animation for the tail call (refused 2026-10-26, reaffirmed by R2). */
void St17_group_0B_actor_update(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab = (StgTabRec *)((StgRec *)h)->f4E0; /* PS1-layout */
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn, St17_group_0B_actor_handlers[obj->f09])(obj);
    if (obj->f0D == 0) {
        Actor_anim_tick_b(obj);
    }
    Stg_step_model_row_halfword_script_pair_2A_40(obj, tab);
}

typedef struct {
    s16 first_value;
    s16 first_previous;
    s16 first_index;
    s16 second_value;
    s16 second_previous;
    s16 second_index;
    s32 first_script;
    s32 second_script;
} St19Ent;
PS1_LAYOUT(St19Ent, 0x14);
void Stg_select_halfword_script_pair(u8 *unused_0, St19Ent *cursor, s32 script_index);
extern u8 D_800C4C50;

/* Initialize the object and select animation and f09 from scene byte D_800C4C50.
 * Reset its paired script cursor through Stg_select_halfword_script_pair and advance f0D. The object kind is unknown. */
/* FAKEMATCH(D7): the +0x4E0 cursor view is formed at entry and passed once to Stg_select_halfword_script_pair after Table_lookup_entry_stage and Actor_anim_select_yaw_pose (D7, refused 2026-10-26 / 11-02; R2 covers one call of a real member's own type, not a view) */
void St17_group_0B_init_scene_variant_actor(StgRec *obj) {
    St19Ent *cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */

    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    switch (D_800C4C50) {
    case 2:
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->f09 = 1;
        break;
    case 4:
        obj->pos.z = 0xFA;
        Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
        obj->f09 = 3;
        break;
    case 8:
        obj->pos.z = 0xF0;
        Actor_anim_select_yaw_pose((u8 *)obj, 4, 0);
        obj->f09 = 4;
        break;
    case 11:
        Actor_anim_select_yaw_pose((u8 *)obj, 7, 0);
        obj->f09 = 5;
        obj->f0D = (u8) obj->f0D + 1;
        break;
    }
    Stg_select_halfword_script_pair((u8 *)obj, cursor, 0);
    obj->state = 0;
    obj->f0D = (u8) obj->f0D + 1;
}


/* Group 0x0B starts script pair 0 on entry, then cues pairs 1 and 2
 * on ticks 0x23 and 0x122. Tick 0x14 advances the actor's cue byte. */
void St17_group_0B_cue_script_pairs_00_to_02(StgRec *actor) {
    St19Ent *cursor;

    cursor = (St19Ent *)actor->f4E0;

    if (actor->state == 0) {
        actor->f0D = 0;
        actor->state += 1;
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0);
    }
    switch (D_800C4C58) {
    case 0x14:
        actor->f0D = actor->f0D + 1;
        return;
    case 0x23:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 1);
        return;
    case 0x122:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 2);
        return;
    }
}


/* On entry select animation 2 and paired script 3, then select scripts 4 and 5
 * at the specified scene-word values. The object and scripts are not identified. */
void St17_group_0B_cue_script_pairs_03_to_05(StgRec *obj) {
    St19Ent *cursor;

    cursor = (St19Ent *)obj->f4E0;

    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
        Stg_select_halfword_script_pair((u8 *)obj, cursor, 3);
        obj->f0D = 0;
        obj->state += 1;
    }
    switch (D_800C4C58) {
    case 0x19:
        Stg_select_halfword_script_pair((u8 *)obj, cursor, 4);
        return;
    case 0x55:
        Stg_select_halfword_script_pair((u8 *)obj, cursor, 5);
        return;
    }
}

/* On entry reset f0D and select paired script 6; select script 7 when
 * D_800C4C58 reaches 0x37. The object and scripts are not identified. */
void St17_group_0B_cue_script_pairs_06_and_07(StgRec *obj) {
    St19Ent *cursor = (St19Ent *)obj->f4E0;

    if (obj->state == 0) {
        Stg_select_halfword_script_pair((u8 *)obj, cursor, 6);
        obj->f0D = 0;
        obj->state += 1;
    }
    if (D_800C4C58 == 0x37) {
        Stg_select_halfword_script_pair((u8 *)obj, cursor, 7);
    }
}

/* Group 0x0B uses scene ticks to cue script pairs 8 and 9 and clips
 * 5 and 6. The last pair-9 cue advances the actor's cue byte. */
void St17_group_0B_cue_script_pairs_08_and_09(StgRec *actor) {
    St19Ent *cursor = (St19Ent *)actor->f4E0;

    switch (D_800C4C58) {
    case 0x2D:
    case 0x1:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 8);
        return;
    case 0x5:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 9);
        actor->f0D = 0;
        return;
    case 0x50:
        Actor_anim_select_yaw_pose((u8 *)actor, 5, 0);
        actor->f0D = 0;
        return;
    case 0x78:
        Actor_anim_select_yaw_pose((u8 *)actor, 6, 0);
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 8);
        actor->f0D = 0;
        return;
    case 0xB4:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 9);
        actor->f0D = actor->f0D + 1;
        return;
    }
}

/* Group 0x0B phase 5, reached through St17_group_0B_actor_handlers. On entry, bind both cursors to
 * script 0x0A and advance the entry state so later ticks leave the cursors alone. */
void St17_group_0B_cue_script_pair_0A(StgRec *actor) {
    if (actor->state == 0) {
        Stg_select_halfword_script_pair((u8 *)actor, (St19Ent *)actor->f4E0, 0xA); /* PS1-layout: f4E0 as St19Ent */
        actor->state = actor->state + 1;
    }
}

/* Scene ticks select script pairs 0xA through 0xF and start clips 7 and 8. Starting either clip clears f0D. */
void St17_cue_timed_script_pairs_and_clips(StgRec *actor) {
    St19Ent *cursor = (St19Ent *)actor->f4E0;

    switch (D_800C4C58) {
    case 0x1E0:
    case 0xA5:
    case 0x32:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xC);
        break;
    case 0x5A:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xD);
        break;
    case 0xB9:
        Actor_anim_select_yaw_pose((u8 *)actor, 7, 0);
        actor->f0D = 0;
        break;
    /* 0xC8 and 0x104 (and 0x5A and 0x168 below) keep separate, identical bodies: grouping either pair as one case changes 20 listing lines (22 for the other) and the size. */
    case 0xC8:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xE);
        break;
    case 0x104:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xE);
        break;
    case 0xEB:
    case 0x136:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xF);
        break;
    case 0x140:
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xA);
        actor->f0D = 0;
        break;
    case 0x168:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xD);
        break;
    case 0x1AE:
    case 0x1:
        Stg_select_halfword_script_pair((u8 *)actor, cursor, 0xB);
        break;
    }
}

extern s32 St17_halfword_script_pair_scripts[];
/* Restarts both halfword-script cursors on script pair script_index: f08 = f02 = -1, f04, f00, f0A, f06 = 0, and both scripts
 * f0C and f10 = St17_halfword_script_pair_scripts[script_index]; the owner argument is unused and the script contents are not identified. Called by the
 * group 0x0B cue steps; st19's copy is the same function (relocation-masked match). */
void Stg_select_halfword_script_pair(u8 *unused_0, St19Ent *cursor, s32 script_index) {
    cursor->second_previous = -1;
    cursor->first_previous = -1;
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->first_script = St17_halfword_script_pair_scripts[script_index];
    cursor->second_script = St17_halfword_script_pair_scripts[script_index];
}

/* Advance two halfword-script cursors, using 0x3FFF to stop and 0x7FFF to wrap.
 * Send changed values through Math_pack_divmod_scaled and Model_rows_copy_with_delta with owner f88.
 * The script contents are not identified. */
void Stg_step_model_row_halfword_script_pair_2A_40(void *obj_bytes, void *cursor) {
    StgTabRec *t = (StgTabRec *)cursor;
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
        Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x110010, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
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
        Model_rows_copy_with_delta(((StgRec *)obj_bytes)->f88, 0x130012, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = t->f06;
}

extern u32 St17_group_orbit_actor_states[];

/* Runs the state handler of a stage record: calls the function that the table St17_group_orbit_actor_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St17_dispatch_group_orbit_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_group_orbit_actor_states[obj->f08])(obj);
}

void Hud_life_gauge_blink_hold(void);
extern u32 Stage_class_40_kind_table;
/* A table of eight 8-byte entries at 0x80122AC8 (64 bytes) whose two words the data split cuts into St17_orbit_near_hit_entries and St17_orbit_near_state_entries (the original clears both
 * words of each entry through its own symbol): the loop below stays inside the 64 bytes. */
extern u8 St17_orbit_near_hit_entries[0x40];
extern u8 St17_orbit_near_state_entries[0x3C];

typedef struct {
    u32 hit;
    u32 near_state;
} St17OrbitHit;
PS1_LAYOUT(St17OrbitHit, 8);

/* The split label for the second word of each hit entry. */
typedef struct {
    u32 near_state;
} St17OrbitNearState;
PS1_LAYOUT(St17OrbitNearState, 4);


/* The sub-record at 0x4E0 as St17_init_group_orbit_actor fills it (PS1-layout: offsets in the comments): three halfwords, then a position pair and its copy. */
typedef struct {
    s16 orbit_angle;        /* 0x00 */
    s16 move_delay;        /* 0x02 */
    s16 shot_delay;        /* 0x04 */
    s16 burst_index;        /* 0x06 */
    StgPos pos;     /* 0x08 */
    StgPos pos2;    /* 0x10 */
} StgSpawnCur;
PS1_LAYOUT(StgSpawnCur, 0x18);

/* Initialize the kind 0x0F orbit actor's transform, life and movement cursor.
 * Clear the eight paired hit and status words before entering phase 1. */
void St17_init_group_orbit_actor(StgRec *obj) {
    StgSpawnCur *c;
    u32 i;
    s32 h;

    ((StgScale *)((u8 *)obj + STG_OFF(StgRec, scale_xy)))->x = 0x200;
    ((StgScale *)((u8 *)obj + STG_OFF(StgRec, scale_xy)))->y = 0x200;
    ((StgScale *)((u8 *)obj + STG_OFF(StgRec, scale_xy)))->z = 0x200;
    ((StgScale *)((u8 *)obj + STG_OFF(StgRec, scale_xy)))->colour = 0x4210;
    obj->rot_x = 0;
    obj->f56 = 0x400;
    obj->rot_z = 0;
    obj->vel_z = 0;
    obj->vel_y = 0;
    obj->vel_x = 0;
    obj->f50 = 0;
    obj->accel_y = 0;
    obj->accel_x = 0;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    c = (StgSpawnCur *)((u8 *)obj + 0x4E0); /* PS1-layout */
    Hud_life_gauge_blink_hold();
    obj->f0C = 0;
    obj->f78 = 0;
    h = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * 4))[8] << 4; /* PS1-layout: entry of the table, byte +8 */
    obj->fB2 = 0;
    obj->f74 = 1;
    c->pos.x = 0;
    c->pos.y = 0;
    c->pos.z = 0;
    obj->fB0 = h;
    obj->f6E = h;
    c->pos2 = c->pos;
    c->orbit_angle = (u16)obj->f56 + 0x400;
    obj->pos.x = c->pos.x;
    obj->pos.z = (u16)c->pos.z - 0xE00;
    obj->pos.y = (u16)c->pos.y - 0x800;
    obj->f1C = (u32)(s32)obj->pos.x << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    for (i = 0; i < 0x40; i += 8) {
        ((St17OrbitHit *)(&PS1_RAM_REF(u8, St17_orbit_near_hit_entries[0]) + i))->hit = 0;
        ((St17OrbitNearState *)(St17_orbit_near_state_entries + i))->near_state = 0;
    }
    c->move_delay = 0x80;
    c->shot_delay = 0x3C;
    c->burst_index = 0;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
}

void St17_apply_first_hit(StgRec *);
void St17_orbit_actor_append_near_points(StgRec *);
extern u32 St17_orbit_actor_modes[];

/* Saves the previous pose, applies pending damage and runs the active
 * orbit mode. Updates the animation and refreshes the actor’s near-object points. */
void St17_step_orbit_actor(StgRec *actor) {
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f15E = 0x4210;
    actor->prev_anim_id = actor->anim_id;
    St17_apply_first_hit(actor);
    PS1_FN(StgFn, St17_orbit_actor_modes[actor->f09])(actor);
    /* NEEDED: no first cast: 14 lines, 284 vs 276 B; no call-argument cast:
     * 5 lines, 284 vs 276 B (the fAC view is signed, the asm reads it with lbu). */
    if ((u8)actor->anim_id != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
    } else {
        Actor_anim_tick_b(actor);
    }
    if ((actor->f08 != 2) && (actor->f09 != 3)) {
        St17_orbit_actor_append_near_points(actor);
    }
}
void St17_cursor_effect_start(StgRec *);

void Sound_queue_command(u16 id, s32 word_a, s32 word_b);

/* Outside state 3, applies the first nonzero low-24-bit hit from the eight
 * near-object entries to the actor's life, plays hit sound 0xA0 and sets
 * f15E to 0x7FFF. Exhausted life starts the cursor effect group.
 * Called by St17_step_orbit_actor. */
void St17_apply_first_hit(StgRec *actor) {
    s32 entry_offset;
    u32 hit;

    if (actor->f09 != 3) {
        /* Original a0 holds this mask before the loop. const keeps 2 differing
         * lines (160 B); this named, set-once non-const mask MATCHES (160 B). */
        u32 hit_mask = 0x00FFFFFF;
        entry_offset = 0;
        do {
            hit = *(u32 *)(St17_orbit_near_hit_entries + entry_offset) & hit_mask; /* PS1-layout: the entry's word, 8-byte stride */
            if (hit != 0) {
                goto found;
            }
            entry_offset += 8;
        } while (entry_offset < 0x40);
        return;
    found:
        actor->f6E -= hit;
        Sound_queue_command(0xA0, 0, 0);
        actor->f15E = 0x7FFF;
        if (actor->f6E <= 0) {
            St17_cursor_effect_start(actor);
        }
    }
}

extern u8 St17_orbit_near_point_slots[0x40];
extern s8 St17_orbit_near_joint_indices[];
extern s16 St17_orbit_near_point_radii[];

/* Refreshes the orbit actor's eight near-object points (St17_step_orbit_actor, outside f08 2 and f09 3): for each it clears
 * its St17_orbit_near_hit_entries hit entry, copies the joint position St17_orbit_near_joint_indices selects (+0x180) to St17_orbit_near_point_slots and appends it with
 * Nearobj_append_single (the St17_orbit_near_point_radii value, the actor's byte 1, that hit entry). Only the first point passes 0 as the last argument. */
void St17_orbit_actor_append_near_points(StgRec *actor) {
    u32 point;

    for (point = 0; point < 8; point++) {
        *(u32 *)(St17_orbit_near_hit_entries + (point << 3)) = 0; /* PS1-layout */
        *(SVECTOR *)&St17_orbit_near_point_slots[point * 8] = *(SVECTOR *)((u8 *)actor + 0x180 + St17_orbit_near_joint_indices[point] * 8); /* PS1-layout */
        if (point == 0) {
            Nearobj_append_single(St17_orbit_near_point_slots, St17_orbit_near_point_radii[point], 0, 0x8000, ((u8 *)actor)[1], St17_orbit_near_hit_entries, 0x04080000, 0, 0); /* PS1-layout */
        } else {
            Nearobj_append_single(&St17_orbit_near_point_slots[point * 8], St17_orbit_near_point_radii[point], 0, 0x8000, ((u8 *)actor)[1], &St17_orbit_near_hit_entries[point * 8], 0x04080000, 0, 0x80); /* PS1-layout */
        }
    }
}
void St17_begin_orbit_approach(StgRec *actor);
void St17_begin_orbit_opposite_path(StgRec *actor);
void St17_spawn_orbit_homing_shot(StgRec *actor);

/* Updates the actor’s orbit angle and position. Uses two timers to
 * schedule an effect cue and occasional transitions out of the orbit. */
void St17_step_actor_orbit_with_effects(StgRec *actor) {
    StgSpawnCur *cursor = (StgSpawnCur *)((u8 *)actor + 0x4E0); /* PS1-layout */
    s32 orbit_angle;
    /* NEEDED (formlint plain variants): local heading: u16 -> u32: 1 differing lines. local
     * heading: u16 -> s32: 1 differing lines.
     */
    u16 heading;

    heading = (actor->f56 - 0xC) & 0xFFF;
    orbit_angle = (heading - 0x400) & 0xFFF;
    actor->f56 = heading;
    cursor->orbit_angle = orbit_angle;
    actor->pos.x = ((u32) (rsin((s32) orbit_angle) * 7) >> 3);
    actor->pos.y = cursor->pos.y - 0x800;
    actor->pos.z = ((u32) (rcos((s32) cursor->orbit_angle) * 7) >> 3);
    actor->f1C = (u32)(s32)actor->pos.x << 0x10;
    actor->f20 = (u32)(s32)actor->pos.y << 0x10;
    actor->f24 = (u32)(s32)actor->pos.z << 0x10;
    if (cursor->shot_delay == 0) {
        if (cursor->burst_index == 2) {
            cursor->shot_delay = 0xC8;
            cursor->burst_index = 0;
        } else {
            cursor->shot_delay = 0xF;
            cursor->burst_index = (u16) cursor->burst_index + 1;
        }
        St17_spawn_orbit_homing_shot(actor);
        Sound_queue_command(0x1A3, 0, 0);
    } else {
        cursor->shot_delay = cursor->shot_delay - 1;
    }
    if (cursor->move_delay == 0) {
        if (!(rand() & 0x3F)) {
            if (rand() & 1) {
                St17_begin_orbit_opposite_path(actor);
                return;
            }
            St17_begin_orbit_approach(actor);
        }
    } else {
        cursor->move_delay = cursor->move_delay - 1;
    }
}

extern u32 St17_orbit_approach_states[];

/* Runs the state handler of a stage record: calls the function that the table St17_orbit_approach_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St17_orbit_approach_states[obj->state])(obj);
}

/* The sub-record at 0x4E0 as St17_step_orbit_approach_and_set_center walks it (PS1-layout: offsets in the comments): a countdown at 0x02, a word-sized field at 0x04, a position pair at 0x1A and the yaw at 0x22. */
typedef struct {
    u8 pad0[0x2];
    s16 phase_timer;        /* 0x02 */
    s16 spawn_delay;        /* 0x04 */
    u8 pad6[0x14];
    StgPos pos;     /* 0x1A */
    s16 orbit_angle;        /* 0x22 */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x24);

/* Cursor work at 0x4E0, shared by the orbit and cursor effect handlers. */
typedef struct {
    s16 angle;
    s16 phase_timer;
    s16 spawn_delay;
    u16 f06;
    u8 pad8[2];
    s16 center_y;
    u8 padC[4];
    StgPos home;
    s16 home_heading;
    StgPosArr pos;
    s16 orbit_angle;
    u32 fx[4];
} StgCursorFx;
PS1_LAYOUT(StgCursorFx, 0x34);

/* The cursor effect group's record kind: fifteen effect points at 0x180 (StgRec's generic layout has eleven SVECTORs there) and the
 * cursor block at 0x4E0. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F */
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    StgPos points[15]; /* 0x180 */
    u8 pad1F8[0xD0];
    STG_REC_2C8
    STG_REC_308
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    StgCursorFx cursor; /* 0x4E0 */
} St17CursorRec;
PS1_LAYOUT(St17CursorRec, 0x514);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St17CursorRec, points) == 0x180, st17_cursor_off_points);
STATIC_ASSERT(STG_OFF(St17CursorRec, pad1F8) == 0x1F8, st17_cursor_off_pad1f8);
STATIC_ASSERT(STG_OFF(St17CursorRec, cursor) == 0x4E0, st17_cursor_off_cursor);
#endif

void Actor_move_by_heading(u8 *, s32, s32, s32);

/* Moves the actor during the approach countdown. At expiry, saves
 * the orbit center and heading and starts the first 0x40-tick orbit. */
void St17_step_orbit_approach_and_set_center(StgRec *actor) {
    StgCursor *cursor = (StgCursor *)((u8 *)actor + 0x4E0); /* PS1-layout */
    StgPos32 fixed_pos;

    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    if (cursor->phase_timer == 0) {
        actor->anim_id = 1;
        cursor->pos = actor->pos;
        cursor->orbit_angle = (actor->f56 - 0x400) & 0xFFF;
        fixed_pos.x = (u32)(s32)cursor->pos.x << 0x10;
        fixed_pos.y = (u32)(s32)cursor->pos.y << 0x10;
        fixed_pos.z = (u32)(s32)cursor->pos.z << 0x10;
        PS1_RESIDUE(fixed_pos.w);
        Position_add_rotated_offset((s16 *)&cursor->pos, (s32 *)&fixed_pos, cursor->orbit_angle, 0x7000, 0, 0);
        cursor->phase_timer = 0x40;
        cursor->spawn_delay = 0;
        cursor->orbit_angle = (cursor->orbit_angle + 0x800) & 0xFFF;
        actor->state++; /* state = state + 1 loads the byte after the halfword and differs by 8 lines */
        return;
    }
    cursor->phase_timer = cursor->phase_timer - 1;
}

/* Steps the orbit and changes animation while the timer runs. At zero, plays sound 0x1A4 and advances state. */
void St17_step_orbit_to_sound_cue(StgRec *obj) {
    StgCursorFx *c = &((St17CursorRec *)obj)->cursor;
    StgPos record;
    StgPos32 fixed_pos;

    /* NEEDED (formlint plain variants): reread obj->fA7 x2 cached in a new local of the field's own
     * type: 11 differing lines, size 416 -> 404 B.
     */
    if ((u8)obj->anim_id == 1 && obj->fA7 != 0) {
        obj->anim_id = 3;
    }
    if (c->phase_timer == 0x14) {
        obj->anim_id = 2;
    }
    if ((u8)obj->anim_id == 2 && obj->fA7 != 0) {
        obj->anim_id = 0;
    }
    if (c->phase_timer == 0) {
        obj->anim_id = 0;
        Sound_queue_command(0x1A4, 0, 0);
        c->phase_timer = 0x58;
        c->spawn_delay = 0;
        obj->state = obj->state + 1;
        return;
    }
    record = c->pos.point;
    fixed_pos.x = (u32)(s32)record.x << 0x10;
    fixed_pos.y = (u32)(s32)record.y << 0x10;
    fixed_pos.z = (u32)(s32)record.z << 0x10;
    PS1_RESIDUE(fixed_pos.w);
    Position_add_rotated_offset((s16 *)&record, (s32 *)&fixed_pos, c->orbit_angle, 0x7000, 0, 0);
    c->orbit_angle = (c->orbit_angle - 0x20) & 0xFFF;
    ((StgMove *)obj)->pos = record;
    ((StgMove *)obj)->fix = fixed_pos;
    obj->f56 = (obj->f56 - 0x20) & 0xFFF;
    c->phase_timer = c->phase_timer - 1;
}

void St17_step_kind_01_spread_spawns(StgRec *actor);

/* Moves the kind-0x0F orbit actor and steps the spread spawns until the timer expires.
 * On expiry, sets the next orbit center ahead of the actor, reverses heading
 * and starts the 0x40-tick arc. */
void St17_step_orbit_spread_and_set_center(StgRec *actor) {
    StgCursorFx *cursor = &((St17CursorRec *)actor)->cursor;
    s32 fixed_pos[3];

    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    if (cursor->phase_timer == 0) {
        actor->anim_id = 1;
        cursor->pos.point = actor->pos;
        cursor->orbit_angle = (actor->f56 - 0x400) & 0xFFF;
        fixed_pos[0] = (u32)(s32)cursor->pos.point.x << 0x10;
        fixed_pos[1] = (u32)(s32)cursor->pos.point.y << 0x10;
        fixed_pos[2] = (u32)(s32)cursor->pos.point.z << 0x10;
        Position_add_rotated_offset(cursor->pos.values, fixed_pos, cursor->orbit_angle, 0x7000, 0, 0);
        cursor->phase_timer = 0x40;
        cursor->orbit_angle = (cursor->orbit_angle + 0x800) & 0xFFF;
        actor->state++; /* NEEDED: state = state + 1 changes 8 lines (252 B). */
        return;
    }
    St17_step_kind_01_spread_spawns(actor);
    cursor->phase_timer = cursor->phase_timer - 1;
}

/* Moves and changes animation on the last orbit arc. The countdown
 * expiry resets animation, starts a 0x18-tick pause and advances the state. */
void St17_step_orbit_to_exit_pause(StgRec *actor) {
    StgCursorFx *cursor = &((St17CursorRec *)actor)->cursor;
    StgPos position;
    StgPos32 fixed_pos;

    /* NEEDED (formlint plain variants): reread actor->fA7 x2 cached in a new local of the field's own
     * type: 11 differing lines, size 396 -> 384 B.
     */
    if ((u8)actor->anim_id == 1 && actor->fA7 != 0) {
        actor->anim_id = 3;
    }
    if (cursor->phase_timer == 0x14) {
        actor->anim_id = 2;
    }
    if ((u8)actor->anim_id == 2 && actor->fA7 != 0) {
        actor->anim_id = 0;
    }
    if (cursor->phase_timer == 0) {
        actor->anim_id = 0;
        cursor->phase_timer = 0x18;
        actor->state = actor->state + 1;
        return;
    }
    position = cursor->pos.point;
    fixed_pos.x = (u32)(s32)position.x << 0x10;
    fixed_pos.y = (u32)(s32)position.y << 0x10;
    fixed_pos.z = (u32)(s32)position.z << 0x10;
    PS1_RESIDUE(fixed_pos.w);
    Position_add_rotated_offset((s16 *)&position, (s32 *)&fixed_pos, cursor->orbit_angle, 0x7000, 0, 0);
    cursor->orbit_angle = (cursor->orbit_angle - 0x20) & 0xFFF;
    ((StgMove *)actor)->pos = position;
    ((StgMove *)actor)->fix = fixed_pos;
    actor->f56 = (actor->f56 - 0x20) & 0xFFF;
    cursor->phase_timer = cursor->phase_timer - 1;
}

void St17_restore_orbit_start_pose(StgRec *actor);

/* Moves the actor during the exit countdown. At expiry, calls
 * the orbit exit handler in the same tick. */
void St17_step_orbit_exit_pause(StgRec *actor) {
    /* NEEDED: widening timer to s32 changes 11 lines and shrinks 96 -> 92 B. */
    s16 timer;

    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    timer = ((StgCursor *)((u8 *)actor + 0x4E0))->phase_timer; /* PS1-layout */
    if (timer == 0) {
        St17_restore_orbit_start_pose(actor);
        return;
    }
    ((StgCursor *)((u8 *)actor + 0x4E0))->phase_timer = timer - 1; /* PS1-layout */
}

extern u32 St17_orbit_vertical_states[];

/* Runs the state handler of a stage record: calls the function that the table St17_orbit_vertical_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, St17_orbit_vertical_states[obj->state])(obj);
}

/* Rise until fA7 signals a cue.
 * Select animation 4 and start a 0x22-tick turning countdown. */
void St17_step_orbit_rise_until_cue(StgRec *actor) {
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    if (actor->fA7 != 0) {
        actor->anim_id = 4;
        ((St17CursorRec *)actor)->cursor.phase_timer = 0x22;
        actor->state += 1;
    }
}

/* Move and count down, turning while at least three ticks remain.
 * At expiry, select animation 7 and advance the alternate path. */
void St17_step_orbit_turn_countdown(StgRec *actor) {
    if (((St17CursorRec *)actor)->cursor.phase_timer == 0) {
        actor->anim_id = 7;
        actor->state = actor->state + 1;
        return;
    }
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    if (((St17CursorRec *)actor)->cursor.phase_timer >= 3) {
        actor->f56 = (actor->f56 - 0x20) & 0xFFF;
    }
    ((St17CursorRec *)actor)->cursor.phase_timer--;
}

/* When fA7 signals a cue, set forward and downward velocity, play sound 0x1A7
 * and advance to the 0x20-tick descent. */
void St17_start_orbit_descent_on_cue(StgRec *actor) {
    if (actor->fA7 != 0) {
        actor->vel_x = 0x400;
        actor->vel_y = 0x900;
        actor->vel_z = 0;
        ((St17CursorRec *)actor)->cursor.phase_timer = 0x20;
        Sound_queue_command(0x1A7, 0, 0);
        actor->state += 1;
    }
}

/* Descend until the timer expires. Set a 0x5A-tick timer
 * and reset the spawn-pair counter for the next state. */
void St17_step_orbit_descent_countdown(StgRec *actor) {
    if (((St17CursorRec *)actor)->cursor.phase_timer == 0) {
        ((St17CursorRec *)actor)->cursor.phase_timer = 0x5A;
        ((St17CursorRec *)actor)->cursor.spawn_delay = 0;
        actor->state += 1;
        return;
    }
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    ((St17CursorRec *)actor)->cursor.phase_timer -= 1;
}

extern s8 St17_orbit_height_offsets[];
void St17_step_point_5_spawn_pair(StgRec *actor);

/* Steps the alternate orbit path's height offset and the point-5 spawn pair.
 * When the timer expires, plays sound 0x1A8 and advances to the next movement state. */
void St17_step_orbit_height_and_spawn_pair(StgRec *actor) {
    StgCursorFx *cursor = &((St17CursorRec *)actor)->cursor;
    /* NEEDED: widening timer to s32 changes 13 lines and shrinks 180 -> 176 B. */
    s16 timer;
    /* NEEDED (formlint plain variants): local height: u16 -> u32: 9 differing lines, size 180 ->
     * 172 B. local height: u16 -> s32: 9 differing lines, size 180 -> 172 B.
     */
    u16 height;

    timer = cursor->phase_timer;
    if (timer == 0) {
        actor->vel_x = 0x500;
        actor->vel_y = 0x180;
        cursor->phase_timer = 0x40;
        Sound_queue_command(0x1A8, 0, 0);
        actor->state += 1;
        return;
    }
    height = actor->pos.y + St17_orbit_height_offsets[timer & 0xF];
    actor->pos.y = height;
    actor->f20 = (u32) height << 0x10;
    St17_step_point_5_spawn_pair(actor);
    cursor->phase_timer -= 1;
}

/* Move and count down after the height and spawn-pair step.
 * At expiry, select animation 8 and advance to the final turn. */
void St17_step_orbit_return_move_countdown(StgRec *actor) {
    if (((St17CursorRec *)actor)->cursor.phase_timer == 0) {
        actor->anim_id = 8;
        actor->state += 1;
        return;
    }
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    ((St17CursorRec *)actor)->cursor.phase_timer -= 1;
}

/* Turn the actor and restore its saved start pose when fA7 signals a cue. */
void St17_step_orbit_turn_to_pose_restore(StgRec *actor) {
    actor->f56 = (actor->f56 - 0x20) & 0xFFF;
    if (actor->fA7 != 0) {
        St17_restore_orbit_start_pose(actor);
    }
}

void Sound_request_mix_fade(u8 directions);
void Hud_life_gauge_blink_clear(void);
extern u8 D_80098788;

/* Mode 3 of the orbit actor (St17_orbit_actor_modes[3]; St17_cursor_effect_start enters it when its life runs out): runs
 * St17_step_cursor_effect_group and counts down the +0x4E0 timer. Gated on D_80098788 == 0, state 0 calls Sound_request_mix_fade(0x10)
 * and Hud_life_gauge_blink_clear once, and at timer 0 it sets f0C = 1, f08 = 2 and returns f09 and state to 0. */
/* FAKEMATCH(D7): the f4E0 sub-record view is taken before Sound_request_mix_fade and Hud_life_gauge_blink_clear and its one field f02 read and written after them (D7, refused 2026-10-26 / 11-02; R2 covers exactly one call) */
void St17_step_orbit_actor_defeated(StgRec *obj) {
    s16 timer;
    StgTabRec *sub;

    St17_step_cursor_effect_group((u8 *)obj);
    sub = (StgTabRec *)obj->f4E0; /* PS1-layout */
    if ((obj->state == 0) && (D_80098788 == 0)) {
        Sound_request_mix_fade(0x10);
        Hud_life_gauge_blink_clear();
        obj->state = obj->state + 1;
    }
    timer = sub->f02;
    if (timer == 0) {
        if ((obj->state != 0) && (D_80098788 == 0)) {
            obj->f0C = 1;
            obj->f08 = 2;
            obj->f09 = 0;
            obj->state = 0;
        }
    } else {
        sub->f02 = timer - 1;
    }
}

/* Restores the saved position and heading, synchronizes the fixed-point position
 * and resets the orbit counters before returning the actor to mode zero. */
void St17_restore_orbit_start_pose(StgRec *actor) {
    StgCursorFx *cursor = &((St17CursorRec *)actor)->cursor;
    actor->pos = cursor->home;
    cursor->phase_timer = 0x80;
    cursor->spawn_delay = 0x1E;
    cursor->f06 = 0;
    actor->f09 = 0;
    actor->state = 0;
    /* the heading copy is written before the fixed-point positions: placed after them, its load is scheduled later and 4 lines differ */
    actor->f56 = cursor->home_heading;
    actor->f1C = (u32)(s32)actor->pos.x << 0x10;
    actor->f20 = (u32)(s32)actor->pos.y << 0x10;
    actor->f24 = (u32)(s32)actor->pos.z << 0x10;
}

/* Saves the orbit actor's position and heading and starts the timed forward approach. */
void St17_begin_orbit_approach(StgRec *actor) {
    StgCursorFx *cursor = &((St17CursorRec *)actor)->cursor;
    cursor->home = actor->pos;
    cursor->phase_timer = 0x40;
    actor->vel_x = 0x600;
    actor->vel_y = 0;
    actor->vel_z = 0;
    actor->f09 = 1;
    actor->state = 0;
    cursor->home_heading = actor->f56;
}

/* Sets the return pose on the opposite side of the orbit, selects animation 5
 * and plays sound 0x1A6 before rising into the alternate path. */
void St17_begin_orbit_opposite_path(StgRec *actor) {
    StgCursorFx *cursor = &((St17CursorRec *)actor)->cursor;
    s32 orbit_angle;
    /* NEEDED (formlint plain variants): local heading: s16 -> s32: 1 differing lines.
     */
    s16 heading;

    heading = (actor->f56 + 0x800) & 0xFFF;
    orbit_angle = (heading - 0x400) & 0xFFF;
    cursor->home_heading = heading;
    cursor->angle = orbit_angle;
    cursor->home.x = (u32) (rsin(orbit_angle) * 7) >> 3;
    cursor->home.y = cursor->center_y - 0x800;
    cursor->home.z = (u32) (rcos((s32) cursor->angle) * 7) >> 3;
    actor->anim_id = 5;
    Sound_queue_command(0x1A6, 0, 0);
    actor->vel_y = -0x600;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f09 = 2;
    actor->state = 0;
}
void Sound_key_off_voice(s16 voice);
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

/* One pick of the cursor effect group: an effect point and how far its y is lowered (the asm's D_8011BCC9 is .drop of entry 0). */
typedef struct {
    u8 point;       /* index into St17CursorRec.points */
    u8 drop;        /* subtracted from the point's y */
} St17PointPick;
PS1_LAYOUT(St17PointPick, 2);
extern St17PointPick St17_cursor_effect_picks[4];

/* PS1-layout: the position-index tables select vectors through index 14. */
typedef struct {
    u8 pad0[0x180];
    SVECTOR points[15];
} StgEffectPoints;
PS1_LAYOUT(StgEffectPoints, 0x1F8);

/* Start of the cursor effect group (called by St17_apply_first_hit when the life runs out): resets the cursor block at +0x4E0, silences voices
 * 0x11 and 0x13, then makes four records (Stg_particle_emitter_spawn_warmed) at the effect points named by St17_cursor_effect_picks[i].point, lowered by .drop, and keeps
 * their addresses at +0x504. Leaves f09 = 3 and state = 0. */
#ifdef NON_MATCHING
/* The PC passes zero for the flag read by Stg_particle_emitter_spawn_warmed, so [M43] does not apply.
 * Equivalence test: src/pc/functest/st17_St17_cursor_effect_start.c. */
void St17_cursor_effect_start(StgRec *obj) {
    u16 point[4]; /* working copy of an effect point */
    u32 i;
    StgCursorFx *cursor = &((St17CursorRec *)obj)->cursor;

    Actor_anim_select_yaw_pose((u8 *)obj, 9, 0);
    cursor->phase_timer = 0x96;
    obj->vel_x = 0x280;
    cursor->spawn_delay = 0;
    obj->vel_y = 1;
    Sound_key_off_voice(0x11);
    Sound_key_off_voice(0x13);
    for (i = 0; i < 4; i++) {
        *(SVECTOR *)point = ((StgEffectPoints *)obj)->points[St17_cursor_effect_picks[i].point]; /* PS1-layout */
        point[1] -= St17_cursor_effect_picks[i].drop;
        cursor->fx[i] = PS1_A(Stg_particle_emitter_spawn_warmed(point, 0x80, 1, 0x10, -8, 0));
    }
    obj->f09 = 3;
    obj->state = 0;
}
#else
/* PS1EXACT(M7/P5): Pass five arguments even though the emitter reads a sixth flag. */
void St17_cursor_effect_start(StgRec *obj) {
    extern u8 *spawn_five(u16 *, u8, u8, s16, u32) __asm__("Stg_particle_emitter_spawn_warmed");
    u16 point[4]; /* working copy of an effect point */
    u32 i;
    StgCursorFx *cursor = &((St17CursorRec *)obj)->cursor;

    Actor_anim_select_yaw_pose((u8 *)obj, 9, 0);
    cursor->phase_timer = 0x96;
    obj->vel_x = 0x280;
    cursor->spawn_delay = 0;
    obj->vel_y = 1;
    Sound_key_off_voice(0x11);
    Sound_key_off_voice(0x13);
    for (i = 0; i < 4; i++) {
        *(SVECTOR *)point = ((StgEffectPoints *)obj)->points[St17_cursor_effect_picks[i].point]; /* PS1-layout */
        point[1] -= St17_cursor_effect_picks[i].drop;
        cursor->fx[i] = PS1_A(spawn_five(point, 0x80, 1, 0x10, -8));
    }
    obj->f09 = 3;
    obj->state = 0;
}
#endif
extern u8 St17_cursor_effect_delays[8];
extern u8 St17_cursor_effect_point_indices[16];
u8 *Pool_take_small_effect(void);


/* Per-frame step of a cursor effect group: calls Actor_move_by_heading with f44/f46/f48; when the countdown f04 of the block at +0x4E0 is 0 it is
 * reloaded from St17_cursor_effect_delays[rand & 7] and up to three records are made with Pool_take_small_effect (kind 5, f3 = 2, f0D = 2) with a position taken
 * from the point table by St17_cursor_effect_point_indices[rand & 0xF], otherwise f04 is decremented. Then sets the position (f1C/f1E/f20) of the four records
 * whose addresses are held at +0x504.. from the point St17_cursor_effect_picks[i].point, with y lowered by St17_cursor_effect_picks[i].drop. */
void St17_step_cursor_effect_group(u8 *record_bytes) {
    StgRec *rec = (StgRec *)record_bytes;
    StgCursorFx *cursor = &((St17CursorRec *)rec)->cursor;
    StgPos pos; /* the picked point, lowered */
    u32 i;

    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    if (cursor->spawn_delay == 0) {
        /* the table byte is sign-extended into the halfword: without the (s8) it is zero-extended, which shrinks the function from 452 to 444 bytes */
        cursor->spawn_delay = (s8)St17_cursor_effect_delays[rand() & 7];
        for (i = 0; i < 3; i++) {
            u32 point = St17_cursor_effect_point_indices[rand() & 0xF];
            StgFx *fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 2;
                fx->pos = ((St17CursorRec *)rec)->points[point];
                fx->f0D = 2;
            }
        }
    } else {
        cursor->spawn_delay = cursor->spawn_delay - 1;
    }
    for (i = 0; i < 4; i++) {
        pos = ((St17CursorRec *)rec)->points[St17_cursor_effect_picks[i].point];
        pos.y = pos.y - St17_cursor_effect_picks[i].drop; /* NEEDED: the asm stores pos.y to the stack copy and reloads it for f1E; a local for the lowered y: 8 differing lines, 448 B (formlint) */
        PS1_P(StgFx, cursor->fx[i])->f1C = pos.x;
        PS1_P(StgFx, cursor->fx[i])->f1E = pos.y;
        PS1_P(StgFx, cursor->fx[i])->f20 = pos.z;
    }
}

void St17_spawn_kind_01_spread_record(StgRec *obj, s32 slot, s32 angle_idx);

/* Uses the actor threshold to pick a spread and periodically spawns
 * one moving record on each side. Plays sound 0x1A5 for each pair. */
void St17_step_kind_01_spread_spawns(StgRec *actor) {
    s32 spread;
    u32 life;
    /* NEEDED (formlint plain variants): local timer: s16 -> s32: 14 differing lines, size 216 -> 212
     * B.
     */
    s16 timer;

    if ((u32)actor->f80 <= 0xF42400U) {
        timer = ((StgCursor *)((u8 *)actor + 0x4E0))->spawn_delay; /* PS1-layout */
        if (timer == 0) {
            ((StgCursor *)((u8 *)actor + 0x4E0))->spawn_delay = 2; /* PS1-layout */
            /* store first, then a fresh unsigned read of the word: kept for the match (no fold with the compare above) */
            life = (u32)actor->f80;
            spread = life <= 0x53EC60U;
            if (life <= 0x557300U) {
                spread = 2;
            }
            if (life <= 0x225510U) {
                spread = 3;
            }
            St17_spawn_kind_01_spread_record(actor, 0, spread);
            St17_spawn_kind_01_spread_record(actor, 1, spread);
            Sound_queue_command(0x1A5, 0, 0);
            return;
        }
        ((StgCursor *)((u8 *)actor + 0x4E0))->spawn_delay = timer - 1; /* PS1-layout */
    }
}

u8 *Pool_take_class60_actor(void);
extern u8 St17_spread_joint_indices[4];
extern s16 St17_spread_yaw_offsets[4];
/* The two (forward, side) halfword pairs at 0x8011BD6C (8 bytes) that the data split cuts into St17_spread_forward_offsets and St17_spread_side_offsets (the side of pair v is read through the second symbol): v is 0 or 1. */
extern s16 St17_spread_forward_offsets[4];
extern s16 St17_spread_side_offsets[3];

/* Spawns a moving kind-01 record from the selected actor attachment.
 * Its initial heading offsets left or right by the selected spread. */
void St17_spawn_kind_01_spread_record(StgRec *actor, s32 slot, s32 spread) {
    StgPos32Arr offset;
    StgPosArr velocity;
    StgRec *spawned;

    /* the call is written in each arm: a shared angle local compiles to a shorter sequence */
    if (slot == 0) {
        Offset_rotate_y(offset.values, (actor->f56 - St17_spread_yaw_offsets[spread]) & 0xFFF, 0x400, 0, 0);
    } else {
        Offset_rotate_y(offset.values, (actor->f56 + St17_spread_yaw_offsets[spread]) & 0xFFF, 0x400, 0, 0);
    }
    Math_round_fixed_to_s16(offset.values, velocity.values);
    spawned = (StgRec *)Pool_take_class60_actor();
    if (spawned != NULL) {
        spawned->f00 = 3;
        spawned->f02 = 1;
        spawned->f04 = 0;
        spawned->f0F = 4;
        spawned->pos.x = actor->f180[St17_spread_joint_indices[slot]].vx;
        spawned->pos.y = actor->f180[St17_spread_joint_indices[slot]].vy - 8;
        spawned->pos.z = actor->f180[St17_spread_joint_indices[slot]].vz;
        spawned->f1C = (u32)(s32)spawned->pos.x << 0x10;
        spawned->f20 = (u32)(s32)spawned->pos.y << 0x10;
        spawned->f24 = (u32)(s32)spawned->pos.z << 0x10;
        Position_add_rotated_offset(((StgMotionArr *)spawned)->pos.values, ((StgMotionArr *)spawned)->fix.values, actor->f56, St17_spread_forward_offsets[slot * 2], 0, St17_spread_side_offsets[slot * 2]);
        spawned->vel_x = (u32)(s32)velocity.point.x << 8;
        spawned->vel_y = 0x3000;
        spawned->vel_z = (u32)(s32)velocity.point.z << 8;
        spawned->accel_x = 0;
        spawned->accel_y = 0;
        spawned->f50 = 0;
    }
}

void St17_spawn_at_actor_point_5(StgRec *actor, s32 placement);

/* When the spawn timer reaches zero, emits a pair at actor point 5
 * and advances the four-position cycle. Plays sound 0x1A9 for each pair. */
void St17_step_point_5_spawn_pair(StgRec *actor) {
    St17SpawnCycle *cursor = (St17SpawnCycle *)actor->f4E0; /* PS1-layout */

    if (cursor->f04 == 0) {
        cursor->f04 = 2;
        St17_spawn_at_actor_point_5(actor, cursor->f06);
        St17_spawn_at_actor_point_5(actor, cursor->f06 + 4);
        cursor->f06 = (cursor->f06 + 1) & 3;
        Sound_queue_command(0x1A9, 0, 0);
        return;
    }
    cursor->f04 -= 1;
}

/* One table of eight (forward, side) halfword pairs at 0x8011BD74 (32 bytes) that the data split cuts into St17_point_5_forward_offsets (the first halfword) and St17_point_5_side_offsets
 * (the other 15; the original addresses the side of pair v through the second symbol): v is 0..7, so both reads stay inside the table. */
extern s16 St17_point_5_forward_offsets[16];
extern s16 St17_point_5_side_offsets[15];
extern u16 St17_point_5_y_subtractions[4];
extern s16 St17_point_5_yaw_offsets[8];
extern u16 St17_point_5_vertical_velocities[8];

/* Spawns a moving record at actor point 5. The placement index selects
 * the offset and the height. The actor heading and a random spread
 * determine the horizontal velocity. */
void St17_spawn_at_actor_point_5(StgRec *actor, s32 placement) {
    StgPos32Arr offset;
    StgPosArr velocity;
    StgRec *spawned;

    Offset_rotate_y(offset.values, (actor->f56 + St17_point_5_yaw_offsets[rand() & 7]) & 0xFFF, 0x400, 0, 0);
    Math_round_fixed_to_s16(offset.values, velocity.values);
    spawned = (StgRec *)Pool_take_class60_actor();
    if (spawned != NULL) {
        spawned->f00 = 3;
        spawned->f02 = 1;
        spawned->f04 = 0;
        spawned->f0F = 4;
        spawned->pos.x = actor->f180[5].vx;
        spawned->pos.y = actor->f180[5].vy - St17_point_5_y_subtractions[placement & 3];
        spawned->pos.z = actor->f180[5].vz;
        spawned->f1C = (u32)(s32)spawned->pos.x << 0x10;
        spawned->f20 = (u32)(s32)spawned->pos.y << 0x10;
        spawned->f24 = (u32)(s32)spawned->pos.z << 0x10;
        Position_add_rotated_offset(((StgMotionArr *)spawned)->pos.values, ((StgMotionArr *)spawned)->fix.values, actor->f56, St17_point_5_forward_offsets[placement * 2], 0, St17_point_5_side_offsets[placement * 2]);
        spawned->vel_x = (u32)(u16)velocity.point.x << 8;
        spawned->vel_y = St17_point_5_vertical_velocities[rand() & 7];
        spawned->vel_z = (u32)(u16)velocity.point.z << 8;
        spawned->accel_x = 0;
        spawned->accel_y = 0;
        spawned->f50 = 0;
    }
}

/* On the orbit timer, allocate a kind 6 homing shot at the actor's stored vector 10
 * with a Y offset of -0x100. Target the player sub-record and initialize the
 * shot matrix with random rotation and uniform scale. */
void St17_spawn_orbit_homing_shot(StgRec *actor) {
    VECTOR scale;
    SVECTOR rotation;
    MATRIX *matrix;
    StgRec *shot;

    shot = (StgRec *)Pool_take_class60_actor();
    if (shot != NULL) {
        shot->f00 = 1;
        shot->f03 = 6;
        shot->f02 = 0;
        shot->fB8 = PS1_A((u8 *)((PL_WORK *)Player_work) + 0x3A8) /* PS1-layout */;
        shot->pos.x = actor->f180[10].vx;
        shot->pos.y = actor->f180[10].vy - 0x100;
        shot->pos.z = actor->f180[10].vz;
        shot->f1C = (u32)(s32)shot->pos.x << 0x10;
        shot->f20 = (u32)(s32)shot->pos.y << 0x10;
        shot->f24 = (u32)(s32)shot->pos.z << 0x10;
        rotation.vz = 0; /* the zero rotation store stays before the random calls: after the second one four lines change */
        rotation.vx = -(rand() & 0x3FF);
        matrix = (MATRIX *)((u8 *)shot + 0x8C); /* PS1-layout */
        rotation.vy = rand() & 0xFFF;
        RotMatrixYXZ(&rotation, matrix);
        scale.vz = 0x200; /* scale stores in z, y, x order: x, y, z changes two lines */
        scale.vy = 0x200;
        scale.vx = 0x200;
        ScaleMatrix(matrix, &scale);
    }
}

/* Update the object through St17_step_cursor_effect_group, then advance its animation.
 * The object kind is not identified. */
void St17_step_cursor_effect_group_and_anim(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    St17_step_cursor_effect_group(record_bytes);
    Actor_anim_tick_b(record_bytes);
}

/* Kind 0x0F keeps the glow spark group handle and nine source vectors at +0x440.
 * The setup handler passes the vector array to the kind-2 effect allocator. */
typedef struct {
    u32 effect_handle;
    SVECTOR points[9];
} St17SparkPointWork;
PS1_LAYOUT(St17SparkPointWork, 0x4C);
STATIC_ASSERT(STG_OFF(St17SparkPointWork, points) == 4, st17_spark_points_off);

typedef struct {
    u8 prefix[0x440];
    St17SparkPointWork spark;
} St17SceneSparkActor;
PS1_LAYOUT(St17SceneSparkActor, 0x48C);
STATIC_ASSERT(STG_OFF(St17SceneSparkActor, spark) == 0x440, st17_scene_spark_work_off);

void St17_copy_scene_actor_spark_points(StgRec *, St17SparkPointWork *);
extern u32 St17_scene_approach_actor_states[];
typedef void StgFnScene3(StgRec *, StgRec *, u32 *);

/* Kind 0x0F saves its transform and dispatches its scene state through
 * St17_scene_approach_actor_states. Starts or advances animation before refreshing the linked
 * glow spark source points. */
void St17_step_scene_actor(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    PS1_FN(StgFnScene3, St17_scene_approach_actor_states[obj->f08])(
        obj, (StgRec *)D_800C4C48, &((St17SceneSparkActor *)obj)->spark.effect_handle);
    if ((u8)obj->anim_id != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, obj->f0D);
    } else {
        Actor_anim_tick_b(obj);
    }
    St17_copy_scene_actor_spark_points(obj, &((St17SceneSparkActor *)obj)->spark);
}
s32 St17_alloc_kind_effect(StgRec *record, s32 kind, void *base);

/* State 0 of the st17 scene actor (St17_scene_approach_actor_states[0]): sets f00 mask 0x02, scale, colour 0x4210 and f44 0x300, clears its motion
 * words, makes its kind-2 glow effect object (St17_alloc_kind_effect, the handle in work[0]) and moves to the approach state. The
 * scene record argument is unused. */
void St17_init_scene_actor(StgRec *obj, StgRec *unused_scene, u32 *work) {
    obj->f00 = obj->f00 | 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->prev_anim_id = 0xFF;
    obj->f78 = 0;
    obj->anim_id = 0;
    obj->vel_x = 0x300;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f0C = 0;
    obj->f0D = 0;
    *work = St17_alloc_kind_effect(obj, 2, work + 1);
    obj->f09 = 0;
    obj->f08 = obj->f08 + 1;
}


void Pool_defer_class40_free(u8 *rec);

/* Moves the actor after scene tick 0x3C. Releases its linked object
 * as scene phase 1 starts and advances the actor at scene phase 5. */
void St17_step_scene_actor_approach(StgRec *actor, StgRec *scene, u32 *work) {
    switch (actor->f09) {
    case 0:
        if (scene->f09 == 0 && scene->f10 >= 0x3C) {
            Actor_move_by_heading((u8 *)actor, 0x100, 0, 0);
            return;
        }
        if (scene->f09 == 1) {
            if (scene->f10 != 1) {
                return;
            }
            actor->f09 += 1;
            return;
        }
        return;
    case 1:
        Pool_defer_class40_free(PS1_P(u8, *work));
        actor->f09 += 1;
        return;
    case 2:
        if (scene->f09 == 5) {
            actor->f09 = 0;
            actor->f08 += 1;
        }
        break;
    }
}

/* Waits 0x20 ticks, then reduces the X and Y movement steps
 * for 0x40 ticks. Switches animation before the descent at scene
 * tick 0x97. */
void St17_step_scene_actor_brake_and_descend(StgRec *actor, StgRec *scene, u32 *unused_work) {
    switch (actor->f09) {
    case 0:
        if (actor->f0C < 0x20) {
            actor->f0C++;
        } else {
            actor->f0C = 0;
            actor->f09++;
        }
        break;
    case 1:
        if (actor->f0C >= 0x11) {
            actor->anim_id = 5;
        }
        if (actor->f0C < 0x40) {
            actor->vel_x -= 0xC;
            actor->vel_y -= 0xC;
            actor->f0C++;
        } else {
            actor->f09++;
        }
        break;
    case 2:
        actor->anim_id = 4;
        actor->f0C = 0;
        actor->f0D = 0;
        actor->f09++;
        return;
    case 3:
        if (scene->f10 < 0x97) {
            actor->vel_y = 0;
        } else {
            actor->vel_y = -0x400;
        }
        break;
    default:
        return;
    }
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, 0);
}

/* Copy the nine model vectors from elements 1 through 9. Each vector
 * supplies one row of the linked glow spark group. */
void St17_copy_scene_actor_spark_points(StgRec *actor, St17SparkPointWork *work) {
    s8 row; /* NEEDED: s32 changes 22 lines and shrinks 96 to 72 B; asm: sll/sra 24 sign-extends the counter. */

    row = 0;
    do {
        work->points[row] = actor->f180[row + 1];
        row++;
    } while (row < 9);
}
