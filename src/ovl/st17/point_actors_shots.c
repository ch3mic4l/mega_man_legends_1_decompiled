/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "ovl/stgring.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "psyq/libc.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stganim.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "sndseq.h"
#include "mojislot.h"
#include "movecheck.h"
#include "stage_id.h"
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
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
s32 St17_alloc_kind_effect(StgRec *, s32, void *);
extern u8 D_800C4C48[];
extern SVECTOR St17_stage_actor_local_points[7];
extern StgPos St17_stage_actor_world_points[7];

/* Per-frame step of a stage object (ObjCall handler): saves pos/fix/rot to pos2/fix2/rot2 and runs state f08: 0 initialises it
 * and keeps the record St17_alloc_kind_effect makes in the scene word fA0 (mask 0x20 set in its f06); 3 sets f58; 4 steps f58 by mask 0x08
 * of the scene counter f10 and, at f10 == 0x5A, sets the f44..f50 speeds; 5 integrates them into pos. Then the 7 points St17_stage_actor_world_points
 * get pos plus St17_stage_actor_local_points rotated by rot. The object kind is not known, so the name stays. */
void St17_init_stage_actor_and_link(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    MATRIX rot_matrix;
    SVECTOR rotated;
    SVECTOR *src;
    s32 i;
    StgRec *linked;
    SceneRec *scene = (SceneRec *)D_800C4C48;

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    switch (record->f08) {
    case 0:
        record->f00 |= 2;
        Table_lookup_entry_stage((u8 *)record, 0);
        record->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(record, 0x200, 0); /* then f15E is stored on top: one final 0x42100200 word changes the code */
        record->f15E = 0x4210;
        record->f78 = 0;
        record->vel_x = 0;
        record->vel_y = 0;
        record->vel_z = 0;
        record->f0C = 0;
        record->f0D = 0;
        Actor_anim_select_yaw_pose((u8 *)record, 9, 0);
        record->f08 = record->f08 + 1;
        scene->fA0 = St17_alloc_kind_effect(record, 3, St17_stage_actor_world_points);
        linked = PS1_P(StgRec, scene->fA0);
        linked->f06 |= 0x20;
        break;
    case 1:
        Actor_anim_tick_b(record);
        break;
    case 3:
        record->rot_z = 0x28;
        Actor_anim_step_pose(record);
        Actor_pose_build_yxz((u8 *)record);
        record->f08 = record->f08 + 1;
        break;
    case 4:
        /* NEEDED (formlint plain variants): reread scene->f10 x2 cached in a new local of the field's own type: 16 differing
         * lines, size 820 -> 816 B.
         */
        if (scene->record_frames & 8) {
            record->rot_z = record->rot_z + 0xA;
        } else {
            record->rot_z = record->rot_z - 0xA;
        }
        if (scene->record_frames == 0x5A) {
            record->vel_x = -0x14;
            record->vel_y = 0x40;
            record->accel_y = 4;
            record->vel_z = -0x140;
            record->f50 = -4;
            record->f08 = record->f08 + 1;
        }
        Actor_anim_step_pose(record);
        Actor_pose_build_yxz((u8 *)record);
        break;
    case 5:
        /* NEEDED (formlint plain variants): reread record->vel_z x2 cached in a new local of the
         * field's own type: 11 differing lines.
         */
        record->vel_z = record->vel_z + record->f50;
        record->rot_z = record->rot_z + (record->vel_z >> 4);
        record->pos.x = record->pos.x + record->vel_x;
        /* NEEDED (formlint plain variants): reread record->vel_y x2 cached in a new local of the
         * field's own type: 20 differing lines.
         */
        record->vel_y = record->vel_y + record->accel_y;
        record->pos.y = record->pos.y + (record->vel_y >> 4);
        record->pos.z = record->pos.z + 0xF;
        ((StgMove *)record)->fix.x = (s32)((u32)(s32)record->pos.x << 0x10);
        ((StgMove *)record)->fix.y = (s32)((u32)(s32)record->pos.y << 0x10);
        ((StgMove *)record)->fix.z = (s32)((u32)(s32)record->pos.z << 0x10);
        Actor_anim_step_pose(record);
        Actor_pose_build_yxz((u8 *)record);
        break;
    }
    src = St17_stage_actor_local_points;
    for (i = 0; i < 7; i++) {
        RotMatrixYXZ((SVECTOR *)((u8 *)record + 0x54) /* PS1-layout */, &rot_matrix);
        ApplyMatrixSV(&rot_matrix, src, &rotated);
        St17_stage_actor_world_points[i].x = record->pos.x + rotated.vx;
        St17_stage_actor_world_points[i].y = record->pos.y + rotated.vy;
        St17_stage_actor_world_points[i].z = record->pos.z + rotated.vz;
        src++;
    }
}

extern u32 St17_group_12_variants[];

/* Calls St17_group_12_variants[f03] with obj and the address obj + 0x3C0. */
void St17_group_12_dispatch_f03_variant(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn2, St17_group_12_variants[obj->f03])(obj, (s32 *)((u8 *)obj + 0x3C0) /* PS1-layout */);
}

void Table_lookup_entry_alt(u8 *, u8 *);

/* Initializes the actor and saves its prior transform.
 * Applies negative Z velocity above a variant-dependent Z threshold and eases it toward zero below that threshold. */
void St17_step_actor_z_velocity_limit(StgRec *actor, s32 *unused_subrecord) {
    s32 variant;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = *(u8 *)&actor->anim_id;
    if (actor->f08 == 0) {
        actor->f00 |= 0x42;
        Table_lookup_entry_alt((u8 *)actor, (u8 *)0);
        actor->scale_xy = 0x0C000C00;
        STG_SET_SCALEZ_COLOUR(actor, 0xC00, 0); /* then f15E is stored on top: one final 0x42100C00 word changes the code */
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->prev_anim_id = 0xFF;
        actor->vel_z = 0;
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
    }
    variant = actor->f0C;
    if (variant < 5) {
        if (((StgMove *)actor)->pos.z > variant * 0x540 + 0x1E00) {
            actor->vel_z = -((5 - variant) * 4);
        } else if (actor->vel_z < 0) {
            actor->vel_z = actor->vel_z + 8;
            if (actor->vel_z > 0) {
                actor->vel_z = 0;
            }
        }
    }
    ((StgMove *)actor)->pos.z = ((StgMove *)actor)->pos.z + actor->vel_z;
    ((StgMove *)actor)->fix.z = (s32)((u32)(s32)((StgMove *)actor)->pos.z << 0x10);
    if (*(u8 *)&actor->anim_id != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0);
    } else {
        Actor_anim_tick_b(actor);
    }
}

/* PS1-layout: twelve brightness-bearing vectors at record offset 0x180. */
typedef struct {
    u8 pad0[0x180];
    SVECTOR vectors[12];
} StgBrightness12;
PS1_LAYOUT(StgBrightness12, 0x1E0);

void St17_set_point_brightness(StgRec *, u8 *, s32, s32);
extern u32 St17_point_actor_states[];

/* Work shared by the point-motion states and their attachments. */
typedef struct {
    u8 pad0[4];
    s32 first_effect_addr;
    s32 second_effect_addr;
    s32 effect_handle;
    u32 row_handle;
    u16 phase_flags;
    u8 pad16[2];
    s16 step_ticks;
    s16 bob_phase;
    u8 pad1C[2];
    u8 near_value_base;
    u8 brightness_phase;
    StgPos pts[16];
    u16 point_life[12];
    u16 initial_point_life[12];
    StgEnt8 links[12];
    u8 point_state[12];
    u8 mode_7_count;
    u8 mode_8_count;
    u8 mode_9_count;
    u8 message_index;
    u8 pending_messages;
    u8 handled_messages;
    u16 frame_count;
} StgPoints;
PS1_LAYOUT(StgPoints, 0x144);
STATIC_ASSERT(STG_OFF(StgPoints, pts) == 0x20, st17_point_positions_offset);
STATIC_ASSERT(STG_OFF(StgPoints, point_life) == 0xA0, st17_point_life_offset);
STATIC_ASSERT(STG_OFF(StgPoints, initial_point_life) == 0xB8, st17_initial_point_life_offset);
STATIC_ASSERT(STG_OFF(StgPoints, links) == 0xD0, st17_point_links_offset);

/* The head of the record behind the sub_words argument, as these handlers use it (PS1-layout, partial): flags at 0x14, the random halfword refreshed every frame at 0x16, the step counter at 0x18. */
typedef struct {
    u8 pad00[0x14];
    u16 flags;      /* 0x14 */
    s16 random_bits;        /* 0x16 */
    s16 step;       /* 0x18 */
} StgSubWords;
PS1_LAYOUT(StgSubWords, 0x1A);

/* Copies pos, fix and rot to pos2, fix2 and rot2 and fAD = fAC, stores rand() in the halfword at
 * sub_words + 0x16, calls St17_set_point_brightness(obj, sub_words, 0xC, 0x4210) and St17_point_actor_states[f08](obj, sub_words). Then
 * calls Actor_anim_select_yaw_pose(obj, fAC, 0) when fAC differs from fAD, else Actor_anim_tick_b(obj), and
 * finally increments the halfword at sub_words + 0x142. */
void St17_step_point_actor_state_and_clip(StgRec *obj, s32 *sub_words) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = *(u8 *)&obj->anim_id;
    ((StgSubWords *)sub_words)->random_bits = rand();
    St17_set_point_brightness(obj, (u8 *)sub_words, 0xC, 0x4210);
    PS1_FN(StgFn2, St17_point_actor_states[obj->f08])(obj, (s32 *)sub_words);
    if (*(u8 *)&obj->anim_id != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    ((StgPoints *)sub_words)->frame_count = ((StgPoints *)sub_words)->frame_count + 1;
}

/* StgPoints and what follows it in the same object (PS1-layout): a word at 0x144 and a 0x10-byte sub-buffer at 0x148. */
typedef struct {
    StgPoints pts;
    u32 spawn_count;
    u8 sub[0x10];
} StgPointsExt;
PS1_LAYOUT(StgPointsExt, 0x158);

void Chase_init(u8 *, u8, u32);
u8 *Stg_row_table_alloc(StgRec *, s8, u8 *);
extern u32 Stage_class_40_kind_table;
/* A table of 16 offsets (x, y, z and a fourth halfword, 8 bytes each) from the record's position. */
typedef struct {
    u16 x, y, z;
    s16 w;
} StgOfs;
PS1_LAYOUT(StgOfs, 8);
extern StgOfs St17_actor_point_offsets[];

/* The point-life bytes in each model entry selected through Stage_class_40_kind_table. */
typedef struct {
    u8 prefix[8];
    u8 life_9;
    u8 near_value_base;
    u8 life_0_10;
    u8 life_1_11;
    u8 life_2;
    u8 life_other;
} St17PointLifeModel;
PS1_LAYOUT(St17PointLifeModel, 0xE);

/* Initializes twelve point life values and places sixteen model points.
 * Opens the two point attachments and clears the work for the motion states. */
void St17_init_point_life_and_attachments(StgRec *actor, s32 *point_storage) {
    StgPointsExt *work = (StgPointsExt *)point_storage;
    s16 slot; /* The original sign-extends slot with sll/sra by 16. Widening it changes 86 linked lines (704 to 636 B). */
    const St17PointLifeModel *model_entry;
    s32 life;

    actor->f00 |= 0x42;
    Table_lookup_entry_alt((u8 *)actor, (u8 *)0);
    actor->scale_xy = 0x0C000C00;
    STG_SET_SCALEZ_COLOUR(actor, 0xC00, 0);
    model_entry = PS1_P(St17PointLifeModel, PS1_P(u32, Stage_class_40_kind_table)[actor->f02]);
    slot = 0;
    do {
        /* the store is written in every arm: the address is formed per arm and the tail is merged */
        switch (slot) {
        case 9:
            work->pts.point_life[slot] = (u32)model_entry->life_9 << 4;
            break;
        case 0:
        case 10:
            work->pts.point_life[slot] = (u32)model_entry->life_0_10 << 4;
            break;
        case 1:
        case 11:
            work->pts.point_life[slot] = (u32)model_entry->life_1_11 << 4;
            break;
        case 2:
            work->pts.point_life[slot] = (u32)model_entry->life_2 << 4;
            break;
        default:
            work->pts.point_life[slot] = (u32)model_entry->life_other << 4;
            break;
        }
        work->pts.initial_point_life[slot] = work->pts.point_life[slot];
        work->pts.links[slot].f4 = 0;
        work->pts.links[slot].f0 = 0;
        work->pts.point_state[slot] = 0xFF;
        slot++;
    } while (slot < 0xC);
    life = work->pts.initial_point_life[2] + (work->pts.initial_point_life[1] + (work->pts.initial_point_life[9] + work->pts.initial_point_life[0]));
    actor->fB0 = life;
    actor->fB2 = life;
    actor->f6E = life;
    St17_set_point_brightness(actor, (u8 *)work, 0xC, 0x4210);
    for (slot = 0; slot < 0x10; slot++) {
        StgPos *point = &work->pts.pts[slot];

        point->x = St17_actor_point_offsets[slot].x + actor->pos.x;
        point->y = St17_actor_point_offsets[slot].y + actor->pos.y;
        point->z = St17_actor_point_offsets[slot].z + actor->pos.z;
    }
    work->pts.near_value_base = model_entry->near_value_base;
    work->pts.effect_handle = St17_alloc_kind_effect(actor, 0, &work->pts.pts[0]);
    work->pts.row_handle = PS1_A(Stg_row_table_alloc(actor, 1, (u8 *)&work->pts.pts[3]));
    work->pts.phase_flags = 2;
    work->pts.step_ticks = 0;
    work->pts.bob_phase = 0;
    work->pts.first_effect_addr = 0;
    work->pts.second_effect_addr = 0;
    work->pts.brightness_phase = 0;
    work->pts.mode_7_count = 0;
    work->pts.mode_8_count = 0;
    work->pts.mode_9_count = 0;
    work->pts.message_index = 0;
    work->pts.handled_messages = 0;
    work->pts.pending_messages = 0;
    work->pts.frame_count = 0;
    work->spawn_count = 0;
    Chase_init(work->sub, 0, 0);
    actor->prev_anim_id = 0xFF;
    actor->f0C = 0;
    actor->vel_z = 0;
    actor->vel_y = 0;
    actor->vel_x = 0;
    actor->f50 = 0;
    actor->accel_y = 0;
    actor->accel_x = 0;
    actor->f78 = 0;
    actor->anim_id = 0;
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}


void St17_step_point_timers(ObjHdr *, s32 *);
void Stg_update_attachment_spawns(StgRec *, StgPoints *);
void St17_refresh_actor_point_positions_and_links(StgRec *, StgPoints *);
void St17_step_pending_point_messages(StgRec *, StgPoints *);
typedef void StgFnTail(StgRec *, StgSubTail *);
extern u32 St17_point_motion_phases[11];

/* Steps point timers, attachment spawns and the current motion phase.
 * Applies phase transitions from the point flags, processes pending messages
 * and advances the two-byte slot cursor. */
void St17_step_point_motion_phases(StgRec *actor, s32 *point_storage) {
    StgPoints *points = (StgPoints *)point_storage;
    u32 next_phase; /* the shared store of the default or the 0x40 variant: if/else arms per case move the cases around */

    if (points->phase_flags & 2) {
        St17_step_point_timers((ObjHdr *)actor, point_storage);
    }
    Stg_update_attachment_spawns(actor, points);
    PS1_FN(StgFnTail, St17_point_motion_phases[actor->f09])(actor, (StgSubTail *)point_storage);
    if (points->phase_flags & 1) {
        /* actor->f09 is read again here (after the call): caching it in a local changes 44 lines (564 -> 568 bytes) */
        switch (actor->f09) {
        case 0:
            actor->f09 = 9;
            break;
        case 3:
        case 5:
            next_phase = 7;
            if (points->phase_flags & 0x40) {
                next_phase = 2;
            }
            actor->f09 = next_phase;
            break;
        case 1:
        case 6:
            next_phase = 8;
            if (points->phase_flags & 0x40) {
                next_phase = 4;
            }
            actor->f09 = next_phase;
            break;
        case 2:
        case 4:
            next_phase = 9;
            if (points->phase_flags & 0x40) {
                next_phase = 10;
            }
            actor->f09 = next_phase;
            break;
        case 7:
            if (!(points->phase_flags & 0x40)) {
                if (points->phase_flags & 0x10) {
                    actor->f09 = 1;
                } else if (points->phase_flags & 0x20) {
                    actor->f09 = 2;
                }
            } else {
                actor->f09 = 2;
            }
            break;
        case 8:
            if (!(points->phase_flags & 0x40)) {
                if (points->phase_flags & 8) {
                    actor->f09 = 3;
                } else if (points->phase_flags & 0x20) {
                    actor->f09 = 4;
                }
            } else {
                actor->f09 = 4;
            }
            break;
        case 9:
            if (points->phase_flags & 0x40) {
                actor->f09 = 10;
            } else if (points->phase_flags & 8) {
                actor->f09 = 5;
            } else if (points->phase_flags & 0x10) {
                actor->f09 = 6;
            }
            break;
        case 10:
            actor->f08 = 2;
            actor->f09 = 0;
            break;
        }
        actor->state = 0;
        points->phase_flags = points->phase_flags & 0xFFC6;
    }
    if (points->phase_flags & 2) {
        St17_refresh_actor_point_positions_and_links(actor, points);
    }
    St17_step_pending_point_messages(actor, points);
    points->brightness_phase = (points->brightness_phase + 2) & 0x1F;
}

/* Steps the timed motion for point mode 2. Updates velocity and
 * position each tick and consumes the snap request in the motion record
 * before publishing the fixed-point coordinates. */
void St17_step_timed_path_to_left_offset(StgRec *actor, s32 *motion_work) {
    StgSubTail *motion = (StgSubTail *)motion_work;
    s32 tick;
    s32 phase;

    phase = actor->f09;
    switch (phase) {
    case 0:
        motion->f18 = 0;
        actor->accel_x = 0;
        actor->accel_y = 0;
        actor->f50 = 0;
        actor->f09 += 1;
        /* fallthrough */
    case 1:
        tick = motion->f18;
        if (tick < 0x1FC) {
            switch (tick) {
            case 0x0:
                actor->accel_x = -1;
                actor->accel_y = -1;
                break;
            case 0x10:
                actor->accel_x = 0;
                actor->accel_y = 0;
                actor->f0C = 1;
                break;
            case 0x30:
                actor->accel_y = 1;
                break;
            case 0x40:
                actor->accel_y = 0;
                break;
            case 0x88:
                actor->f50 = -1;
                break;
            }
            motion->f18 = (u16) motion->f18 + 1;
        } else {
            motion->f18 = 0;
            actor->accel_x = 0;
            actor->accel_y = 0;
            actor->f50 = 0;
            actor->f09 += 1;
        }
        break;
    }
    /* NEEDED (formlint plain variants): reread actor->vel_x x2 cached in a new local of the field's own
     * type: 8 differing lines, size 452 -> 448 B.
     */
    actor->vel_x = (u16) actor->vel_x + (u16) actor->accel_x;
    /* NEEDED (formlint plain variants): reread actor->vel_y x2 cached in a new local of the field's own
     * type: 14 differing lines, size 452 -> 448 B.
     */
    actor->vel_y = (u16) actor->vel_y + (u16) actor->accel_y;
    /* NEEDED (formlint plain variants): reread actor->vel_z x2 cached in a new local of the field's own
     * type: 15 differing lines, size 452 -> 448 B.
     */
    actor->vel_z = (u16) actor->vel_z + (u16) actor->f50;
    actor->pos.x = (u16) actor->pos.x + (u16) actor->vel_x;
    actor->pos.y = (u16) actor->pos.y + (u16) actor->vel_y;
    actor->pos.z = (u16) actor->pos.z + (u16) actor->vel_z;
    if ((u16) motion->f14 & 4) {
        actor->pos.x = -0x1000;
        actor->pos.y = -0x400;
        actor->pos.z = 0x400;
        motion->f14 = (u16) motion->f14 & 0xFFFB;
    }
    actor->f1C = (u32)actor->pos.x << 0x10;
    actor->f20 = (u32)actor->pos.y << 0x10;
    actor->f24 = (u32)actor->pos.z << 0x10;
}

void St17_step_path_2_4_acceleration(StgRec *obj, s32 *sub_words);
void St17_step_outer_path_acceleration(StgRec *actor, StgSubTail *motion);

/* The +0x308 sub-record of the stage record as this handler sees it (PS1-layout: offsets from 0x308 in the comments; the 0x140 byte is StgRec's 0x448). */
typedef struct {
    u8 pad0[0x14];
    s16 phase_flags;        /* 0x14 (StgRec f31C) */
    u8 pad16[0x2];
    s16 step_ticks;        /* 0x18 (StgRec f320) */
    u8 pad1A[0x126];
    u8 pending_messages;        /* 0x140 (StgRec 0x448) */
    u8 pad141[0x3];
} StgSub308;
PS1_LAYOUT(StgSub308, 0x144);

/* Changes depth and height acceleration at fixed ticks in two path
 * phases. Snaps to each phase endpoint and marks the path complete
 * at the second endpoint. */
void St17_step_timed_depth_and_height_path(StgRec *actor, StgSubTail *sub) {
    StgSub308 *motion = (StgSub308 *)sub;
    s32 tick;

    switch (actor->state) {
    case 0:
        motion->step_ticks = 0;
        actor->accel_x = 0;
        actor->accel_y = 0;
        actor->f50 = 0;
        actor->state += 1;
        break;
    case 1:
        tick = motion->step_ticks;
        if (tick < 0xD0) {
            switch (tick) {
            case 0x0:
                actor->f50 = -1;
                break;
            case 0x10:
                actor->f50 = 0;
                break;
            case 0xC0:
                actor->f50 = 1;
                break;
            }
            motion->step_ticks = motion->step_ticks + 1;
        } else {
            motion->step_ticks = 0;
            motion->phase_flags = motion->phase_flags | 4;
            actor->accel_x = 0;
            actor->accel_y = 0;
            actor->f50 = 0;
        }
        break;
    case 2:
        tick = motion->step_ticks;
        if (tick < 0x1F0) {
            switch (tick) {
            case 0x0:
                actor->f50 = 1;
                break;
            case 0x10:
                actor->f50 = 0;
                break;
            case 0x100:
                actor->accel_y = 1;
                break;
            case 0x110:
                actor->accel_y = 0;
                break;
            case 0x1E0:
                actor->accel_y = -1;
                actor->f50 = -1;
                break;
            }
            motion->step_ticks = motion->step_ticks + 1;
        } else {
            motion->step_ticks = 0;
            motion->phase_flags = motion->phase_flags | 5;
            actor->accel_x = 0;
            actor->accel_y = 0;
            actor->f50 = 0;
            motion->pending_messages |= 1;
        }
        break;
    }
    /* NEEDED (formlint plain variants): reread actor->vel_x x2 cached in a new local of the field's own
     * type: 9 differing lines, size 640 -> 636 B.
     */
    actor->vel_x = actor->vel_x + actor->accel_x;
    /* NEEDED (formlint plain variants): reread actor->vel_y x2 cached in a new local of the field's own
     * type: 15 differing lines, size 640 -> 636 B.
     */
    actor->vel_y = actor->vel_y + actor->accel_y;
    /* NEEDED (formlint plain variants): reread actor->vel_z x2 cached in a new local of the field's own
     * type: 16 differing lines, size 640 -> 636 B.
     */
    actor->vel_z = actor->vel_z + actor->f50;
    actor->pos.x = actor->pos.x + actor->vel_x;
    actor->pos.y = actor->pos.y + actor->vel_y;
    actor->pos.z = actor->pos.z + actor->vel_z;
    if (motion->phase_flags & 4) {
        if (actor->state == 1) {
            actor->pos.y = -0x1A00;
            actor->pos.x = 0;
            actor->pos.z = -0x600;
            actor->state += 1;
        } else {
            actor->pos.y = -0xC00;
            actor->pos.x = 0;
            actor->pos.z = 0x1800;
        }
        motion->phase_flags = motion->phase_flags & 0xFFFB;
    }
    actor->f1C = (u32)actor->pos.x << 0x10;
    actor->f20 = (u32)actor->pos.y << 0x10;
    actor->f24 = (u32)actor->pos.z << 0x10;
}

/* Steps the actor's movement along the timed path. Variant 1 mirrors
 * the X acceleration and later reset X. Copies position to fixed point. */
void St17_step_mirrored_actor_path(StgRec *actor, StgSubTail *motion) {
    s32 tick;
    s16 accel_x; /* the narrow -1/1 value: widening it to s32 changes four lines */

    if (actor->state == 0) {
        motion->f18 = 0;
        actor->accel_x = 0;
        actor->accel_y = 0;
        actor->f50 = 0;
        actor->state += 1;
    }
    tick = motion->f18;
    if (tick < 0x2F8) {
        switch (tick) {
        case 0x0:
            actor->accel_x = 0;
            actor->accel_y = -1;
            break;
        case 0x74:
            accel_x = -1;
            /* NEEDED (formlint plain variants): reread actor->f09 x3 cached in a new local of the
             * field's own type: 13 differing lines, size 616 -> 608 B.
             */
            if (actor->f09 == 1) {
                accel_x = 1;
            }
            actor->accel_x = accel_x;
            break;
        case 0x16C:
            actor->accel_y = 1;
            break;
        case 0x17C:
            motion->f14 = motion->f14 | 4;
            break;
        case 0x10:
        case 0x18C:
            actor->accel_y = 0;
            break;
        case 0x274:
            accel_x = 1;
            if (actor->f09 == 1) {
                accel_x = -1;
            }
            actor->accel_x = accel_x;
            break;
        case 0x84:
        case 0x284:
            actor->accel_x = 0;
            break;
        case 0x2E8:
            actor->accel_y = -1;
            break;
        }
        motion->f18 = motion->f18 + 1;
    } else {
        motion->f18 = 0;
        motion->f14 = motion->f14 | 5;
        actor->accel_x = 0;
        actor->accel_y = 0;
    }
    /* NEEDED (formlint plain variants): reread actor->vel_x x2 cached in a new local of the field's own
     * type: 9 differing lines, size 616 -> 612 B.
     */
    actor->vel_x = actor->vel_x + actor->accel_x;
    /* NEEDED (formlint plain variants): reread actor->vel_y x2 cached in a new local of the field's own
     * type: 15 differing lines, size 616 -> 612 B.
     */
    actor->vel_y = actor->vel_y + actor->accel_y;
    /* NEEDED (formlint plain variants): reread actor->vel_z x2 cached in a new local of the field's own
     * type: 16 differing lines, size 616 -> 612 B.
     */
    actor->vel_z = actor->vel_z + actor->f50;
    actor->pos.x = actor->pos.x + actor->vel_x;
    actor->pos.y = actor->pos.y + actor->vel_y;
    /* NEEDED (formlint plain variants): reread actor->pos.z x2 cached in a new local of the field's
     * own type: 23 differing lines, size 616 -> 612 B.
     */
    actor->pos.z = actor->pos.z + actor->vel_z;
    if (motion->f14 & 4) {
        if (actor->state == 1) {
            actor->pos.x = 0;
            actor->pos.y = -0x1A00;
            actor->state += 1;
        } else {
            s32 reset_x = -0x1000;
            if (actor->f09 == 1) {
                reset_x = 0x1000;
            }
            actor->pos.x = reset_x;
            actor->pos.y = -0x340;
        }
        motion->f14 = motion->f14 & 0xFFFB;
    }
    actor->f1C = (u32)actor->pos.x << 0x10;
    actor->f20 = (u32)actor->pos.y << 0x10;
    actor->f24 = (u32)actor->pos.z << 0x10;
}

/* Integrates the selected acceleration schedule and updates the fixed-point position.
 * On the reset flag, returns the actor to the starting mark for its path. */
void St17_step_paired_motion_path(StgRec *actor, StgSubTail *motion) {
    u32 path;
    s32 reset_path;

    if (actor->state == 0) {
        motion->f18 = 0;
        actor->accel_x = 0;
        actor->accel_y = 0;
        actor->f50 = 0;
        actor->state += 1;
    }
    path = actor->f09;
    if ((path == 2) || (path == 4)) {
        St17_step_path_2_4_acceleration(actor, (s32 *) motion);
    } else {
        St17_step_outer_path_acceleration(actor, motion);
    }
    /* NEEDED (formlint plain variants): reread actor->vel_x x2 cached in a new local of the field's own
     * type: 14 differing lines, size 440 -> 436 B.
     */
    actor->vel_x = (u16) actor->vel_x + (u16) actor->accel_x;
    /* NEEDED (formlint plain variants): reread actor->vel_y x2 cached in a new local of the field's own
     * type: 20 differing lines, size 440 -> 436 B.
     */
    actor->vel_y = (u16) actor->vel_y + (u16) actor->accel_y;
    /* NEEDED (formlint plain variants): reread actor->vel_z x2 cached in a new local of the field's own
     * type: 21 differing lines, size 440 -> 436 B.
     */
    actor->vel_z = (u16) actor->vel_z + (u16) actor->f50;
    actor->pos.x = (u16) actor->pos.x + (u16) actor->vel_x;
    actor->pos.y = (u16) actor->pos.y + (u16) actor->vel_y;
    actor->pos.z = (u16) actor->pos.z + (u16) actor->vel_z;
    if ((u16) motion->f14 & 4) {
        reset_path = actor->f09;
        switch (reset_path) {
        case 5:
            actor->pos.x = -0x1000;
            actor->pos.y = -0x340;
            actor->pos.z = 0x600;
            break;
        case 6:
            actor->pos.x = 0x1000;
            actor->pos.y = -0x340;
            actor->pos.z = 0x600;
            break;
        case 4:
        case 2:
            actor->pos.y = -0xC00;
            actor->pos.x = 0;
            actor->pos.z = 0x1800;
            break;
        }
        motion->f14 = (u16) motion->f14 & 0xFFFB;
    }
    actor->f1C = (u32)actor->pos.x << 0x10;
    actor->f20 = (u32)actor->pos.y << 0x10;
    actor->f24 = (u32)actor->pos.z << 0x10;
}

/* The part of the second record the function reads (PS1-layout): a flag halfword at 0x14, a halfword with a 3-bit field at 0x16, a timer
 * halfword at 0x18, a base halfword at 0x1C, three byte counters at 0x13C..0x13E, a flag byte at 0x140 and a word at 0x144. */
typedef struct {
    u8 pad0[0x14];
    u16 phase_flags;        /* 0x14 */
    u16 random_bits;        /* 0x16 */
    s16 step_ticks;        /* 0x18 */
    u16 pad1A;
    u16 base_y;        /* 0x1C */
    u8 pad1E[0x11E];
    u8 mode_7_count;        /* 0x13C */
    u8 mode_8_count;        /* 0x13D */
    u8 mode_9_count;        /* 0x13E */
    u8 pad13F;
    u8 pending_messages;        /* 0x140 */
    u8 pad141[3];
    s32 spawn_count;       /* 0x144 */
} StgCounters;
PS1_LAYOUT(StgCounters, 0x148);
void St17_choose_effect_cycle_flags(StgRec *actor, StgCounters *counters);
void St17_spawn_kind_07_at_selected_point(StgRec *obj, StgRec *source, s32 index);
void St17_spawn_kind_07_effect_in_row_slot(StgRec *obj, StgRec *source, s32 index);

extern s16 D_800BBCF8[];

/* Bobs the actor over a 0xC0-tick cycle and advances its counters.
 * Selects one of three effects at six fixed ticks within each cycle. */
void St17_step_timed_effect_bob(StgRec *actor, StgSubTail *sub) {
    StgCounters *ramp = (StgCounters *)sub; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the counter record */
    s32 effect_index = -1;
    s32 height;
    s32 flags;

    if (actor->state == 0) {
        ramp->spawn_count = 0;
        if (actor->f09 == 7) {
            ramp->mode_7_count += 1;
        } else {
            ramp->mode_8_count += 1;
        }
        ramp->base_y = actor->pos.y;
        ramp->step_ticks = 0;
        flags = ramp->phase_flags;
        if (flags & 0x40) {
            ramp->phase_flags = flags | 1;
            return;
        }
        actor->state += 1;
    }
    if (ramp->step_ticks < 0xC0) {
        switch (ramp->step_ticks) {
        case 0x74:
        case 0x14:
            effect_index = 0;
            break;
        case 0x88:
        case 0x28:
            effect_index = 1;
            break;
        case 0x3C:
        case 0x9C:
            effect_index = 2;
            break;
        }
        ramp->step_ticks = ramp->step_ticks + 1;
    } else {
        ramp->step_ticks = 0;
        St17_choose_effect_cycle_flags(actor, ramp);
    }
    if (effect_index != -1) {
        St17_spawn_kind_07_at_selected_point(actor, (StgRec *)ramp, effect_index);
    }
    if (ramp->step_ticks == 0xC0) {
        if (!(ramp->pending_messages & 4) && (ramp->spawn_count != 0)) {
            ramp->pending_messages |= 4;
        }
    }
    if ((ramp->phase_flags & 0x40) && !(ramp->step_ticks & 0x3F)) {
        ramp->step_ticks = 0;
        ramp->phase_flags |= 1;
    }
    height = ramp->base_y + (D_800BBCF8[ramp->step_ticks & 0x3F] * 0x400 >> 16); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
    actor->pos.y = height;
    actor->f20 = (u32)height << 0x10;
}

/* Sibling of St17_step_timed_effect_bob on the same counter record, a 0xC0-step ramp: at state 0 saves pos.y in +0x1C, clears +0x18 and bumps
 * the byte +0x13E (mask 0x40 of +0x14 set: ORs 1 into it and returns). Then +0x18 counts up; below 0xC0 each multiple of 24
 * calls St17_spawn_kind_07_effect_in_row_slot with its index, at 0x100 it restarts and calls St17_choose_effect_cycle_flags. pos.y = +0x1C + a table wave. */
/* Bobs the actor through a 0x100-tick cycle and selects effects every 24 ticks below 0xC0.
 * Resets the cycle and calls the counter-update helper at 0x100. */
void St17_step_effect_bob_in_24_tick_intervals(StgRec *actor, StgSubTail *sub) {
    StgCounters *counters = (StgCounters *)sub; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the counter record */
    s32 selection = -1;
    s32 height;
    s32 flags;
    u16 base_y; /* narrow: the stores to +0x18 and +0x1C come after the loads of +0x16 and +0x14; widening it to u32 or s32 changes 1 line */

    if (actor->state == 0) {
        /* Carry Q2 (2026-11-11): obj and ctr may alias; read obj->pos.y before
         * ctr->f13E changes. No temp-free store order matches (ctstudy1 S2). */
        base_y = actor->pos.y;
        counters->mode_9_count += 1;
        flags = counters->phase_flags;
        counters->step_ticks = 0;
        counters->base_y = base_y;
        if (flags & 0x40) {
            counters->phase_flags = flags | 1;
            return;
        }
        actor->state += 1;
    }
    if (counters->step_ticks < 0x100) {
        if (counters->step_ticks < 0xC0 && counters->step_ticks % 24 == 0) {
            selection = counters->step_ticks / 24;
        }
        counters->step_ticks = counters->step_ticks + 1;
    } else {
        counters->step_ticks = 0;
        St17_choose_effect_cycle_flags(actor, counters);
    }
    if (selection != -1) {
        St17_spawn_kind_07_effect_in_row_slot(actor, (StgRec *)counters, selection);
    }
    if ((counters->phase_flags & 0x40) && !(counters->step_ticks & 0x3F)) {
        counters->step_ticks = 0;
        counters->phase_flags |= 1;
    }
    height = counters->base_y + (D_800BBCF8[counters->step_ticks & 0x3F] * 0x400 >> 16); /* matching form: as in St17_step_timed_effect_bob (lh, sra 6) */
    actor->pos.y = height;
    actor->f20 = (u32)height << 0x10;
}

/* The effect-owner record: the two effect records it spawned (by address, at +4 and +8) and the sway counters (PS1-layout, 0x144 bytes viewed). */
typedef struct {
    u8 pad0[0x4];
    u32 first_effect_addr;        /* 0x04, address of a StgRec */
    u32 second_effect_addr;        /* 0x08, address of a StgRec */
    u8 padC[0x8];
    u16 phase_flags;        /* 0x14 */
    u8 pad16[0x2];
    s16 step_ticks;        /* 0x18 */
    u16 bob_phase;        /* 0x1A */
    s16 base_y;        /* 0x1C */
    u8 pad1E[0x122];
    u8 pending_messages;        /* 0x140 */
    u8 pad141[0x3];
} StgFxHold;
void St17_step_linked_effect_approach(StgRec *actor, StgFxHold *owner);

extern u16 St17_mirrored_effect_offsets[3]; /* the three offsets 0x8011BEC8/CA/CC as one table: three scalar externs let cc1 hoist the loads above the pos stores (12 lines differ, 8 bytes shorter) */

/* The two effect records a caller keeps by address at +4 and +8 (PS1-layout, 0xC bytes viewed). */
typedef struct {
    u8 pad0[0x4];
    u32 first_effect_addr;
    u32 second_effect_addr;
} StgFxPair;
void St17_spawn_mirrored_linked_effects(StgRec *actor, StgFxPair *pair);

void Pool_defer_class60_free(u8 *);

/* Waits for either linked effect to start, then releases the pair and waits 0x5A ticks.
 * Bobs the actor and any live links together using D_800BBCF8. */
void St17_step_bobbing_linked_effects(StgRec *actor, StgSubTail *sub) {
    StgFxHold *owner = (StgFxHold *)sub; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the effect owner */
    StgRec *effect;
    StgRec *first_active;
    StgRec *second_active;
    StgRec *first_effect;
    StgRec *second_effect;
    s32 height;

    switch (actor->state) {
    case 0:
        owner->step_ticks = 0;
        owner->bob_phase = 0;
        actor->accel_y = 0;
        actor->f50 = 0;
        actor->state += 1;
        /* fallthrough */
    case 1:
        St17_step_linked_effect_approach(actor, owner);
        break;
    case 2:
        owner->pending_messages |= 0x40;
        St17_spawn_mirrored_linked_effects(actor, (StgFxPair *)owner);
        actor->state = actor->state + 1;
        break;
    case 3:
        first_active = PS1_P(StgRec, owner->first_effect_addr);
        if ((first_active != NULL && first_active->f0C != 0) || ((second_active = PS1_P(StgRec, owner->second_effect_addr)) != NULL && second_active->f0C != 0)) {
            owner->step_ticks = 0;
            actor->state = actor->state + 1;
        }
        break;
    case 4:
        if (owner->step_ticks < 0x5A) {
            if (owner->step_ticks == 0) {
                first_effect = PS1_P(StgRec, owner->first_effect_addr);
                if (first_effect != NULL) {
                    first_effect->f0C = first_effect->f0C | 0x80;
                    owner->first_effect_addr = 0;
                }
                second_effect = PS1_P(StgRec, owner->second_effect_addr);
                if (second_effect != NULL) {
                    second_effect->f0C = second_effect->f0C | 0x80;
                    owner->second_effect_addr = 0;
                }
            }
            owner->step_ticks = owner->step_ticks + 1;
        } else {
            actor->state = 2;
        }
        break;
    }
    if (actor->state >= 2) {
        /* This callback reads the stored height as unsigned (lhu). */
        height = (u16)owner->base_y + (D_800BBCF8[owner->bob_phase & 0x3F] * 0x400 >> 16); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        actor->pos.y = height;
        actor->f20 = (u32)height << 16;
        effect = PS1_P(StgRec, owner->first_effect_addr);
        if (effect != NULL) {
            effect->pos.y = actor->pos.y + St17_mirrored_effect_offsets[1]; /* pos.y is reread, not cached in a local: caching it changes 11 lines and shrinks the function from 636 to 628 bytes */
        }
        effect = PS1_P(StgRec, owner->second_effect_addr);
        if (effect != NULL) {
            effect->pos.y = actor->pos.y + St17_mirrored_effect_offsets[1]; /* pos.y is reread, as above */
        }
        owner->bob_phase = owner->bob_phase + 1;
        if ((owner->phase_flags & 0x100) && (owner->bob_phase & 0x3F) == 0) {
            effect = PS1_P(StgRec, owner->first_effect_addr);
            if (effect != NULL) {
                Pool_defer_class60_free((u8 *)effect);
            }
            effect = PS1_P(StgRec, owner->second_effect_addr);
            if (effect != NULL) {
                Pool_defer_class60_free((u8 *)effect);
            }
            owner->phase_flags = owner->phase_flags | 1;
        }
    }
}

/* The per-frame countdown of the twelve slots of the point buffer: the slot's link word (low 24 bits: the amount, bits 0x18000000: armed) takes its
 * timer down, and a timer that runs out clears the slot, sets a flag bit in the record at +0xC/+0x10 and starts the effect for the point. */
/* The per-frame countdown of the twelve slots of the point buffer: the slot's link word (low 24 bits: the amount, bits 0x18000000: armed) takes its
 * timer down, and a timer that runs out clears the slot, sets a flag bit in the record at +0xC/+0x10 and starts the effect for the point. */
/* Subtract armed link amounts from the point timers.
 * Slots 0 and 10, and 1 and 11, share timers and are applied together.
 * On expiry, clear the point slot, flag its linked record and emit the point effect. */
void St17_step_point_timers(ObjHdr *header, s32 *buffer) {
    /* the record and the buffer as locals cast from the parameters (the handler form): with typed parameters the allocator swaps obj and pt (16 lines) */
    StgRec *actor = (StgRec *)header;
    StgPoints *points = (StgPoints *)buffer;
    StgPos *point;
    s16 slot; /* stays s16: the asm sign-extends the index after the increment (sll/sra 16 before the loop comparison at 0x8010DF18/0x8010DF1C); an s32 index also changes 116 lines and shrinks the function from 1108 to 1080 bytes */
    s32 amount_for_0; /* the amount of slots 0 and 10, 1 and 11, 9: three pending decrements, applied after the loop */
    s32 amount_for_1;
    s32 amount_for_9;
    u32 link;
    u32 amount;
    StgFx *linked_record;
    u8 flags; /* stays u8: an s32 or u32 copy changes 10 lines and shrinks the function from 1108 to 1100 bytes */

    point = points->pts;
    slot = 0;
    amount_for_9 = 0;
    amount_for_0 = 0;
    amount_for_1 = 0;
    do {
        link = points->links[slot].f0;
        amount = link & 0x00FFFFFF; /* the 24-bit amount, not an OT address: written 0x00FFFFFF for the pc-check otmask lint */
        if (amount != 0) {
            point = &points->pts[slot];
            if (points->point_state[slot] == 0xFF && (link & 0x18000000)) {
                switch (slot) {
                case 9:
                    amount_for_9 = amount;
                    break;
                case 0:
                case 10:
                    amount_for_0 = amount;
                    break;
                case 1:
                case 11:
                    amount_for_1 = amount;
                    break;
                default:
                    points->point_life[slot] -= amount;
                    if ((s16)points->point_life[slot] <= 0) {
                        points->point_life[slot] = 0;
                        points->point_state[slot] = 0;
                        switch (slot) {
                        case 2:
                            linked_record = PS1_P(StgFx, (u32)points->effect_handle);
                            linked_record->f0C |= 1;
                            break;
                        /* NEEDED (formlint): reread `points->row_handle` x6 cached in a new local gives 86 differing lines, size 1108 -> 1104 B */
                        case 3:
                            linked_record = PS1_P(StgFx, points->row_handle);
                            linked_record->f0C |= 1;
                            break;
                        case 4:
                            linked_record = PS1_P(StgFx, points->row_handle);
                            linked_record->f0C |= 2;
                            break;
                        case 5:
                            linked_record = PS1_P(StgFx, points->row_handle);
                            linked_record->f0C |= 4;
                            break;
                        case 6:
                            linked_record = PS1_P(StgFx, points->row_handle);
                            linked_record->f0D |= 1;
                            break;
                        case 7:
                            linked_record = PS1_P(StgFx, points->row_handle);
                            linked_record->f0D |= 2;
                            break;
                        case 8:
                            linked_record = PS1_P(StgFx, points->row_handle);
                            linked_record->f0D |= 4;
                            break;
                        }
                    }
                    Sound_queue_command_at(0xA0, point);
                    St17_set_point_brightness(actor, (u8 *)points, slot, 0x7FFF);
                    break;
                }
            } else {
                Sound_queue_command_at(0x9B, point);
            }
        }
        slot++;
    } while (slot < 0xC);
    if (amount_for_0 != 0) {
        points->point_life[0] -= amount_for_0;
        if ((s16)points->point_life[0] <= 0) {
            linked_record = PS1_P(StgFx, (u32)points->effect_handle);
            points->point_life[0] = 0;
            points->point_state[10] = 0;
            points->point_state[0] = 0;
            linked_record->f0C |= 2;
        }
        points->point_life[10] = points->point_life[0];
        Sound_queue_command_at(0xA0, &points->pts[10]);
        St17_set_point_brightness(actor, (u8 *)points, 0, 0x7FFF);
    }
    if (amount_for_1 != 0) {
        points->point_life[1] -= amount_for_1;
        if ((s16)points->point_life[1] <= 0) {
            linked_record = PS1_P(StgFx, (u32)points->effect_handle);
            points->point_life[1] = 0;
            points->point_state[11] = 0;
            points->point_state[1] = 0;
            linked_record->f0C |= 4;
        }
        points->point_life[11] = points->point_life[1];
        Sound_queue_command_at(0xA0, &points->pts[11]);
        St17_set_point_brightness(actor, (u8 *)points, 1, 0x7FFF);
    }
    if (amount_for_9 != 0) {
        if (points->phase_flags & 0x80) {
            points->point_life[9] -= amount_for_9;
            if ((s16)points->point_life[9] <= 0) {
                points->point_life[9] = 0;
                points->point_state[9] = 0;
                points->handled_messages |= 0x70;
                points->phase_flags |= 0x100;
            }
            St17_set_point_brightness(actor, (u8 *)points, 9, 0x7FFF);
            Sound_queue_command_at(0xA0, &points->pts[9]);
        } else {
            Sound_queue_command_at(0x9B, point);
        }
    }
    actor->fB2 = actor->f6E;
    actor->f6E = points->point_life[2] + (points->point_life[1] + (points->point_life[9] + points->point_life[0]));
    flags = points->handled_messages;
    if ((flags & 1) && !(flags & 2) && actor->fB2 != actor->f6E) {
        points->pending_messages |= 2;
        points->handled_messages |= 4;
    }
    if (!(points->phase_flags & 0x40) && (*(u32 *)((u8 *)points + 0x130) & 0x00FFFFFF) == 0x10101) { /* PS1-layout: the flags 0x130..0x132 as one word; 0x00FFFFFF for the otmask lint */
        points->handled_messages |= 0xF;
        points->phase_flags |= 0x40;
    }
}

/* StgRec seen as 4-byte slots from +0xF8 (PS1-layout): byte 3 of slot i + 1 is the flag of point i. */
typedef struct {
    u8 pad0[0xF8];
    s8 slot[11][4];
} StgRecF8;
PS1_LAYOUT(StgRecF8, 0x124);

/* Loops point_index over 0 to 9. When f130[point_index] is 0 it allocates an entry with Pool_take_small_effect and, if that is
 * non-NULL, sets its kind to 1 and byte +4 to 0, then switches on point_index (2, 0, 1 and 9 set f2 = 0x14,
 * f3 = 1, 2, 3 and 4 respectively, f0E = 0 and the word at +0x44 to the address of points->pts[point_index]; any
 * other point_index sets kind = 5, f2 = 0x80, f3 = 0x41, copies points->pts[point_index] to f38, sets f0D = 1, sets slot[point_index +
 * 1][3] of the record to -1 and calls Sound_queue_command_at(0xA1, &points->pts[point_index])); f130[point_index] = 1 is set whether or
 * not the allocation succeeded. Else when f130[point_index] is 1 and point_index is 0, 1 or 2 it counts active_count. After the
 * loop, when active_count == 3 and mask 0x10 of f141 is clear it ORs f140 with 0x10, else when active_count == 1 and mask
 * 0x08 of f141 is clear it ORs f140 with 8. Then, when f142 has mask 0x01, each f130[point_index] for point_index = 3
 * to 8 that is not 0xFF is incremented; when it reaches 0xFF it sets slot[point_index + 1][3] of the record
 * to 0, copies the halfword at +0xB8 + point_index * 2 to +0xA0 + point_index * 2 and clears one mask in byte 0xC (point_index =
 * 3, 4, 5: ~1, ~2, ~4) or byte 0xD (point_index = 6, 7, 8: ~1, ~2, ~4) of the record whose address is the
 * word at +0x10. */
/* Update records spawned at the ten attachment points before state dispatch.
 * Track the primary spawns for the parent's flags and clear expired
 * secondary spawns from the linked slots. */
void Stg_update_attachment_spawns(StgRec *actor, StgPoints *points) {
    StgFx *spawn;
    s16 point_index; /* stays s16: the asm sign-extends it after each increment (sll/sra 16 at 0x8010E30C/0x8010E310 and 0x8010E4D0/0x8010E4D4); an s32 index also changes 114 lines and shrinks the function from 944 to 860 bytes */
    s16 active_count; /* stays s16: the asm sign-extends the count after its increment (sll/sra 16 at 0x8010E320/0x8010E324); an s32 count also changes 22 lines (944 -> 928 bytes) */

    active_count = 0;
    for (point_index = 0; point_index < 10; point_index++) {
        if (points->point_state[point_index] == 0) {
            spawn = (StgFx *)Pool_take_small_effect();
            if (spawn != NULL) {
                spawn->flag = 1;
                *((u8 *)spawn + 4) = 0; /* PS1-layout: StgFx pad4 */
                /* the cases in the asm's order (2, 0, 1, 9) and their f2/f3 stores in its order */
                switch (point_index) {
                case 2:
                    spawn->kind = 0x14;
                    spawn->f3 = 1;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[2]); /* PS1-layout: StgFx pad44 */
                    break;
                case 0:
                    spawn->kind = 0x14;
                    spawn->f3 = 2;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[0]); /* PS1-layout: StgFx pad44 */
                    break;
                case 1:
                    spawn->f3 = 3;
                    spawn->kind = 0x14;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[1]); /* PS1-layout: StgFx pad44 */
                    break;
                case 9:
                    spawn->f3 = 4;
                    spawn->kind = 0x14;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[9]); /* PS1-layout: StgFx pad44 */
                    break;
                default:
                    spawn->flag = 5;
                    spawn->kind = 0x80;
                    spawn->f3 = 0x41;
                    spawn->pos = points->pts[point_index];
                    spawn->f0D = 1;
                    ((StgRecF8 *)actor)->slot[point_index + 1][3] = -1;
                    Sound_queue_command_at(0xA1, &points->pts[point_index]);
                    break;
                }
            }
            points->point_state[point_index] = 1;
        } else if (points->point_state[point_index] == 1) {
            if (point_index == 2 || point_index == 0 || point_index == 1) {
                active_count++;
            }
        }
    }
    /* f141 is read in each test: one cached read changes 20 lines (944 -> 928 bytes) */
    if (active_count == 3 && !(points->handled_messages & 0x10)) {
        points->pending_messages |= 0x10;
    } else if (active_count == 1 && !(points->handled_messages & 8)) {
        points->pending_messages |= 8;
    }
    if (points->frame_count & 1) {
        /* a while loop with the increment at the end of the body (the form the original has) */
        point_index = 3;
        while (point_index < 9) {
            if (points->point_state[point_index] != 0xFF) {
                points->point_state[point_index]++;
                if (points->point_state[point_index] == 0xFF) {
                    ((StgRecF8 *)actor)->slot[point_index + 1][3] = 0;
                    points->point_life[point_index] = points->initial_point_life[point_index];
                    /* the flag bytes are s8: through u8 the masks narrow to andi 0xFE/0xFD/0xFB instead of the hoisted -2/-3/-5 */
                    switch (point_index) {
                    case 3:
                        /* NEEDED (formlint): reread `points->row_handle` x6 cached in a new local gives 89 differing lines, size 944 -> 912 B */
                        PS1_P(StgRec, points->row_handle)->f0C &= ~1;
                        break;
                    case 4:
                        PS1_P(StgRec, points->row_handle)->f0C &= ~2;
                        break;
                    case 5:
                        PS1_P(StgRec, points->row_handle)->f0C &= ~4;
                        break;
                    case 6:
                        PS1_P(StgRec, points->row_handle)->f0D &= ~1;
                        break;
                    case 7:
                        PS1_P(StgRec, points->row_handle)->f0D &= ~2;
                        break;
                    case 8:
                        PS1_P(StgRec, points->row_handle)->f0D &= ~4;
                        break;
                    }
                }
            }
            point_index++;
        }
    }
}

void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);


/* Rebuilds 16 world positions from actor-relative offsets and registers
 * the first 12 as near points. Queues the actor kind-1 check after the links. */
void St17_refresh_actor_point_positions_and_links(StgRec *actor, StgPoints *points) {
    s16 point; /* narrow: the asm re-extends the counter with an sll/sra pair by 0x10 on each use */

    for (point = 0; point < 0x10; point++) {
        StgPos *position = &points->pts[point];

        position->x = St17_actor_point_offsets[point].x + actor->pos.x;
        position->y = St17_actor_point_offsets[point].y + actor->pos.y;
        position->z = St17_actor_point_offsets[point].z + actor->pos.z;
        if (point < 0xC) {
            points->links[point].f0 = 0;
        }
    }
    for (point = 0; point < 0xC; point++) {
        Nearobj_append_single((u8 *)&points->pts[point], St17_actor_point_offsets[point].w, 0, 0x8000, actor->f01, (u8 *)&points->links[point], 0x04880000, 0, 0x80);
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}

void Cd_enqueue_2(s32, s32, s32);
void Moji_stop_slot(s32);
extern u32 D_80098A58;
extern s8 St17_point_message_ids[];

/* Finds the first requested point whose message has not started.
 * Starts its slot-4 entry when the window is clear, then waits
 * for the window to finish before scanning again. */
void St17_step_pending_point_messages(StgRec *controller, StgPoints *points) {
    switch (controller->f0B) {
    case 0:
        if (points->handled_messages == 0x7F) {
            controller->f0B = 3;
            return;
        }
        for (points->message_index = 0; points->message_index < 7; points->message_index++) {
            if (((points->pending_messages >> points->message_index) & 1) && !((points->handled_messages >> points->message_index) & 1)) {
                controller->f0B = 1;
                return;
            }
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            Moji_start_stage_message(4, St17_point_message_ids[points->message_index]);
            points->handled_messages |= 1U << points->message_index;
            controller->f0B = 2;
        } else if ((points->handled_messages >> points->message_index) & 1) {
            Moji_stop_slot(4);
            Cd_enqueue_2(0, 1, 0);
            controller->f0B = 0;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            controller->f0B = 0;
        }
        break;
    }
}

/* Steps the halfword counter at +0x18 of sub_words. While it is below 0x1BC (signed), a switch on it sets
 * f50, f4C, f4E (0 gives f50 = 1; 0xAC gives f4C = 1 when f09 is 2, else -1; 0xBC gives f4C = 0;
 * 0x120 gives f4E = f50 = -1; 0x130 gives f4E = 0 and then, like 0x10, f50 = 0; 0x1AC gives f4C = -1
 * when f09 is 2, else 1, and f4E = 1) and the counter is incremented. From 0x1BC on it is set to 0,
 * the halfword at +0x14 is ORed with 5 and f4C, f4E, f50 are zeroed. */
void St17_step_path_2_4_acceleration(StgRec *obj, s32 *sub_words) {
    s32 t = ((StgSubWords *)sub_words)->step;
    s32 v;

    if (t < 0x1BC) {
        switch (t) {
        case 0x0:
            obj->f50 = 1;
            break;
        case 0xAC:
            v = -1;
            /* NEEDED (formlint plain variants): reread obj->f09 x2 cached in a new local of the
             * field's own type: 25 differing lines, size 300 -> 296 B.
             */
            if (obj->f09 == 2) {
                v = 1;
            }
            obj->accel_x = v;
            break;
        case 0xBC:
            obj->accel_x = 0;
            break;
        case 0x120:
            obj->accel_y = -1;
            obj->f50 = -1;
            break;
        case 0x130:
            obj->accel_y = 0;
            /* fallthrough */
        case 0x10:
            obj->f50 = 0;
            break;
        case 0x1AC:
            v = 1;
            if (obj->f09 == 2) {
                v = -1;
            }
            obj->accel_x = v;
            obj->accel_y = 1;
            break;
        }
        ((StgSubWords *)sub_words)->step = (u16)((StgSubWords *)sub_words)->step + 1;
        return;
    }
    ((StgSubWords *)sub_words)->step = 0;
    ((StgSubWords *)sub_words)->flags = ((StgSubWords *)sub_words)->flags | 5;
    obj->accel_x = 0;
    obj->accel_y = 0;
    obj->f50 = 0;
}

/* Changes acceleration at the scheduled ticks for the outer motion paths.
 * Clears the acceleration and requests a position reset at tick 0x1BC. */
void St17_step_outer_path_acceleration(StgRec *actor, StgSubTail *motion) {
    s32 tick = motion->f18;

    if (tick < 0x1BC) {
        switch (tick) {
        case 0:
            /* NEEDED (formlint plain variants): reread actor->f09 x2 cached in a new local of the
             * field's own type: 36 differing lines, size 308 -> 312 B.
             */
            actor->accel_x = actor->f09 == 6 ? 1 : -1;
            actor->accel_y = 1;
            break;
        case 0x10:
            actor->accel_x = 0;
            actor->accel_y = 0;
            break;
        case 0x8C:
            actor->accel_y = -1;
            actor->f50 = -1;
            break;
        case 0x9C:
            actor->accel_y = 0;
            actor->f50 = 0;
            break;
        case 0x100:
            actor->accel_x = actor->f09 == 6 ? -1 : 1;
            break;
        case 0x110:
            actor->accel_x = 0;
            break;
        case 0x1AC:
            actor->f50 = 1;
            break;
        }
        motion->f18 = (u16)motion->f18 + 1;
        return;
    }
    motion->f18 = 0;
    motion->f14 = (u16)motion->f14 | 5;
    actor->accel_x = 0;
    actor->accel_y = 0;
    actor->f50 = 0;
}

/* Steps the actor's Y and Z accelerations at fixed ticks. At tick 0xB0
 * snaps to the bobbing position, clears the accelerations and advances. */
void St17_step_linked_effect_approach(StgRec *actor, StgFxHold *owner) {
    s32 tick = owner->step_ticks;

    if (tick < 0xB0) {
        switch (tick) {
        case 0x0:
            owner->pending_messages |= 0x20;
            actor->accel_y = 1;
            actor->f50 = 1;
            break;
        case 0x10:
            actor->accel_y = 0;
            actor->f50 = 0;
            break;
        case 0x30:
            actor->f50 = 0;
            break;
        case 0x20:
            actor->f50 = -1;
            break;
        case 0xA0:
            actor->accel_y = -1;
            break;
        }
        owner->step_ticks = owner->step_ticks + 1;
    } else {
        owner->step_ticks = 0;
        owner->phase_flags |= 0x84;
        actor->accel_y = 0;
        actor->f50 = 0;
        actor->state = actor->state + 1;
    }
    /* NEEDED (formlint plain variants): reread actor->vel_y x2 cached in a new local of the field's own
     * type: 9 differing lines, size 360 -> 356 B.
     */
    actor->vel_y = actor->vel_y + actor->accel_y;
    /* NEEDED (formlint plain variants): reread actor->vel_z x2 cached in a new local of the field's own
     * type: 15 differing lines, size 360 -> 356 B.
     */
    actor->vel_z = actor->vel_z + actor->f50;
    actor->pos.y = actor->pos.y + actor->vel_y;
    actor->pos.z = actor->pos.z + actor->vel_z;
    if (owner->phase_flags & 4) {
        actor->pos.x = 0;
        owner->base_y = -0x200;
        actor->pos.y = -0x200;
        actor->pos.z = 0x1A00;
        owner->phase_flags &= ~4;
    }
    actor->f20 = (u32)actor->pos.y << 0x10;
    actor->f24 = (u32)actor->pos.z << 0x10;
}

/* With kind = (s16)kind_value, sets the pad halfword of the 12 vectors at record offset 0x180. Kind 0xC
 * loops i over 0 to 11: when f6E > 0 and 0 < i < 4 and the halfword at sub_bytes + 0x9E + i * 2 is <= 0,
 * the pad is b + 0x4210 for b = sub_bytes[0x1F] below 0x10, else 0x422F - b; every other pad is set to
 * brightness. Kind 9 sets all twelve pads to brightness. Any other kind sets only the pad of vectors[kind + 1]
 * to brightness. */
void St17_set_point_brightness(StgRec *obj, u8 *sub_bytes, s32 kind_value, s32 brightness) {
    s16 kind = kind_value; /* narrow: the asm sign-extends the parameter once (widening it changes 6 lines and shrinks the function from 276 to 268 bytes) */
    s16 i; /* narrow: the asm re-extends the loop counter each pass (widening it changes 51 lines and shrinks the function from 276 to 216 bytes) */
    s32 b;

    if (kind == 0xC) {
        for (i = 0; i < 0xC; i++) {
            if ((obj->f6E > 0) && (i < 4)) {
                if (i > 0) {
                    /* the original forms this address as (sub_bytes + 0x9E) - (-(i * 2)): the plain sum puts the operands of the addu the other way round */
                    if (*(s16 *)((sub_bytes + 0x9E) - (-(i * 2))) <= 0) { /* PS1-layout */
                        b = ((StgPoints *)sub_bytes)->brightness_phase;
                        if (b < 0x10U) {
                            ((StgBrightness12 *)obj)->vectors[i].pad = b + 0x4210;
                        } else {
                            ((StgBrightness12 *)obj)->vectors[i].pad = 0x422F - b;
                        }
                        continue;
                    }
                    /* the same store sits in both arms: one shared store compiles differently (index kept in a register) */
                    ((StgBrightness12 *)obj)->vectors[i].pad = brightness;
                    continue;
                }
            }
            ((StgBrightness12 *)obj)->vectors[i].pad = brightness;
        }
    } else if (kind == 9) {
        for (i = 0; i < 0xC; i++) {
            ((StgBrightness12 *)obj)->vectors[i].pad = brightness;
        }
    } else {
        ((StgBrightness12 *)obj)->vectors[kind + 1].pad = brightness;
    }
}

/* At a bob cycle wrap, chooses a flag pair from the current mode,
 * the counters of the other two modes and the selection bits. */
void St17_choose_effect_cycle_flags(StgRec *actor, StgCounters *counters) {
    /* the counter comparisons are written as "a <= b" (the not-less arm first): that is the load and branch order of the original */
    s32 mode = actor->f09;
    s32 selection_bits = (counters->random_bits >> 5) & 7;

    switch (mode) {
    case 7:
        /* NEEDED (formlint plain variants): reread counters->f13D x2 cached in a new local of the
         * field's own type: 14 differing lines, size 312 -> 308 B. reread counters->f13E x2 cached
         * in a new local of the field's own type: 12 differing lines, size 312 -> 308 B.
         */
        if (counters->mode_8_count <= counters->mode_9_count) {
            if (selection_bits == 0) {
                counters->phase_flags |= 0x21;
            } else {
                counters->phase_flags |= 0x11;
            }
        } else {
            if (selection_bits != 0) {
                counters->phase_flags |= 0x21;
            } else {
                counters->phase_flags |= 0x11;
            }
        }
        break;
    case 8:
        /* NEEDED (formlint plain variants): reread counters->f13C x2 cached in a new local of the
         * field's own type: 17 differing lines, size 312 -> 308 B.
         */
        if (counters->mode_7_count <= counters->mode_9_count) {
            if (selection_bits == 0) {
                counters->phase_flags |= 0x21;
            } else {
                counters->phase_flags |= 9;
            }
        } else {
            if (selection_bits == 0) {
                counters->phase_flags |= 9;
            } else {
                counters->phase_flags |= 0x21;
            }
        }
        break;
    case 9:
        if (counters->mode_7_count <= counters->mode_8_count) {
            if (selection_bits != 0) {
                counters->phase_flags |= 9;
            } else {
                counters->phase_flags |= 0x11;
            }
        } else {
            if (selection_bits == 0) {
                counters->phase_flags |= 9;
            } else {
                counters->phase_flags |= 0x11;
            }
        }
        break;
    }
}

/* With idx = index + 3 when f09 is 8, else index + 6, does nothing unless the byte at source + 0x130 +
 * idx is 0xFF. Then allocates o with Pool_take_class60_actor and, if non-NULL, sets o f00 = 1, f02 = 7, f04 =
 * 0, f03 = source pos.y & 1, f0C = 0 when f09 is 8 else 1, f0E = 1, f0D = ((s16)pos.y >> 4) % 3, f0F
 * = the byte at source + 0x1E, pos = the StgPos at source + 0x20 + idx * 8, and f1C, f20, f24 = pos x,
 * y, z << 16. It allocates an entry with Pool_take_small_effect and, if non-NULL, sets kind = 1, f2 = 0x14,
 * byte +4 = 0, f3 = 0 and f1C, f1E, f20 = o pos x, y, z; then it calls Sound_queue_command_at(0x1A2,
 * &o->pos) and adds 1 to the word at source + 0x144 (these two run whenever o was allocated). */
void St17_spawn_kind_07_at_selected_point(StgRec *obj, StgRec *source, s32 index) {
    s32 idx;
    s32 t;
    StgRec *o;
    StgFx *fx;

    if (obj->f09 == 8) {
        idx = index + 3;
    } else {
        idx = index + 6;
    }
    if (((StgPoints *)source)->point_state[idx] == 0xFF) {
        o = (StgRec *)Pool_take_class60_actor();
        if (o != NULL) {
            o->f00 = 1;
            o->f02 = 7;
            o->f04 = 0;
            /* NEEDED (formlint plain variants): reread source->pos.y x2 cached in a new local of
             * the field's own type: 22 differing lines, size 444 -> 440 B.
             */
            o->f03 = source->pos.y & 1;
            if (obj->f09 == 8) {
                o->f0C = 0;
            } else {
                o->f0C = 1;
            }
            t = (s16)source->pos.y >> 4;
            o->f0E = 1;
            o->f0D = t % 3;
            o->f0F = ((StgPoints *)source)->near_value_base;
            o->pos = ((StgPoints *)source)->pts[idx];
            o->f1C = (u32)o->pos.x << 0x10;
            o->f20 = (u32)o->pos.y << 0x10;
            o->f24 = (u32)o->pos.z << 0x10;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0x14;
                *((u8 *)fx + 4) = 0; /* PS1-layout: StgFx pad4 */
                fx->f3 = 0;
                fx->f1C = o->pos.x;
                fx->f1E = o->pos.y;
                fx->f20 = o->pos.z;
            }
            Sound_queue_command_at(0x1A2, &o->pos);
            ((StgPointsExt *)source)->spawn_count += 1;
        }
    }
}

extern u8 D_800B5558[];
extern u16 St17_kind_07_spawn_offset_x;
extern u16 St17_kind_07_spawn_offset_y;
extern u16 St17_kind_07_spawn_offset_z;

/* Allocates o with Pool_take_class60_actor and, if non-NULL, sets f00 = 1, f02 = 7, f03 = 2, f0C = index, f0D
 * = ((u16)source pos.y >> 2) & 1, f0E = 1, f0F = the byte at source + 0x1E, fCC = the address of
 * D_800B5558, pos.x = obj pos.x + St17_kind_07_spawn_offset_x + (s16)(index % 4) * 0xC8, pos.y = obj pos.y +
 * St17_kind_07_spawn_offset_y, pos.z = obj pos.z + St17_kind_07_spawn_offset_z, and calls Sound_queue_command_at(0x1A1, &o->pos). */
void St17_spawn_kind_07_effect_in_row_slot(StgRec *obj, StgRec *source, s32 index) {
    StgRec *o = (StgRec *)Pool_take_class60_actor();

    if (o != NULL) {
        o->f00 = 1;
        o->f02 = 7;
        o->f03 = 2;
        o->f0C = index;
        o->f0D = ((u16)source->pos.y >> 2) & 1;
        o->f0E = 1;
        o->f0F = ((StgPoints *)source)->near_value_base;
        o->fCC = (s32)PS1_A(D_800B5558);
        o->pos.x = obj->pos.x + St17_kind_07_spawn_offset_x + ((s16)(index - ((index / 4) * 4)) * 0xC8);
        o->pos.y = obj->pos.y + St17_kind_07_spawn_offset_y;
        o->pos.z = obj->pos.z + St17_kind_07_spawn_offset_z;
        Sound_queue_command_at(0x1A1, &o->pos);
    }
}
PS1_LAYOUT(StgFxPair, 0xC);

/* Allocates two effects on opposite X sides of the actor. Their addresses
 * become the links used by St17_step_bobbing_linked_effects, with a zero
 * slot when allocation fails. */
void St17_spawn_mirrored_linked_effects(StgRec *actor, StgFxPair *pair) {
    StgRec *effect;

    pair->first_effect_addr = 0;
    pair->second_effect_addr = 0;
    effect = (StgRec *)Pool_take_class60_actor();
    if (effect != NULL) {
        pair->first_effect_addr = PS1_A(effect);
        effect->f00 = 1;
        effect->f02 = 2;
        effect->f04 = 0;
        effect->f03 = 0;
        effect->f0D = 0;
        effect->pos.x = actor->pos.x - St17_mirrored_effect_offsets[0];
        effect->pos.y = actor->pos.y + St17_mirrored_effect_offsets[1];
        effect->pos.z = actor->pos.z + St17_mirrored_effect_offsets[2];
        effect->f1C = (u32)(s32)effect->pos.x << 16;
        effect->f20 = (u32)(s32)effect->pos.y << 16;
        effect->f24 = (u32)(s32)effect->pos.z << 16;
    }
    effect = (StgRec *)Pool_take_class60_actor();
    if (effect != NULL) {
        pair->second_effect_addr = PS1_A(effect);
        effect->f00 = 1;
        effect->f02 = 2;
        effect->f04 = 0;
        effect->f03 = 0;
        effect->f0D = 0;
        effect->pos.x = actor->pos.x + St17_mirrored_effect_offsets[0];
        effect->pos.y = actor->pos.y + St17_mirrored_effect_offsets[1];
        effect->pos.z = actor->pos.z + St17_mirrored_effect_offsets[2];
        effect->f1C = (u32)(s32)effect->pos.x << 16;
        effect->f20 = (u32)(s32)effect->pos.y << 16;
        effect->f24 = (u32)(s32)effect->pos.z << 16;
    }
}

/* Saves pos, fix, rot into pos2, fix2, rot2. When f08 is 0 it ORs f00 with 2, calls
 * Table_lookup_entry_alt(rec, 0), sets f158 = 0x0C000C00, the word at +0x15C = 0xC00 and then f15E = 0x4210,
 * f78 = 0, calls Actor_anim_select_yaw_pose(rec, 0, 0), does f08++ and returns. Otherwise it does, when f09 is
 * 1, pos.z -= 0x18 and fix.x = pos.x << 16, and in either case then calls Actor_anim_tick_b(rec). */
void St17_init_and_step_model_negative_z(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    if (obj->f08 == 0) {
        obj->f00 |= 2;
        Table_lookup_entry_alt((u8 *)obj, (u8 *)0);
        obj->scale_xy = 0x0C000C00;
        STG_SET_SCALEZ_COLOUR(obj, 0xC00, 0);
        obj->f15E = 0x4210;
        obj->f78 = 0;
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        obj->f08 = obj->f08 + 1;
        return;
    }
    if (obj->f09 == 1) {
        m->pos.z = m->pos.z - 0x18;
        m->fix.x = (s32)((u32)(s32)m->pos.x << 0x10);
    }
    Actor_anim_tick_b(h);
}

extern u32 St17_scene_descender_states[];
void St17_transform_18_model_points(StgRec *obj, u8 *record_bytes);

/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler St17_scene_descender_states[f08] (with the block at
 * +0x400), then calls St17_transform_18_model_points for the object and that block. */
void St17_step_state_and_transform_points(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    blk = (u8 *)obj + 0x400; /* PS1-layout */
    PS1_FN(StgFn2, St17_scene_descender_states[obj->f08])(obj, (s32 *)blk);
    St17_transform_18_model_points(obj, blk);
}

/* State 0 of St17_scene_descender_states (states 1 and 2 wait for scene step 1, then descend until step 4): sets mask 0x02 of f00, scale 0xC00
 * and colour 0x4210, clears f78/f0C/f44/f48, allocates two kind effects into block[0] and block[1] (St17_alloc_kind_effect),
 * calls Actor_anim_select_yaw_pose and advances f08. */
void St17_init_scene_descender(StgRec *obj, s32 *block) {
    obj->f00 |= 2;
    Table_lookup_entry_alt((u8 *)obj, (u8 *)0);
    obj->scale_xy = 0x0C000C00;
    STG_SET_SCALEZ_COLOUR(obj, 0xC00, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    obj->f0C = 0;
    obj->vel_x = 0;
    obj->vel_z = 0;
    block[0] = St17_alloc_kind_effect(obj, 1, block + 2);
    block[1] = St17_alloc_kind_effect(obj, 1, block + 0x14);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f08++;
}

extern u8 D_800C4C51;

/* Calls Actor_anim_tick_b on the record, then f08++ when D_800C4C51 is 1. */
void St17_tick_anim_until_scene_step_1(StgRec *obj, s32 *unused_1) {
    Actor_anim_tick_b(obj);
    if (D_800C4C51 == 1) {
        obj->f08 = obj->f08 + 1;
    }
}

/* When D_800C4C51 is 1 or 3, it increments f54 and f0C if f0C < 0x78 (s8), then adds 8 to pos.y and
 * sets f20 = pos.y << 16. Otherwise, when D_800C4C51 is 4, it sets f0C = 0 and does f08++. Either
 * way it then calls Actor_anim_step_pose and Actor_pose_build_yxz on the record. */
void St17_step_descend_until_scene_step_4(StgRec *obj, s32 *unused_1) {
    s16 pos_y;

    if (D_800C4C51 == 1 || D_800C4C51 == 3) {
        if (obj->f0C < 0x78) {
            obj->rot_x = obj->rot_x + 1;
            obj->f0C = obj->f0C + 1;
        }
        pos_y = obj->pos.y + 8;
        obj->pos.y = pos_y;
        obj->f20 = (u32) pos_y << 0x10;
    } else if (D_800C4C51 == 4) {
        obj->f0C = 0;
        obj->f08 = obj->f08 + 1;
    }
    Actor_anim_step_pose(obj);
    Actor_pose_build_yxz((u8 *) obj);
}

/* Calls Actor_anim_step_pose and Actor_pose_build_yxz on the record. */
void St17_descender_tick_anim_pose_yxz(StgRec *h, s32 *unused_1) {
    u8 *record_bytes = (u8 *)h;
    Actor_anim_step_pose(record_bytes);
    Actor_pose_build_yxz(record_bytes);
}

extern StgPos32 D_801003B0;
extern u8 D_8011BEE8[];

/* Builds an identity matrix with zero translation, rotates it with RotMatrixYXZ by the SVECTOR at
 * record +0x54 and scales it by D_801003B0 with ScaleMatrix. Then for i = 0 to 0x11 it applies the
 * matrix (ApplyMatrixSV) to the SVECTOR at D_8011BEE8 + i * 8, stores the result at record_bytes + i * 8 +
 * 8 and adds the record's position (pos, +0x14) to its three halfwords. */
/* FAKEMATCH(ps1-split, edited body): the identity matrix goes in as five word stores, the last over m[2][2] and the MATRIX padding at +0x12 through PS1_SET_MATRIX_PAD_WORD on the whole MATRIX (a store into MATRIX padding, refused 2026-11-10; R1, user 2026-11-19); functest st17_St17_transform_18_model_points */
void St17_transform_18_model_points(StgRec *obj, u8 *record_bytes) {
    MATRIX matrix;
    StgPos32 scale;
    /* NEEDED (formlint plain variants): local i: s8 -> s32: 27 differing lines, size 292 -> 296 B.
     */
    s8 i; /* the asm sign-extends the counter after each step (`sll s0,s1,24` / `sra`): a byte counter */
    s32 offset;
    SVECTOR *vec;

    scale = D_801003B0;
    PS1_SET_HALF_PAIR_WORD(matrix.m[0][0], matrix.m[0][1], 0x1000);
    PS1_SET_HALF_PAIR_WORD(matrix.m[0][2], matrix.m[1][0], 0);
    PS1_SET_HALF_PAIR_WORD(matrix.m[1][1], matrix.m[1][2], 0x1000);
    PS1_SET_HALF_PAIR_WORD(matrix.m[2][0], matrix.m[2][1], 0);
    PS1_SET_MATRIX_PAD_WORD(matrix, 0x1000);
    matrix.t[0] = 0;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, &matrix);
    ScaleMatrix(&matrix, (VECTOR *)&scale);
    i = 0;
    do {
        offset = (s32)((u32)i << 0x18) >> 0x15;
        ApplyMatrixSV(&matrix, (SVECTOR *)(D_8011BEE8 + offset), (SVECTOR *)(record_bytes + (offset + 8))); /* PS1-layout */
        vec = (SVECTOR *)(record_bytes + offset); /* PS1-layout: v[1] is the vector just written */
        vec[1].vx = vec[1].vx + obj->pos.x;
        vec[1].vy = vec[1].vy + obj->pos.y;
        i = i + 1;
        vec[1].vz = vec[1].vz + obj->pos.z;
    } while (i < 0x12);
}

extern u32 St17_entry_actor_phases[];

/* Object handler of the entry actor (slot 3 of St17_pool_40_kind_12_handlers): runs its phase St17_entry_actor_phases[f09] (St17_init_actor_at_entry_position,
 * St17_step_entry_actor_*), saves pos, fix and rot into pos2, fix2 and rot2, then calls Actor_anim_step_pose and Actor_pose_build_yxz.
 * Same family (184 B) as St17_step_flyby_actor, which runs the flyby phase table St17_flyby_actor_phases. */
void St17_step_entry_actor(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, St17_entry_actor_phases[obj->f09])(obj);
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    Actor_anim_step_pose(obj);
    Actor_pose_build_yxz((u8 *)obj);
}

typedef struct {
    StgPos p[3];
} StgPos3;
PS1_LAYOUT(StgPos3, 0x18);
extern StgPos3 St17_entry_actor_positions;
extern u8 D_800C4C50;

/* Selects the initial position and next phase from the entry number.
 * Loads the alternate table entry using f03 and starts animation 0
 * with scale 0xC00. */
void St17_init_actor_at_entry_position(StgRec *actor) {
    StgPos3 positions;
    s32 position_index;

    positions = St17_entry_actor_positions;
    actor->f00 |= 2;
    position_index = 0;
    switch (D_800C4C50) {
    case 0:
        actor->f56 = -0x30;
        actor->rot_z = 0x40;
        actor->f0C = 0;
        break;
    case 9:
        position_index = 1;
        break;
    case 0xA:
        position_index = 2;
        actor->rot_z = 0x30;
        break;
    }
    actor->pos.x = positions.p[position_index].x;
    actor->pos.y = positions.p[position_index].y;
    actor->pos.z = positions.p[position_index].z;
    actor->f09 = position_index + 1;
    Table_lookup_entry_alt((u8 *)actor, &actor->f03);
    actor->scale_xy = 0x0C000C00;
    STG_SET_SCALEZ_COLOUR(actor, 0xC00, 0); /* then f15E is stored on top: one final 0x42100C00 word changes ten lines */
    actor->f15E = 0x4210;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
}

extern s32 D_800C4C58;

/* When the signed byte f0C is 1, sets the halfword at +0x14 to itself plus 0x6E minus ((D_800C4C58
 * - 0x186) / 20) * 0xF and returns; when it is 2, adds 8 to the halfword at +0x14 and subtracts 1
 * from the halfword at +0x58. */
void St17_step_entry_actor_x_by_f0C_mode(StgRec *h) {
    s32 mode;
    s32 pos;

    /* the (s8) cast is kept: formlint's variant without it gives 1 differing line */
    mode = (s8) ((u8 *)h)[0xC]; /* PS1-layout */
    if (mode == 1) {
        pos = *(u16 *)((u8 *)h + 0x14) + 0x6E; /* PS1-layout */
        pos = pos - (((D_800C4C58 - 0x186) / 20) * 0xF);
        *(u16 *)((u8 *)h + 0x14) = pos; /* PS1-layout */
        return;
    }
    if (mode == 2) {
        *(u16 *)((u8 *)h + 0x14) = *(u16 *)((u8 *)h + 0x14) + 8; /* PS1-layout */
        *(u16 *)((u8 *)h + 0x58) = *(u16 *)((u8 *)h + 0x58) - 1; /* PS1-layout */
    }
}

/* When D_800C4C58 < 0x30 (signed), adds 2 to f58 and 5 to pos.x; otherwise adds 0x18 to pos.x. */
void St17_step_entry_actor_right_roll_until_30(StgRec *obj) {
    if (D_800C4C58 < 0x30) {
        *(u16 *)&obj->rot_z = *(u16 *)&obj->rot_z + 2;
        *(u16 *)&((StgMove *)obj)->pos.x = *(u16 *)&((StgMove *)obj)->pos.x + 5;
        return;
    }
    *(u16 *)&((StgMove *)obj)->pos.x = *(u16 *)&((StgMove *)obj)->pos.x + 0x18;
}

/* By D_800C4C58 (signed). Below 0x64 adds 0x28 to pos.x. Below 0x8C subtracts 2 from f58 and adds
 * 0xC to pos.x. Otherwise adds ((s16)D_800BBCF8[(halfword at scratchpad 0x2) & 0x3F]) >> 11 to
 * pos.y. */
void St17_step_entry_actor_right_then_bob(StgRec *obj) {
    if (D_800C4C58 < 0x64) {
        *(u16 *)&((StgMove *)obj)->pos.x = *(u16 *)&((StgMove *)obj)->pos.x + 0x28;
        return;
    }
    if (D_800C4C58 < 0x8C) {
        *(u16 *)&obj->rot_z = *(u16 *)&obj->rot_z - 2;
        *(u16 *)&((StgMove *)obj)->pos.x = *(u16 *)&((StgMove *)obj)->pos.x + 0xC;
        return;
    }
    *(u16 *)&((StgMove *)obj)->pos.y = *(u16 *)&((StgMove *)obj)->pos.y + (((s32) ((u32) (u16) D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] << 0x10)) >> 0x1B);
}

/* When state is 0, sets f58 = 0, pos.x = 0, pos.y = -0xBB8, pos.z = 0 and state++. Then always
 * subtracts 0x30 from pos.z. */
void St17_place_above_origin_and_step_negative_z(StgRec *obj) {
    if (obj->state == 0) {
        obj->rot_z = 0;
        ((StgMove *)obj)->pos.x = 0;
        ((StgMove *)obj)->pos.y = -0xBB8;
        ((StgMove *)obj)->pos.z = 0;
        obj->state = obj->state + 1;
    }
    *(u16 *)&((StgMove *)obj)->pos.z = *(u16 *)&((StgMove *)obj)->pos.z - 0x30;
}

extern u32 St17_homing_shot_states[];

/* Dispatches the homing shot by its state byte f08.
 * Table St17_homing_shot_states starts with Stg_homing_shot_init.
 * Each handler receives the same record. */
void Stg_dispatch_homing_shot_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_homing_shot_states[obj->f08])(obj);
}

extern u8 St17_homing_shot_collision_bounds[];
extern u8 St17_homing_shot_speeds[];
extern u8 St17_homing_shot_accelerations[];
extern u8 St17_homing_shot_kinds[];
extern u8 St17_homing_shot_homing_frames[];
void Stg_homing_shot_add_near_entry(StgRec *);
extern u8 St17_homing_shot_cue_indices[];
extern u32 St17_homing_shot_launch_cues[];
/* The same function as st06's Stg_homing_shot_init (identical asm: tools/families.py).
 * Slot 0 of the homing projectile's state table (by f08) St17_homing_shot_states. */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 104 B frame (sp+56..87 unused); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_homing_shot_init(StgRec *obj) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st0b:Stg_homing_shot_init, st10:Stg_homing_shot_init, st17:Stg_homing_shot_init (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
    obj->fC0 = 0;
    obj->fC4 = 0;
    *(u32 *)((u8 *)obj + 0xC8) = 0; /* PS1-layout */
    obj->f00 |= 6;
    obj->f78 = PS1_A(St17_homing_shot_collision_bounds) + obj->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* the copy below takes all eight bytes: the original leaves the fourth halfword as stack residue */
    *(SVECTOR *)((u8 *)obj + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(St17_homing_shot_speeds + obj->f03 * 0x2C);
    obj->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    obj->vel_x = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    obj->vel_y = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    obj->vel_z = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(St17_homing_shot_accelerations + obj->f03 * 0x2C);
    obj->accel_x = (sv.vx * m) >> 4;
    obj->accel_y = (sv.vy * m) >> 4;
    obj->f50 = (sv.vz * m) >> 4;
    obj->f02 = St17_homing_shot_kinds[obj->f03 * 0x2C];
    Table_lookup_entry_stage((u8 *)obj, PS1_P(u8, PS1_A(St17_homing_shot_collision_bounds) - 0xF + obj->f03 * 0x2C)); /* PS1-layout: St17_homing_shot_collision_bounds - 0xF is St17_homing_shot_kinds + 1, byte +1 of the 0x2C-byte descriptor rows that start at St17_homing_shot_kinds */
    *(u16 *)((u8 *)obj + 0xAC) = obj->pos.x; /* PS1-layout */
    obj->fAE = obj->pos.y;
    obj->fB0 = obj->pos.z;
    obj->f1C = (u32)(s32)obj->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    obj->f02 = 0;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    /* each slot is copied from the one before it, not all from obj->pos: that changes 12 lines */
    *(StgPos *)((u8 *)obj + 0xD4) = obj->pos; /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xDC) = *(StgPos *)((u8 *)obj + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xE4) = *(StgPos *)((u8 *)obj + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xEC) = *(StgPos *)((u8 *)obj + 0xE4); /* PS1-layout */
    obj->fB4 = 0x808080;
    obj->f08 = obj->f08 + 1;
    obj->f0B = St17_homing_shot_homing_frames[obj->f03 * 0x2C];
    Stg_homing_shot_add_near_entry(obj);
    PS1_FN(StgFn, St17_homing_shot_launch_cues[St17_homing_shot_cue_indices[obj->f03 * 0x2C]])(obj);
}
void Stg_homing_shot_draw_quads(u8 *);
void Stg_homing_shot_face_velocity(StgRec *);
extern u8 St17_homing_shot_max_speeds[];
extern u8 St17_homing_shot_turn_side_components[];
extern u8 St17_homing_shot_turn_dot_limits[];
extern u8 St17_homing_shot_damage[];
extern u8 St17_homing_shot_end_masks[];
extern u32 St17_homing_shot_flight_cues[];
extern u32 St17_homing_effect_spawners[];

/* Model/shot view of a StgRec (offsets in the comments; all fields >= 2 readers in st17):
 *   mtx (+0x8C): Stg_homing_shot_init, Stg_homing_shot_face_velocity, Stg_shot_init
 *   fAC (+0xAC): Stg_homing_shot_init, Stg_homing_shot_step, Stg_shot_init, Stg_update_aimed_shot
 *   fC8 (+0xC8): Stg_homing_shot_init, Stg_shot_init, St17_init_random_drift_motion
 *   heading (+0xCC): Stg_homing_shot_init, Stg_homing_shot_step
 *   hist[4] (+0xD4..+0xF3): Stg_homing_shot_init, Stg_homing_shot_step, Stg_homing_shot_draw_quads */
typedef struct {
    u8 pad00[0x8C];
    MATRIX mtx;      /* 0x8C */
    u16 fAC;         /* 0xAC */
    u8 padAE[0x1A];
    s32 fC8;         /* 0xC8 */
    SVECTOR heading; /* 0xCC */
    StgPos hist[4];  /* 0xD4..0xF3 */
} St17ModelRec;
PS1_LAYOUT(St17ModelRec, 0xF4);

/* The same body as st19 Stg_homing_shot_step (a homing projectile's per-frame step; see there).
 * Slot 1 of the homing projectile's state table (by f08) St17_homing_shot_states, after Stg_homing_shot_init. */
void Stg_homing_shot_step(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u32 hx;
    u32 hy;
    u32 hz;

    hit = Contact_probe_and_damage((u8 *)proj, St17_homing_shot_damage[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(St17_homing_shot_end_masks + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, St17_homing_effect_spawners[St17_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
            Pool_defer_class60_free((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    ((St17ModelRec *)proj)->hist[3] = ((St17ModelRec *)proj)->hist[2];
    ((St17ModelRec *)proj)->hist[2] = ((St17ModelRec *)proj)->hist[1];
    ((St17ModelRec *)proj)->hist[1] = ((St17ModelRec *)proj)->hist[0];
    ((St17ModelRec *)proj)->hist[0] = proj->pos;
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x; /* fB8 read 3 times: one cached local gives 31 differing lines, 1144 -> 1128 B (formlint) */
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; Math_steer_direction may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(St17_homing_shot_turn_side_components + proj->f03 * 0x2C);
        turn_b = *(s32 *)(St17_homing_shot_turn_dot_limits + proj->f03 * 0x2C);
        Math_steer_direction(&heading, &dir, &((St17ModelRec *)proj)->heading, turn_a, turn_b);
        ((St17ModelRec *)proj)->heading = heading;
        speed = proj->f6E; /* f6E read again below: one cached local gives 18 differing lines, 1144 -> 1140 B (formlint) */
        proj->vel_x = (heading.vx * speed) >> 4;
        proj->vel_y = (heading.vy * speed) >> 4;
        proj->vel_z = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(St17_homing_shot_accelerations + proj->f03 * 0x2C);
        speed_max = *(u16 *)(St17_homing_shot_max_speeds + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        Stg_homing_shot_face_velocity(proj);
        proj->f1C += (u32)(s32)proj->vel_x << 8;
        proj->f20 += (u32)(s32)proj->vel_y << 8;
        proj->f24 += (u32)(s32)proj->vel_z << 8;
        hx = ((StgRecPosHalves *)proj)->f1C_hi; /* PS1-layout: the high halfword of the word at +0x1C */
        hy = ((StgRecPosHalves *)proj)->f20_hi; /* PS1-layout */
        hz = ((StgRecPosHalves *)proj)->f24_hi; /* PS1-layout */
        proj->pos.x = hx;
        ((St17ModelRec *)proj)->fAC = hx;
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, St17_homing_effect_spawners[St17_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
        Pool_defer_class60_free((u8 *)proj);
        return;
    }
    Stg_homing_shot_add_near_entry(proj);
    Stg_homing_shot_draw_quads((u8 *)proj);
    PS1_FN(StgFn, St17_homing_shot_flight_cues[St17_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
}

/* The homing shot state table selects this empty callback.
 * St17_homing_shot_states word 2. */
void Stg_idle_homing_shot_2(StgRec *unused_0) {}

/* Calls Sound_queue_command_at(0x144, &pos). */
void Stg_play_sound_144_at_pos(StgRec *obj) {
    Sound_queue_command_at(0x144, &obj->pos);
}

/* Sets f0C = 0xA and calls Sound_queue_command_at(0x141, &pos). */
void Stg_homing_shot_launch_sound_141(StgRec *obj) {
    obj->f0C = 0xA;
    Sound_queue_command_at(0x141, &obj->pos);
}

/* The homing shot sound mode table selects this empty callback.
 * St17_homing_shot_flight_cues word 0. */
void Stg_idle_homing_shot_sound_0(StgRec *unused_0) {}

/* When f0C is nonzero: calls Sound_queue_command_at(0x142, &pos) if f0C is 1, then decrements f0C. */
void Stg_homing_shot_delayed_sound_142(StgRec *obj) {
    s32 delay = obj->f0C;

    if (delay != 0) {
        if (delay == 1) {
            Sound_queue_command_at(0x142, &obj->pos);
        }
        obj->f0C--;
    }
}

/* Calls Stg_fx_spawn_kind5_at_pos on the record. */
void St17_spawn_kind5_effect_at_pos_03F4(StgRec *obj) {
    Stg_fx_spawn_kind5_at_pos(obj);
}

/* Calls Stg_fx_spawn_kind5_at_pos on the record. */
void St17_spawn_kind5_effect_at_pos_0414(StgRec *obj) {
    Stg_fx_spawn_kind5_at_pos(obj);
}

extern u8 St17_homing_shot_near_radii[];
extern u8 St17_homing_shot_near_entry_bits[];

/* Calls Nearobj_append_single on +0x14 with St17_homing_shot_near_radii[f03 * 0x2C], 0, 0x8000, f01, +0xC4 and
 * St17_homing_shot_near_entry_bits[f03 * 0x2C] | 0x040A0000, 0, 0x80, then sets fC4 = 0. */
void Stg_homing_shot_add_near_entry(StgRec *r) {
    Nearobj_append_single((u8 *)r + 0x14 /* PS1-layout */, St17_homing_shot_near_radii[r->f03 * 0x2C], 0, 0x8000, r->f01, (u8 *)r + 0xC4 /* PS1-layout */, St17_homing_shot_near_entry_bits[r->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    r->fC4 = 0;
}

/* Builds an SVECTOR from the halfwords f44, f46, f48: vx = ratan2(f46, SquareRoot0(f44 * f44 + f48
 * * f48)), vy = ratan2(f44, f48) + 0x800, vz = 0. Calls RotMatrixYXZ with it into the matrix at
 * +0x8C, then ScaleMatrix by (0x200, 0x200, 0x200). */
void Stg_homing_shot_face_velocity(StgRec *obj) {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX *matrix;
    s32 velocity_z;
    s32 velocity_x;

    velocity_x = obj->vel_x;
    velocity_z = obj->vel_z;
    rotation.vx = ratan2(obj->vel_y, SquareRoot0((velocity_x * velocity_x) + (velocity_z * velocity_z)));
    matrix = &((St17ModelRec *)obj)->mtx;
    rotation.vy = ratan2(velocity_x, velocity_z) + 0x800;
    rotation.vz = 0;
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    RotMatrixYXZ(&rotation, matrix);
    ScaleMatrix(matrix, &scale);
}

u8 *Pool_take_small_effect(void);
/* Allocates a record with Pool_take_small_effect; when non-NULL sets its kind = 5, f2 = 0x80, f3 = 0x42 and
 * f38 x, y, z to motion_bytes's pos x, y, z. */
void Stg_fx_spawn_kind5_at_pos(void *motion_bytes) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = ((StgMove *)motion_bytes)->pos.x;
        fx->pos.y = ((StgMove *)motion_bytes)->pos.y;
        fx->pos.z = ((StgMove *)motion_bytes)->pos.z;
    }
}

u32 *Effect_take_sprite_primitive(void);
typedef struct { u8 u, v; } St17TexUV;
PS1_LAYOUT(St17TexUV, 2);
extern St17TexUV St17_homing_shot_quad_uvs[];
typedef struct { u8 pad[0xD4]; struct { u32 xy0, xy1; } quad[4]; } St17QuadRec; /* PS1-layout, partial */
PS1_LAYOUT(St17QuadRec, 0xF4);
/* Fills four textured-quad packets: the screen words come from the record's four quads at 0xD4,
 * the texture corners from the overlay's u/v table (a 0x1F-texel square per quad). */
void Stg_homing_shot_draw_quads(u8 *rec) {
    u32 *packet;
    St17QuadRec *obj = (St17QuadRec *)rec;
    s32 count;
    u32 u;
    u32 v;

    for (count = 0; count < 4; count++) {
        u = St17_homing_shot_quad_uvs[count].u;
        v = St17_homing_shot_quad_uvs[count].v;
        PC_HOOK(key_part, count);
        packet = (u32 *)Effect_take_sprite_primitive();
        packet[1] = 0x2E808080;
        packet[2] = obj->quad[count].xy0;
        packet[4] = obj->quad[count].xy1;
        packet[3] = 0x3D480000 | (v << 8) | u;
        packet[5] = 0x2E0000 | (v << 8) | (u + 0x1F);
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
        packet[6] = 0x14;
    }
}

extern u32 St17_sprite_drop_states[];
/* Saves pos, fix, rot into pos2, fix2, rot2, then calls the handler St17_sprite_drop_states[f08] with the
 * record.
 * The same function as st0c's Stg_sprite_drop_run (identical asm: tools/families.py): copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its table. */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St17_sprite_drop_states[obj->f08])(obj);
}

extern u8 St17_sprite_drop_flag8_clear_frame_bytes_96[12];
extern u8 St17_sprite_drop_flag8_clear_frame_bytes_97[11];
extern u8 St17_sprite_drop_flag8_set_frame_bytes_96[12];
extern u8 St17_sprite_drop_flag8_set_frame_bytes_97[11];
/* Sets up the effect record that st05's Stg_sprite_drop_run steps from its table st05's St05_sprite_drop_states (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St17_sprite_drop_flag8_clear_frame_bytes_96 (flag 8 clear) / St17_sprite_drop_flag8_set_frame_bytes_96 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St17_sprite_drop_states. */
/* Billboard-sprite view of a StgRec (offsets in the comments; all fields >= 2 readers in st17):
 *   sprite_pos (+0x90): Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_homing_orb_init, Stg_homing_orb_grow, Stg_homing_orb_fly
 *   u (+0x96), v (+0x97): Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_homing_orb_init, St17_step_target_drift
 *   size (+0x98): Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_homing_orb_init
 *   f9A (+0x9A): Stg_sprite_drop_init, Stg_sprite_drop_step
 *   dir (+0xA4): Stg_homing_orb_grow, Stg_homing_orb_fly
 *   hit_flags (+0xBC): Stg_sprite_drop_init, Stg_sprite_drop_step, St17_check_kind_07_drift_contact */
typedef struct {
    u8 pad00[0x90];
    s16 sprite_x;      /* 0x90 */
    s16 sprite_y;      /* 0x92 */
    s16 sprite_z;      /* 0x94 */
    u8 u;              /* 0x96 */
    u8 v;              /* 0x97 */
    u16 size;          /* 0x98 */
    u16 f9A;           /* 0x9A */
    u8 pad9C[0x8];
    StgPos dir;        /* 0xA4 */
    u8 padAC[0x10];
    u32 hit_flags;     /* 0xBC */
} St17SpriteRec;
PS1_LAYOUT(St17SpriteRec, 0xC0);

void Stg_sprite_drop_init(StgRec *obj) {
    u32 flags;

    obj->f00 |= 0x22;
    ((St17SpriteRec *)obj)->f9A = 0;
    /* `obj->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = obj->f0F;
    if (!(flags & 1)) {
        ((St17SpriteRec *)obj)->u = 0x40;
        ((St17SpriteRec *)obj)->v = 0x80;
        if (!(obj->f0F & 0x10)) {
            obj->f8C = 0x2C808080;
        } else {
            obj->f8C = 0x2C6060C0;
        }
        obj->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((St17SpriteRec *)obj)->u = St17_sprite_drop_flag8_clear_frame_bytes_96[0];
            ((St17SpriteRec *)obj)->v = St17_sprite_drop_flag8_clear_frame_bytes_97[0];
        } else {
            ((St17SpriteRec *)obj)->u = St17_sprite_drop_flag8_set_frame_bytes_96[0];
            ((St17SpriteRec *)obj)->v = St17_sprite_drop_flag8_set_frame_bytes_97[0];
        }
        obj->f8C = 0x2C808080;
        obj->f88 = 0x3D48000E;
    }
    ((St17SpriteRec *)obj)->sprite_x = obj->pos.x;
    ((St17SpriteRec *)obj)->sprite_y = obj->pos.y;
    ((St17SpriteRec *)obj)->sprite_z = obj->pos.z;
    if (!(obj->f0F & 2)) {
        ((St17SpriteRec *)obj)->size = 0x20;
        if (!(obj->f0F & 0x10)) {
            obj->f0E = 4;
        } else {
            obj->f0E = 0x20;
        }
    } else {
        ((St17SpriteRec *)obj)->size = 0x10;
        obj->f0E = 8;
    }
    if (!(obj->f0F & 0x20)) {
        obj->f0B = 0xF0;
    } else {
        obj->f0B = 0x4B;
    }
    obj->f10 = 0;
    obj->f78 = 0;
    ((St17SpriteRec *)obj)->hit_flags = 0;
    Nearobj_append_single((u8 *)&obj->pos, ((St17SpriteRec *)obj)->size, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */,
                  *(s8 *)&obj->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)obj) != 0) {
        obj->f08 = 2;
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

void Shadow_queue_at_ground(void *, s32, s32, s32);
void Math_round_fixed_to_s16(s32 *fix, s16 *pos);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
extern u8 St17_sprite_drop_flag8_clear_frame_bytes_97[]; /* element 1 of St17_sprite_drop_flag8_clear_frame_bytes_96 (the pairs are read at idx and idx + 1) */
extern u8 St17_sprite_drop_flag8_set_frame_bytes_97[]; /* element 1 of St17_sprite_drop_flag8_set_frame_bytes_96 */

/* Per-frame step of a timed record: counts its timer f0B down and animates it (by mask 0x01 of f0F,
 * from the St17_sprite_drop_flag8_clear_frame_bytes_96 / St17_sprite_drop_flag8_set_frame_bytes_96 tables with Shadow_queue_at_ground). It moves while f0B is nonzero and pos.y is
 * negative, else ends (Pool_defer_class60_free). Unless +0xBC has mask 0x02000000 it calls Nearobj_append_single and
 * Contact_probe_actor, then Stage_idx_damage_hit_mask when f0F lacks mask 0x04.
 * Slot 1 of the sprite drop's state table (by f08) St17_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *r) {
    s32 idx;
    s32 hit;
    /* Widening `left`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `left`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 left;
    u32 flags;

    flags = r->f0F;
    left = r->f0B - 1;
    r->f0B = left;
    if (!(flags & 1)) {
        ((St17SpriteRec *)r)->f9A = (((St17SpriteRec *)r)->f9A + 8) & 0x3F;
    } else {
        idx = (0xF0 - left) % 6;
        if (!(flags & 8)) {
            ((St17SpriteRec *)r)->u = St17_sprite_drop_flag8_clear_frame_bytes_96[idx * 2];
            ((St17SpriteRec *)r)->v = St17_sprite_drop_flag8_clear_frame_bytes_97[idx * 2];
        } else {
            ((St17SpriteRec *)r)->u = St17_sprite_drop_flag8_set_frame_bytes_96[idx * 2];
            ((St17SpriteRec *)r)->v = St17_sprite_drop_flag8_set_frame_bytes_97[idx * 2];
        }
        r->f8C = 0x2C808080;
        Shadow_queue_at_ground(&r->pos, 0x30, 0x200, 0);
    }
    if (r->f0B != 0 && r->pos.y < 0) {
        r->vel_x += r->accel_x;
        r->vel_y += r->accel_y;
        r->vel_z += r->f50;
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
        ((St17SpriteRec *)r)->sprite_x = r->pos.x;
        ((St17SpriteRec *)r)->sprite_y = r->pos.y;
        ((St17SpriteRec *)r)->sprite_z = r->pos.z;
    } else {
        r->f00 = 0;
        Pool_defer_class60_free((u8 *)r);
    }
    if (((St17SpriteRec *)r)->hit_flags & 0x02000000) {
        ((St17SpriteRec *)r)->hit_flags = 0;
        r->f08 += 1;
        return;
    }
    Nearobj_append_single((u8 *)&r->pos, ((St17SpriteRec *)r)->size, 0, 0xA000, r->f01, (u8 *)r + 0xBC /* PS1-layout */, *(s8 *)&r->f0E | 0x08000000, 0, 0x80);
    ((St17SpriteRec *)r)->hit_flags = 0;
    hit = Contact_probe_actor((u8 *)r);
    if (hit != 0) {
        r->f08 += 1;
    }
    if (!(r->f0F & 4)) {
        Stage_idx_damage_hit_mask(hit, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx);

/* Allocates a record with Pool_take_small_effect; when it is non-NULL calls Stg_sprite_drop_set_end_fx_kind7(rec, fx) if the
 * mask 0x01 of f0F is set, else Stg_sprite_drop_set_end_fx_kind3(rec, fx). Sets f00 = 0 in every case, then calls
 * Pool_defer_class60_free on the record.
 * Slot 2 of the sprite drop's state table (by f08) St17_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (obj->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(obj, fx);
            obj->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(obj, fx);
            obj->f00 = 0;
        }
    } else {
        obj->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)obj);
}

/* Sets fx's kind = 7, f2 = 0x80, f3 = 0x42 and f38 = obj's pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = obj->pos;
}

/* Sets fx's kind = 3, f2 = 0x83, f3 = 0, f1C = obj's pos.x, f1E = -1 and f20 = obj's pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = obj->pos.x;
    fx->f1E = -1;
    fx->f20 = obj->pos.z;
}

extern u32 St17_homing_orb_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St17_homing_orb_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St17_dispatch_homing_orb(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_homing_orb_handlers[obj->f08])(obj);
}

/* Sets f08 = 1, f0B = 0x18, the bytes at +0x96 and +0x97 to 0x60 and 0x20, the halfword at +0x98 to
 * 8, ORs f00 with 2, f88 = 0x3D48002E and f8C = 0x2E40E040. Clears f09, state, f0C, f0E, f0F, fCC
 * and f9C; sets pos to the halfwords at +0x1E, +0x22, +0x26 and copies it to the halfwords at
 * +0x90, +0x92, +0x94; sets fix2 = fix and pos2 = pos; calls Sound_queue_command_at(0xF0, &pos).
 * Slot 0 of the homing orb's four-entry f08 table St17_homing_orb_handlers (slots 1-3 grow, fly, fade). */
void Stg_homing_orb_init(StgRec *obj) {
    s32 x;
    s32 y;
    s32 z;

    obj->f08 = 1;
    obj->f0B = 0x18;
    ((St17SpriteRec *)obj)->u = 0x60;
    ((St17SpriteRec *)obj)->v = 0x20;
    ((St17SpriteRec *)obj)->size = 8;
    obj->f00 |= 2;
    obj->f88 = 0x3D48002E;
    obj->f8C = 0x2E40E040;
    x = ((StgRecPosHalves *)obj)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)obj)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)obj)->f24_hi; /* PS1-layout */
    obj->f09 = 0;
    obj->state = 0;
    obj->f0C = 0;
    obj->f0E = 0;
    obj->f0F = 0;
    obj->fCC = 0;
    obj->pos.x = x;
    ((St17SpriteRec *)obj)->sprite_x = x;
    obj->pos.y = y;
    ((St17SpriteRec *)obj)->sprite_y = y;
    obj->pos.z = z;
    ((St17SpriteRec *)obj)->sprite_z = z;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    obj->f9C = 0;
    Sound_queue_command_at(0xF0, &obj->pos);
}

StgPos *Stg_unit_dir_to_player(StgPos *out_pos, StgRec *obj);
void Stg_ring_rows_emit_expand(StgRec *, u16, u8);
/* Increments fCC and copies pos x, y, z to the halfwords at +0x90, +0x92, +0x94. When f0B is 0:
 * sets f0C = 1, does f08++, stores the StgPos from Stg_unit_dir_to_player(rec) at +0xA4, calls
 * Sound_queue_command_at(0xF1, &pos) and returns; otherwise calls Stg_ring_rows_emit_expand(rec, pos.z, f0B).
 * Slot 1 of the homing orb's f08 table St17_homing_orb_handlers: expands its rings while f0B counts, then aims (func_8011092C) and moves to the flight slot. */
void Stg_homing_orb_grow(StgRec *obj) {
    StgPos out;
    /* NEEDED (formlint plain variants): local pos_z: u16 -> u32: 7 differing lines, size 172 -> 176
     * B. local pos_z: u16 -> s32: 7 differing lines, size 172 -> 176 B.
     */
    u16 pos_z;

    obj->fCC = obj->fCC + 1;
    ((St17SpriteRec *)obj)->sprite_x = obj->pos.x;
    ((St17SpriteRec *)obj)->sprite_y = obj->pos.y;
    pos_z = obj->pos.z;
    ((St17SpriteRec *)obj)->sprite_z = pos_z;
    if (obj->f0B == 0) {
        obj->f0C = 1;
        obj->f08 = obj->f08 + 1;
        Stg_unit_dir_to_player(&out, obj);
        ((St17SpriteRec *)obj)->dir = out;
        Sound_queue_command_at(0xF1, &obj->pos);
        return;
    }
    Stg_ring_rows_emit_expand(obj, pos_z, obj->f0B);
}

extern s32 St17_homing_orb_near_entry_bits[];
extern s32 St17_homing_orb_damage[];
void Stg_row_prims_emit(u8 *obj);

/* The record up to the end of the trail of the last six positions at 0xD4 (PS1-layout view over a StgRec; the newest entry is hist[0]). */
typedef struct {
    u8 pad0[0xD4];
    StgPos hist[6]; /* 0xD4 */
} StgTrail;
PS1_LAYOUT(StgTrail, 0x104);

/* Calls Contact_probe_actor on the record; a nonzero hit also calls Stage_idx_damage_hit_mask(hit, St17_homing_orb_damage[f0D]).
 * When hit is nonzero or the mask 0x02000000 of f9C is set: f0B = 0x18, fCC = 0, f08++,
 * Sound_queue_command_at(0xF2, &pos) and return. Otherwise saves fix and pos to fix2 and pos2. When the
 * signed byte f0C is >= 0, copies pos to the halfwords at +0x90..+0x94 and fills all six trail
 * entries at 0xD4 with pos, then returns. Else decrements f0B: at 0 calls Pool_defer_class60_free; else calls
 * Math_steer_direction(&dir, Stg_unit_dir_to_player's result, the vector at +0xA4, 0x32, 0x0FFFB10B), stores dir at
 * +0xA4, sets f44, f46, f48 to (dir.vx * 0x19) >> 2, (dir.vy * 0x19) >> 2, (dir.vz * 0x19) >> 2,
 * adds those << 8 to f1C, f20, f24, calls Math_round_fixed_to_s16(&f1C, &pos) and Stg_row_prims_emit, shifts
 * the trail down one entry with pos in the first and copies pos to +0x90..+0x94. After that (also
 * when f0B reached 0), when the mask 0x01 of f00 is set it calls Nearobj_append_single on &pos (0xC0, 0,
 * 0xA000, f01, +0x9C, St17_homing_orb_near_entry_bits[f0D] | 0x49000000, 0, 0x80); finally f9C = 0.
 * Slot 2 of the homing orb's f08 table St17_homing_orb_handlers: steers toward its target with a six-slot trail until it hits (damage) or runs out. */
void Stg_homing_orb_fly(StgRec *r) {
    SVECTOR dir;
    StgPos from;
    StgTrail *tr;
    s32 hit;
    u8 left; /* matching form: a byte countdown copy; an s32 local changes 12 listing lines and shrinks the function from 1088 to 1084 bytes */

    hit = Contact_probe_actor((u8 *)r);
    if (hit != 0) {
        Stage_idx_damage_hit_mask(hit, St17_homing_orb_damage[r->f0D]);
    }
    if (hit != 0 || (r->f9C & 0x02000000)) {
        r->f0B = 0x18;
        r->fCC = 0;
        r->f08 = r->f08 + 1;
        Sound_queue_command_at(0xF2, &r->pos);
        return;
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    tr = (StgTrail *)r;
    if (r->f0C >= 0) {
        ((St17SpriteRec *)r)->sprite_x = r->pos.x;
        ((St17SpriteRec *)r)->sprite_y = r->pos.y;
        ((St17SpriteRec *)r)->sprite_z = r->pos.z;
        tr->hist[0] = r->pos;
        tr->hist[1] = tr->hist[0];
        tr->hist[2] = tr->hist[1];
        tr->hist[3] = tr->hist[2];
        tr->hist[4] = tr->hist[3];
        tr->hist[5] = tr->hist[4];
        return;
    }
    left = r->f0B - 1;
    r->f0B = left;
    if (left == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        Stg_unit_dir_to_player(&from, r);
        Math_steer_direction(&dir, (SVECTOR *)&from, (SVECTOR *)&((St17SpriteRec *)r)->dir, 0x32, 0x0FFFB10B);
        *(SVECTOR *)&((St17SpriteRec *)r)->dir = dir;
        r->vel_x = (dir.vx * 0x19) >> 2;
        r->vel_y = (dir.vy * 0x19) >> 2;
        r->vel_z = (dir.vz * 0x19) >> 2;
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
        Stg_row_prims_emit((u8 *)r);
        tr->hist[5] = tr->hist[4];
        tr->hist[4] = tr->hist[3];
        tr->hist[3] = tr->hist[2];
        tr->hist[2] = tr->hist[1];
        tr->hist[1] = tr->hist[0];
        tr->hist[0] = r->pos;
        ((St17SpriteRec *)r)->sprite_x = r->pos.x;
        ((St17SpriteRec *)r)->sprite_y = r->pos.y;
        ((St17SpriteRec *)r)->sprite_z = r->pos.z;
    }
    if (r->f00 & 1) {
        Nearobj_append_single((u8 *)&r->pos, 0xC0, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, St17_homing_orb_near_entry_bits[r->f0D] | 0x49000000, 0, 0x80);
    }
    r->f9C = 0;
}


void Stg_ring_rows_emit_fade(u8 *);
/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks Pool_defer_class60_free
 * (0) or the next handler.
 * The same function as st0a's Stg_homing_orb_fade (identical asm: tools/families.py).
 * Slot 3 of the homing orb's f08 table St17_homing_orb_handlers: fades its colour word over four steps, then frees the record or steps on by f0B. */
void Stg_homing_orb_fade(StgRec *obj) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)obj->fCC < 4) {
        c = 0x40 - obj->fCC * 0x10;
        g = 0xE0 - obj->fCC * 0x38;
        obj->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        obj->f8C = 0x2E000000;
        obj->f00 &= 0xFD;
    }
    obj->fCC = obj->fCC + 1;
    if (obj->f0B == 0) {
        Pool_defer_class60_free((u8 *)obj);
    } else {
        Stg_ring_rows_emit_fade((u8 *)obj);
    }
}

/* Takes the player position minus obj's pos per axis as a VECTOR; when any axis is below -0x687E
 * or above 0x687E, shifts all three right by 2. Then VectorNormalS into a local SVECTOR, copies its
 * first four halfwords to *out_pos and returns out_pos. */
StgPos *Stg_unit_dir_to_player(StgPos *out_pos, StgRec *obj) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)Player_work;

    d.vx = pl->pos.x - obj->pos.x;
    d.vy = pl->pos.y - obj->pos.y;
    d.vz = pl->pos.z - obj->pos.z;
    /* NEEDED (formlint plain variants): reread d.vx x2 cached in a new local of the field's own
     * type: 6 differing lines, size 224 -> 212 B. reread d.vy x2 cached in a new local of the
     * field's own type: 15 differing lines, size 224 -> 212 B.
     */
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *out_pos = *(StgPos *)&dir;
    return out_pos;
}

/* Stg_row_prims_emit: fills six packets taken from Effect_take_sprite_primitive (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        PC_HOOK(key_part, count);
        packet = Effect_take_sprite_primitive();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

/* The ring rows: start time, radius, start angle and rise per entry. */
typedef struct {
    s16 start;  /* 0x0 */
    s16 radius; /* 0x2 */
    u16 angle;  /* 0x4 */
    s16 rise;   /* 0x6 */
} StgRingRow;
PS1_LAYOUT(StgRingRow, 8);
extern StgRingRow St17_ring_emission_rows[];

/* Emit packets for the active rows of the expanding ring. */
void Stg_ring_rows_emit_expand(StgRec *r, u16 unused_z, u8 unused_count) {
    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */

    (void)unused_z;
    (void)unused_count;
    for (i = 0; i < 24; i++) {
        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */

        if (St17_ring_emission_rows[i].start < phase && phase < St17_ring_emission_rows[i].start + 16) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
            s16 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
            s16 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            phase = (u32)r->fCC - St17_ring_emission_rows[i].start;
            angle = (St17_ring_emission_rows[i].angle + phase * 24) & 0xFFF;
            height = St17_ring_emission_rows[i].rise - phase * (St17_ring_emission_rows[i].rise / 16);
            radial = St17_ring_emission_rows[i].radius - phase * (St17_ring_emission_rows[i].radius / 16);
            if (phase < 8) {
                red = (phase + 1) * 12;
                green = (phase + 1) * 28;
                blue = red;
            } else {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
            }
            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
            point.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
            packet[4] = point.vz;
            packet[3] = 0x3d482040;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[5] = 0x2e205f;
            packet[6] = 0x40;
            packet[8] = 0;
        }
        if (phase == St17_ring_emission_rows[i].start + 16) {
            r->f0B--;
            ((StgRingRec *)r)->f98 += 8;
        }
    }
}


/* Emit and fade the active rows of the packet ring. */
void Stg_ring_rows_emit_fade(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */

    for (i = 0; i < 24; i++) {
        if ((u32)r->fCC < (u32)(St17_ring_emission_rows[i].start + 16)) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
            s16 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
            s16 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            if ((u32)r->fCC < (u32)St17_ring_emission_rows[i].start) {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
                angle = St17_ring_emission_rows[i].angle;
                height = (St17_ring_emission_rows[i].rise / 16) * (u32)r->fCC;
                radial = (St17_ring_emission_rows[i].radius / 16) * (u32)r->fCC;
            } else {
                /* The colour ramp uses the signed low half of the elapsed time. */
                s16 phase = (u32)r->fCC - St17_ring_emission_rows[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */

                red = 0x60 - phase * 6;
                green = -0x20 - phase * 14;
                blue = red;
                angle = St17_ring_emission_rows[i].angle;
                height = St17_ring_emission_rows[i].start * (St17_ring_emission_rows[i].rise / 16);
                radial = St17_ring_emission_rows[i].start * (St17_ring_emission_rows[i].radius / 16);
                height += phase * (St17_ring_emission_rows[i].rise / 32);
                radial += phase * (St17_ring_emission_rows[i].radius / 32);
            }
            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
            point.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
            packet[4] = point.vz;
            packet[3] = 0x3d482040;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[8] = 0;
        }
        if (r->fCC == St17_ring_emission_rows[i].start + 16) {
            r->f0B--;
        }
    }
}


extern u32 St17_drift_actor_states[];

/* Calls the handler St17_drift_actor_states[f08] with the record and the address of the record plus 0xD0. */
void St17_run_kind_07_drift_state(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn2, St17_drift_actor_states[obj->f08])(obj, (s32 *)((u8 *)obj + 0xD0) /* PS1-layout */);
}

INCLUDE_RODATA("asm/us/ovl/st17/nonmatchings/point_actors_shots", D_801003B0);

INCLUDE_RODATA("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_entry_actor_positions);

extern u8 St17_drift_frame_u[];
extern u8 St17_drift_frame_v[];
extern u8 St17_drift_alternate_frame_u[];
extern u8 St17_drift_alternate_frame_v[];

/* The effect slot St17_init_random_drift_motion clears and fills (PS1-layout): bytes 0 and 1, halfwords at 4 and 6, a halfword at 0xA, one at 0xC and a byte at 0xE. */
typedef struct {
    u8 flags;
    u8 frame_count;
    u8 pad2[2];
    s16 step_ticks;
    s16 f6;
    u8 pad8[2];
    s16 x_bound;
    s16 near_value;
    s8 speed_selector;
} StgSlotAB;
PS1_LAYOUT(StgSlotAB, 0x10);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h: the PC build cannot take this form of offsetof as a constant */
STATIC_ASSERT(STG_OFF(StgSlotAB, x_bound) == 0xA, offset_StgSlotAB_fA);
STATIC_ASSERT(STG_OFF(StgSlotAB, near_value) == 0xC, offset_StgSlotAB_fC);
STATIC_ASSERT(STG_OFF(StgSlotAB, speed_selector) == 0xE, offset_StgSlotAB_fE);
#endif

/* Starts one drift effect: marks the record (f00 mask 0x02), copies its position block to the previous one, clears the slot and seeds both
 * from one rand() draw: for f03 0 or 1 the slot's x bound (pos.x -/+ 0x1900 and 4 bits) and vel_x by the side f0C; for f03 2 the x and y
 * accelerations by the direction f0C (0..7) and the slot's fE. Then it resets the motion fields, sets f08 to 1 and copies pos to effect_x/y/z.
 * Calls rand() exactly once. */
/* FAKEMATCH(ps1-split, narrow-latch, edited body): the halfword store into the low half of the word f98 goes through PS1_SET_WORD_HALF (a partial-field store, R1, user 2026-11-19); sample is a register-only s16 copy of the rand() draw, range 0..32767 (P-Q1, 2026-11-29): the asm keeps the draw in a1 and only masks it (andi, srl + andi), with no halfword load or store. Functest st17_St17_init_random_drift_motion retained (draws 0, 32767 and synthetic negative ones). */
void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
    StgSlotAB *slot = (StgSlotAB *)slot_raw;
    s16 sample;
    u32 draw; /* Convert bounded masks to s32 when subtracting a signed velocity. */

    rec->f00 |= 2;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    slot->flags = 0;
    slot->frame_count = 0;
    slot->step_ticks = 0;
    slot->f6 = 0;
    draw = rand();
    sample = draw;
    switch (rec->f03) {
    case 0:
    case 1:
        /* f0C and pos.x are read again at each use, as the original reloads them: a cached local of either makes the function 4 to 12 B shorter. */
        if (rec->f0C == 0) {
            slot->x_bound = rec->pos.x - ((draw & 0xF) + 0x1900);
            rec->vel_x = -0x50 - (s32)((draw >> 2) & 3);
        } else {
            slot->x_bound = rec->pos.x + ((draw & 0xF) + 0x1900);
            rec->vel_x = ((draw >> 2) & 3) + 0x50;
        }
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->f88 = 0x3D08000E;
        rec->f8C = 0x2C808080;
        ((StgEffectMotionRec *)rec)->shape_u = St17_drift_frame_u[0];
        ((StgEffectMotionRec *)rec)->shape_v = St17_drift_frame_v[0];
        break;
    case 2:
        switch (rec->f0C) {
        case 0:
        case 7:
            rec->accel_x = -0x20 - (s32)(sample & 0xF);
            break;
        case 1:
        case 6:
            rec->accel_x = -0x10 - (s32)(sample & 7);
            break;
        case 2:
        case 5:
            rec->accel_x = (sample & 7) + 0x10;
            break;
        case 3:
        case 4:
            rec->accel_x = (sample & 0xF) + 0x20;
            break;
        }
        if (!(rec->f0C & 1)) {
            rec->accel_y = -0x20 - (s32)((sample >> 3) & 0xF);
            rec->f50 = -0x10;
        } else {
            rec->accel_y = ((sample >> 3) & 0xF) + 0x20;
            rec->f50 = -0x10;
        }
        slot->speed_selector = (sample >> 6) & 0xF;
        rec->f88 = 0x3C48000E;
        rec->f8C = 0x2C808080;
        ((StgEffectMotionRec *)rec)->shape_u = St17_drift_alternate_frame_u[0];
        ((StgEffectMotionRec *)rec)->shape_v = St17_drift_alternate_frame_v[0];
        break;
    }
    slot->near_value = (s8)rec->f0F + rec->f0D * 2;
    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0);
    rec->fC4 = 0;
    rec->fC0 = 0;
    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
}

extern u32 St17_drift_motion_handlers[];
void St17_check_kind_07_drift_contact(StgRec *, u8 *);

/* The drift record St17_step_target_drift gets as its second argument (PS1-layout: the 0x16-byte head of a pool record, through dz). */
typedef struct {
    u8 flags;          /* 0x00, bit 0: finished */
    u8 frame_count;          /* 0x01, a frame counter */
    u16 random_bits;         /* 0x02 */
    s16 step_ticks;         /* 0x04, the step counter */
    u8 pad6[2];
    s16 x_threshold; /* 0x08, for the kind 7 variant 1 X gate */
    s16 x_bound;         /* 0x0A, X bound (readers: St17_init_random_drift_motion, St17_check_kind_07_drift_contact) */
    s16 near_value;         /* 0x0C, near-entry mask (readers: St17_init_random_drift_motion, St17_check_kind_07_drift_contact) */
    u8 speed_selector;          /* 0x0E */
    u8 padF;
    u16 dx;         /* 0x10, the offset to the target (from the record fCC) */
    u16 dy;         /* 0x12 */
    u16 dz;         /* 0x14 */
} StgDrift;
PS1_LAYOUT(StgDrift, 0x16);
STATIC_ASSERT(STG_OFF(StgDrift, x_threshold) == 8, st17_drift_threshold_off);

typedef void StgFnFx(StgRec *, StgDrift *);

/* Snapshot the drift actor pose, run its motion variant and update its draw position.
 * Apply the draw and proximity step, then switch to the exit phase when finished. */
void St17_step_kind_07_drift_motion(StgRec *actor, s32 *sub_words) {
    s32 flags;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    ((StgDrift *)sub_words)->random_bits = rand();
    PS1_FN(StgFnFx, St17_drift_motion_handlers[actor->f03])(actor, (StgDrift *)sub_words);
    actor->f1C = (u32)(s32)actor->pos.x << 0x10; /* pos.x is re-read for the halfword copy below; a local changes 20 lines, 300 -> 296 B */
    actor->f20 = (u32)(s32)actor->pos.y << 0x10; /* pos.y is re-read for the halfword copy below; a local changes 20 lines, 300 -> 296 B */
    actor->f24 = (u32)actor->pos.z << 0x10; /* pos.z is re-read for the halfword copy below; a local changes 21 lines, 300 -> 296 B */
    ((StgEffectMotionRec *)actor)->effect_x = actor->pos.x;
    ((StgEffectMotionRec *)actor)->effect_y = actor->pos.y;
    ((StgEffectMotionRec *)actor)->effect_z = actor->pos.z;
    St17_check_kind_07_drift_contact(actor, (u8 *)sub_words);
    flags = ((StgDrift *)sub_words)->flags;
    if (flags & 1) {
        ((StgDrift *)sub_words)->flags = flags & 0xFE;
        actor->f08 = 2;
        actor->f09 = 0;
    }
}


/* Try to spawn the kind 5 variant 0x41 effect at the drift actor’s position.
 * Release the drift actor on the next step. */
void St17_finish_kind_07_drift_motion(StgRec *actor, s32 *unused) {
    StgFx *effect;

    switch (actor->f09) {
    case 0:
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x80;
            effect->f3 = 0x41;
            effect->pos = ((StgMove *)actor)->pos;
            effect->f0D = 0;
        }
        actor->f09 = actor->f09 + 1;
        return;
    case 1:
        Pool_defer_class60_free((u8 *)actor);
        return;
    }
}


/* Advance the actor’s position by its three velocity components.
 * Read the next repeating shape pair every two steps. */
void St17_step_actor_linear_drift(StgRec *actor, StgDrift *drift_slot) {
    s16 *position = ((StgMotionArr *)actor)->pos.values;
    u32 pair_tick;
    s32 frame_offset;

    position[0] = (position[0] + actor->vel_x);
    position[1] = (position[1] + actor->vel_y);
    position[2] = (position[2] + actor->vel_z);
    pair_tick = (u8)drift_slot->frame_count >> 1;
    frame_offset = ((pair_tick - (pair_tick / 6) * 6) & 0xFF) * 2;
    ((StgEffectMotionRec *)actor)->shape_u = St17_drift_frame_u[frame_offset];
    ((StgEffectMotionRec *)actor)->shape_v = St17_drift_frame_v[frame_offset];
    drift_slot->frame_count = (drift_slot->frame_count + 1);
}

/* Pick a signed X threshold, wait until the actor crosses it, then accelerate for 16 steps.
 * Integrate velocity and update the repeating shape pair in every phase. */
void St17_step_actor_random_drift(StgRec *obj, StgDrift *drift_slot) {
    s32 random_distance;
    s32 frame_offset;
    u32 t;
    /* NEEDED: widening `state` from u8 to u32 gives 26 differing lines, size 512 -> 500 B, to s32 gives 20 differing lines, size 512 -> 524 B (formlint). */
    u8 state = obj->f09;

    switch (state) {
    case 0:
        random_distance = ((rand() & 7) * 0x84) + 0x3A0;
        drift_slot->x_threshold = random_distance;
        if (obj->f0C == 1) {
            drift_slot->x_threshold = -random_distance;
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 1:
        /* the store of state + 1 is written in both arms (a shared compare result compiles differently); state is the f09 read before the switch */
        if (obj->f0C == 0) {
            if (((StgMove *)obj)->pos.x < drift_slot->x_threshold) {
                obj->f09 = state + 1;
            }
        } else if (((StgMove *)obj)->pos.x > drift_slot->x_threshold) {
            obj->f09 = state + 1;
        }
        break;
    case 2:
        if (drift_slot->step_ticks < 0x10) {
            if (obj->f0C == 0) {
                obj->vel_x = obj->vel_x + 1;
            } else {
                obj->vel_x = obj->vel_x - 1;
            }
            /* NEEDED: caching `obj->vel_y` in a local gives 22 differing lines (formlint). */
            obj->vel_y = obj->vel_y + 1;
            drift_slot->step_ticks = drift_slot->step_ticks + 1;
        } else {
            obj->f09 = state + 1;
        }
        break;
    }
    ((StgMove *)obj)->pos.x = ((StgMove *)obj)->pos.x + obj->vel_x;
    ((StgMove *)obj)->pos.y = ((StgMove *)obj)->pos.y + obj->vel_y;
    ((StgMove *)obj)->pos.z = ((StgMove *)obj)->pos.z + obj->vel_z;
    t = (u8)drift_slot->frame_count >> 1;
    /* the remainder is written out and byte-masked: (t % 6) * 2 changes one line and the function size */
    frame_offset = ((t - (t / 6) * 6) & 0xFF) * 2;
    ((StgEffectMotionRec *)obj)->shape_u = St17_drift_frame_u[frame_offset];
    ((StgEffectMotionRec *)obj)->shape_v = St17_drift_frame_v[frame_offset];
    drift_slot->frame_count = (drift_slot->frame_count + 1);
}


#define ABS(x) ((x) < 0 ? -(x) : (x)) /* evaluates its operand twice, as the original does: the abs() builtin changes 8 lines in case 2 and 22 in case 3 */
/* The drift toward the target point at fCC: case 0 eases the speed f4C..f50 out over 16 steps, case 1 bobs the y speed for 64 steps,
 * case 2 heads for the target at 1/64 of the offset until one axis is within 0x400, case 3 closes in (1/16 or 1/32) until all three are
 * within 0x28 or 0x100 steps pass, then sets the finished bit. The jitter bits of f2 are added to x and y, and the colour pair comes from
 * the table at St17_drift_alternate_frame_u (the first entry while in case 0). */
/* Step the drift effect toward the target linked through fCC.
 * Ease the old velocity, bob vertically, then approach at two speeds.
 * Set the finished bit on arrival or timeout and update the colour pair. */
void St17_step_target_drift(StgRec *actor, StgDrift *drift) {
    s32 axis_offset;
    s32 scaled_offset; /* the shifted offset, taken before the sign test: (d >> 6) + 4 written in each arm changes 46 lines */
    s32 colour_index;

    /* fCC is read again for each axis: one pointer local changes 53 lines (1404 -> 1396 B) */
    drift->dx = (u16)PS1_P(StgPos, actor->fCC)->x - ((StgMove *)actor)->pos.x;
    drift->dy = (u16)PS1_P(StgPos, actor->fCC)->y - ((StgMove *)actor)->pos.y;
    drift->dz = (u16)PS1_P(StgPos, actor->fCC)->z - ((StgMove *)actor)->pos.z;
    switch (actor->f09) {
    case 0:
        if (drift->step_ticks < 0x10) {
            actor->vel_x = (actor->accel_x / 16) * (0x10 - drift->step_ticks);
            actor->vel_y = (actor->accel_y / 16) * (0x10 - drift->step_ticks);
            actor->vel_z = (actor->f50 / 16) * (0x10 - drift->step_ticks);
            drift->step_ticks = drift->step_ticks + 1;
        } else {
            drift->step_ticks = 0;
            actor->vel_x = 0;
            actor->vel_y = 0;
            actor->vel_z = 0;
            actor->accel_x = 0;
            actor->accel_y = 0;
            actor->f50 = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 1:
        if (drift->step_ticks < 0x40) {
            switch (drift->step_ticks >> 2) {
            case 6:
                actor->accel_y = -1;
                break;
            case 2:
            case 10:
                actor->accel_y = 0;
                break;
            case 0:
            case 14:
                actor->accel_y = 1;
                break;
            }
            drift->step_ticks = drift->step_ticks + 1;
            actor->vel_y = actor->vel_y + actor->accel_y;
        } else {
            drift->step_ticks = 0;
            actor->vel_x = 0;
            actor->vel_y = 0;
            actor->vel_z = 0;
            actor->accel_x = 0;
            actor->accel_y = 0;
            actor->f50 = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 2:
        axis_offset = (s16)drift->dx; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        scaled_offset = axis_offset >> 6;
        actor->vel_x = (axis_offset > 0) ? scaled_offset + 4 : scaled_offset - 4;
        axis_offset = (s16)drift->dy; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        scaled_offset = axis_offset >> 6;
        actor->vel_y = (axis_offset > 0) ? scaled_offset + 4 : scaled_offset - 4;
        axis_offset = (s16)drift->dz; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        scaled_offset = axis_offset >> 6;
        actor->vel_z = (axis_offset > 0) ? scaled_offset + 4 : scaled_offset - 4;
        if (ABS((s16)drift->dx) < 0x400 || ABS((s16)drift->dy) < 0x400 || ABS((s16)drift->dz) < 0x400) {
            drift->step_ticks = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 3:
        if (drift->speed_selector == 0) {
            axis_offset = (s16)drift->dx; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 4;
            actor->vel_x = (axis_offset > 0) ? scaled_offset + 0xC : scaled_offset - 0xC;
            axis_offset = (s16)drift->dy; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 4;
            actor->vel_y = (axis_offset > 0) ? scaled_offset + 0xC : scaled_offset - 0xC;
            axis_offset = (s16)drift->dz; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 4;
            actor->vel_z = (axis_offset > 0) ? scaled_offset + 0xC : scaled_offset - 0xC;
        } else {
            axis_offset = (s16)drift->dx; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 5;
            actor->vel_x = (axis_offset > 0) ? scaled_offset + 8 : scaled_offset - 8;
            axis_offset = (s16)drift->dy; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 5;
            actor->vel_y = (axis_offset > 0) ? scaled_offset + 8 : scaled_offset - 8;
            axis_offset = (s16)drift->dz; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 5;
            actor->vel_z = (axis_offset > 0) ? scaled_offset + 8 : scaled_offset - 8;
        }
        if (drift->step_ticks < 0x100) {
            drift->step_ticks = drift->step_ticks + 1;
        } else {
            drift->step_ticks = 0;
            drift->flags = drift->flags | 1;
        }
        if (ABS((s16)drift->dx) < 0x28 && ABS((s16)drift->dy) < 0x28 && ABS((s16)drift->dz) < 0x28) {
            drift->step_ticks = 0;
            drift->flags = drift->flags | 1;
        }
        break;
    }
    /* x, y, z in this order: the order x, z, y keeps a1 busy in the tail and moves drift to a3 (77 lines) */
    ((StgMove *)actor)->pos.x += (actor->vel_x + ((drift->random_bits >> 2) & 3));
    ((StgMove *)actor)->pos.y += (actor->vel_y + ((drift->random_bits >> 4) & 3));
    ((StgMove *)actor)->pos.z += actor->vel_z;
    if (actor->f09 == 0) {
        ((St17SpriteRec *)actor)->u = St17_drift_alternate_frame_u[0];
        ((St17SpriteRec *)actor)->v = St17_drift_alternate_frame_v[0];
        return;
    }
    colour_index = drift->frame_count & 0x1E;
    ((St17SpriteRec *)actor)->u = St17_drift_alternate_frame_u[colour_index];
    ((St17SpriteRec *)actor)->v = St17_drift_alternate_frame_v[colour_index];
    drift->frame_count = drift->frame_count + 1;
}

/* When the word at +0xBC has any of the mask 0x0A000000 set, sets the mask 0x01 of byte 0 of sub_bytes. Otherwise: when f03 is 0 or 1
 * and either f0C is 0 with pos.x below the halfword at sub_bytes + 0xA or f0C is 1 with pos.x above it, sets that mask too; then, whether
 * or not it did, calls Nearobj_append_single(&pos, 0x40, 0, 0x8000, f01, rec + 0xBC, (halfword at sub_bytes + 0xC) | 0x04000000, 0, (f0E != 0) << 7).
 * In both cases it then clears the word at +0xBC, and sets the mask 0x01 of byte 0 of sub_bytes when Contact_probe_actor(obj) is nonzero. */
void St17_check_kind_07_drift_contact(StgRec *obj, u8 *sub_bytes) {
    u8 *effect_word_bytes;
    s32 shape_flag; /* computed up front, as the original does, as a local so cc1 keeps the sltu/sll pair */
    s32 side;
    s32 kind;

    if (((St17SpriteRec *)obj)->hit_flags & 0x0A000000) {
        ((StgDrift *)sub_bytes)->flags = ((StgDrift *)sub_bytes)->flags | 1;
    } else {
        shape_flag = (u32)(*(s8 *)&obj->f0E != 0) << 7;
        kind = obj->f03;
        if (kind >= 0) { /* nested, not `>= 0 && < 2`: cc1 would fold the range test into one unsigned compare */
            if (kind < 2) {
                side = obj->f0C;
                /* NEEDED (formlint plain variants): reread obj->pos.x x2 cached in a new local of
                 * the field's own type: 15 differing lines.
                 */
                if ((side == 0 && obj->pos.x < ((StgDrift *)sub_bytes)->x_bound)
                    || (side == 1 && obj->pos.x > ((StgDrift *)sub_bytes)->x_bound)) {
                    ((StgDrift *)sub_bytes)->flags = ((StgDrift *)sub_bytes)->flags | 1;
                }
            }
        }
        effect_word_bytes = (u8 *)obj + 0xBC; /* PS1-layout */
        Nearobj_append_single((u8 *)&obj->pos, 0x40, 0, 0x8000, obj->f01, effect_word_bytes, ((StgDrift *)sub_bytes)->near_value | 0x04000000, 0, shape_flag);
    }
    ((St17SpriteRec *)obj)->hit_flags = 0;
    if (Contact_probe_actor((u8 *)obj) != 0) {
        ((StgDrift *)sub_bytes)->flags = ((StgDrift *)sub_bytes)->flags | 1;
    }
}

void Hit_queue_target(u8 *rec);
extern u32 St17_aimed_shot_handlers[];

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C.
 * Calls the handler St17_aimed_shot_handlers[f08] with the record, then Hit_queue_target on it. */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    PS1_FN(StgFn, St17_aimed_shot_handlers[((StgRec *)h)->f08])((StgRec *)h);
    Hit_queue_target((u8 *)h);
}

extern s8 D_800B56B7[], D_800B56B8[];
extern u8 St17_aimed_shot_collision_bounds[];
void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

typedef struct { s32 a, b, c, d; } St17P16; /* four words copied as one unit */
PS1_LAYOUT(St17P16, 16);

/* Set-up step of a record: builds a rotation (vx from f66 when bit 6 of f03 is set, else from Camera_get_shot_pitch; vy from f64) plus random
 * jitter whose range depends on f03 bit 6 and D_800B56B8[0], builds the matrix at +0x8C (RotMatrixYXZ, ScaleMatrix), turns the vector (0,
 * 0, -0x1000) with it (ApplyMatrix) into the velocity words f44/f46/f48 (scaled by 0xF/2 when bit 6 of f03 is clear and D_800B56B7[0] >= 3,
 * else by 0x19/4), copies the high halfwords of the fixed-point words into pos, sets fB4 = 0x02808080, calls Table_lookup_entry_stage, sets f0B with
 * Weapon_get_slot_range, advances f08, calls Stg_near_obj_register and Sound_queue_command_at(0x120, &pos). */
void Stg_shot_init(StgRec *r) {
    SVECTOR rot;
    VECTOR vec;
    MATRIX *mtx;
    s32 x;
    s32 y;
    s32 z;

    r->f00 |= 6;
    r->f06 |= 0x20;
    r->fC4 = 0;
    ((St17ModelRec *)r)->fC8 = 0;
    r->f78 = PS1_A(St17_aimed_shot_collision_bounds);
    if (r->f03 & 0x40) {
        rot.vx = r->f66;
    } else {
        Nearobj_mask_clear(r->f0D);
        rot.vx = Camera_get_shot_pitch();
    }
    rot.vy = r->f64 & 0xFFF;
    rot.vz = 0;
    if (r->f03 & 0x40) {
        rot.vx += ((rand() & 7) - 4) * 2;
        rot.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (D_800B56B8[0]) {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    mtx = &((St17ModelRec *)r)->mtx;
    RotMatrixYXZ(&rot, mtx);
    vec.vy = 0x1000;
    vec.vz = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mtx, &vec);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mtx, &rot, &vec);
    if (!(r->f03 & 0x40) && D_800B56B7[0] >= 3) {
        r->vel_x = (u32)(vec.vx * 0xF) >> 1; /* each vec word read in both arms: a local changes 14 lines, 1032 -> 1012 B (formlint) */
        r->vel_y = (u32)(vec.vy * 0xF) >> 1; /* a local: 24 lines, 1004 B */
        r->vel_z = (u32)(vec.vz * 0xF) >> 1; /* a local: 22 lines, 1008 B */
    } else {
        r->vel_x = (u32)(vec.vx * 0x19) >> 2;
        r->vel_y = (u32)(vec.vy * 0x19) >> 2;
        r->vel_z = (u32)(vec.vz * 0x19) >> 2;
    }
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f7C = 0;
    if (r->f03 & 0x40) {
        r->f1C += r->vel_x * 0x1C0;
        r->f20 += r->vel_y * 0x1C0;
        r->f24 += r->vel_z * 0x1C0;
    }
    x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
    y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
    r->pos.x = x;
    ((St17ModelRec *)r)->fAC = x;
    r->pos.y = y;
    r->fAE = y;
    r->pos.z = z;
    r->fB0 = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = r->pos;
    r->fB4 = 0x02808080;
    r->f02 = 0x82;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f02 = 0x2E;
    r->f0B = Weapon_get_slot_range(Player_work, 2);
    r->f08++;
    Stg_shot_fx_spawn(r, 0);
    Stg_near_obj_register(r);
    Sound_queue_command_at(0x120, &r->pos);
}

/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * When Contact_probe_and_damage(r, 0) is nonzero or f7C is nonzero: calls Pool_defer_class60_free(r) if f03 has the mask
 * 0x40, else Pool_defer_child_effect_free(r), then Stg_shot_fx_spawn(r, 1), and returns. Otherwise copies f1C to f34,
 * f20 and f24 to the words at +0x38 and +0x3C, f28 to f40 and pos to the StgPos at +0x2C, then
 * post-decrements f0B. When its old value was nonzero, adds f44, f46 and f48 (sign-extended,
 * shifted left by 8) to f1C, f20 and f24, copies their high halfwords to pos.x, pos.y and pos.z and
 * to fAC, fAE and fB0, and calls Stg_near_obj_register(r). When it was 0, calls Pool_defer_class60_free(r) if
 * f03 has the mask 0x40, else Pool_defer_child_effect_free(r), and returns. */
void Stg_update_aimed_shot(StgRec *r) {
    u32 x;
    u32 y;
    u32 z;

    if ((Contact_probe_and_damage((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
        } else {
            Pool_defer_child_effect_free((u8 *)r);
        }
        Stg_shot_fx_spawn(r, 1);
        return;
    }
    r->f34 = r->f1C;
    ((StgMove *)r)->fix2.y = r->f20;
    ((StgMove *)r)->fix2.z = r->f24;
    r->f40 = r->f28;
    ((StgMove *)r)->pos2 = r->pos;
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
        y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
        z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
        r->pos.x = x;
        ((St17ModelRec *)r)->fAC = x;
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
            return;
        }
        Pool_defer_child_effect_free((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with Nearobj_append_pair. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (Weapon_get_slot_hit_value(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* Nearobj_append_pair copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = Weapon_get_slot_hit_value(Player_work, 2);
    rel_pos[0] = obj->pos.x * 2 - (u16)((StgMove *)obj)->pos2.x;
    rel_pos[1] = obj->pos.y * 2 - (u16)((StgMove *)obj)->pos2.y;
    rel_pos[2] = obj->pos.z * 2 - (u16)((StgMove *)obj)->pos2.z;
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
void Stg_shot_fx_spawn(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->vel_x; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->vel_y; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->vel_z; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

extern u32 St17_spark_emission_kinds[];

/* Calls the handler St17_spark_emission_kinds[f3] with the record. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St17_spark_emission_kinds[fx->f3])(fx);
}

extern u8 St17_twelve_frame_fade_frame_bytes_22[12]; /* 6 pairs of bytes; St17_twelve_frame_fade_frame_bytes_23 is the second byte of the first pair */
extern u8 St17_twelve_frame_fade_frame_bytes_23[11];

/* Runs effect phase 0 for twelve ticks. Advances the frame pair every two
 * ticks, jitters the two position lanes, expands the effect and fades its
 * packed colour. Releases the effect on the next tick. */
void St17_step_twelve_frame_fade(StgFx *effect) {
    s32 frame_pair;
    s8 pair_index; /* NEEDED: s32 changes 19 listing lines. */
    u32 tick;

    if (effect->f08 == 0) {
        effect->f14 = 0x3D48000E;
        effect->f18 = 0x2E808080;
        effect->flag |= 2;
        /* these two table reads are overwritten by the first step below but stay for the match: deleting them changes 26 lines */
        effect->f22 = St17_twelve_frame_fade_frame_bytes_22[0];
        effect->f23 = St17_twelve_frame_fade_frame_bytes_23[0];
        effect->f24 = 0x60;
        effect->f0C = 0;
        effect->f0D = 0;
        effect->f08++;
    }
    tick = effect->f0C;
    if ((s8)tick < 0xC) {
        frame_pair = (s8)tick >> 1;
        pair_index = frame_pair % 6;
        effect->f0D = pair_index;
        effect->f22 = St17_twelve_frame_fade_frame_bytes_22[pair_index * 2];
        effect->f23 = St17_twelve_frame_fade_frame_bytes_23[(s8)effect->f0D * 2];
        /* the u16 views of f1E and f20 are matching forms (unsigned halfword operand) */
        effect->f1E = ((u16)effect->f1E - 6) - (rand() & 7);
        effect->f20 = (u16)effect->f20 + 0xC + (rand() & 7);
        effect->f0C++;
        effect->f24 += 2;
        effect->f18 += 0xFFF7F7F8;
        return;
    }
    Pool_release_small_effect((u8 *)effect);
}

/* Emits a spark below the anchor (the PS1 address at +0x44) every fifth tick, like St17_emit_sparks_negative_x.
 * One random value gives x and z a signed 9-bit offset and y +0x301..+0x400 (down). Releases at tick 41. */
void St17_emit_sparks_below(StgFx *emitter) {
    StgFx *spark;
    StgPos *position;
    u32 random_bits;
    s16 random_half;
    s16 dx; /* s16 like the StgPos coordinates they offset (as s32: 7 differing lines) */
    s16 dz;

    if ((s8)emitter->f0E % 5 == 0) {
        spark = (StgFx *)Pool_take_small_effect();
        if (spark != NULL) {
            spark->flag = 5;
            spark->kind = 0x80;
            spark->f3 = 0x41;
            spark->f0D = 2;
            spark->pos = *PS1_P(StgPos, *(u32 *)((u8 *)emitter + 0x44) /* PS1-layout */);
            position = &spark->pos;
            random_bits = rand();
            random_half = random_bits;
            dx = (random_half >> 2) & 0x1FF;
            if (!(random_bits & 1)) {
                dx = -dx;
            }
            dz = (random_half >> 6) & 0x1FF;
            if (!((random_half >> 4) & 1)) {
                dz = -dz;
            }
            position->x += dx;
            position->y += 0x400 - ((random_half >> 8) & 0xFF);
            position->z += dz;
        }
    }
    emitter->f0E++;
    if ((s8)emitter->f0E == 0x29) {
        Pool_release_small_effect((u8 *)emitter);
    }
}

/* The attachment writer supplies the PS1 address of an anchor point. */
typedef struct {
    u8 pad00[0x44];
    u32 anchor;
} St17SparkEmitter;
PS1_LAYOUT(St17SparkEmitter, 0x48);
STATIC_ASSERT(STG_OFF(St17SparkEmitter, anchor) == 0x44, st17_spark_anchor_off);

/* Emits a spark on the negative-X side of the anchor every fifth tick.
 * One random value supplies the three offsets. Releases at tick 41. */
void St17_emit_sparks_negative_x(StgFx *emitter) {
    StgFx *spark;
    StgPos *position;
    u32 random_bits;
    s16 random_half; /* NEEDED: s32 changes 14 lines and shrinks 412 to 400 B. */
    s32 dx;
    s32 dy;
    s32 dz;

    if ((s8)emitter->f0E % 5 == 0) {
        spark = (StgFx *)Pool_take_small_effect();
        if (spark != NULL) {
            spark->flag = 5;
            spark->kind = 0x80;
            spark->f3 = 0x41;
            spark->f0D = 2;
            spark->pos = *PS1_P(StgPos, ((St17SparkEmitter *)emitter)->anchor);
            position = &spark->pos; /* set before rand(): the original keeps it in a register across the call */
            random_bits = rand();
            random_half = random_bits;
            if (random_bits & 1) {
                dx = ((random_bits >> 2) & 0xFF) | 0xFD00;
            } else {
                dx = -0x300 - (random_bits << 0x15 >> 0x17);
            }
            if ((random_half >> 4) & 1) {
                dy = 0x180 - ((random_half >> 6) & 0xFF);
            } else {
                dy = ((random_half >> 6) & 0xFF) - 0x180;
            }
            if ((random_half >> 8) & 1) {
                dz = 0x100 - ((random_half >> 10) & 0xFF);
            } else {
                dz = (random_half >> 10) | 0xFF00;
            }
            position->x += dx;
            position->y += dy;
            position->z += dz;
        }
    }
    emitter->f0E++;
    if ((s8)emitter->f0E == 0x29) {
        Pool_release_small_effect((u8 *)emitter);
    }
}

/* Emits a spark on the positive-X side of the anchor every fifth tick.
 * One random value supplies the three offsets. Releases at tick 41. */
void St17_emit_sparks_positive_x(StgFx *emitter) {
    StgFx *spark;
    StgPos *position;
    u32 random_bits;
    s16 random_half; /* NEEDED: s32 changes 14 lines and shrinks 412 to 400 B. */
    s32 dx;
    s32 dy;
    s32 dz;

    if ((s8)emitter->f0E % 5 == 0) {
        spark = (StgFx *)Pool_take_small_effect();
        if (spark != NULL) {
            spark->flag = 5;
            spark->kind = 0x80;
            spark->f3 = 0x41;
            spark->f0D = 2;
            spark->pos = *PS1_P(StgPos, ((St17SparkEmitter *)emitter)->anchor);
            position = &spark->pos; /* set before rand(): the original keeps it in a register across the call */
            random_bits = rand();
            random_half = random_bits;
            if (random_bits & 1) {
                dx = 0x300 - ((random_bits >> 2) & 0xFF);
            } else {
                dx = (random_bits << 0x15 >> 0x17) + 0x300;
            }
            if ((random_half >> 4) & 1) {
                dy = 0x180 - ((random_half >> 6) & 0xFF);
            } else {
                dy = ((random_half >> 6) & 0xFF) - 0x180;
            }
            if ((random_half >> 8) & 1) {
                dz = 0x100 - ((random_half >> 10) & 0xFF);
            } else {
                dz = (random_half >> 10) | 0xFF00;
            }
            position->x += dx;
            position->y += dy;
            position->z += dz;
        }
    }
    emitter->f0E++;
    if ((s8)emitter->f0E == 0x29) {
        Pool_release_small_effect((u8 *)emitter);
    }
}

/* Emits a spark on the negative-Z side of the anchor (the PS1 address at +0x44) every fifth tick, like St17_emit_sparks_below.
 * One random value gives x and y a signed 9-bit offset and z -0x280..-0x181. Releases at tick 51. */
void St17_emit_sparks_negative_z(StgFx *emitter) {
    StgFx *spark;
    StgPos *position;
    u32 random_bits;
    s16 random_half;
    s16 dx; /* s16 like the StgPos coordinates they offset (as s32: 19 differing lines) */
    s16 dy;

    if ((s8)emitter->f0E % 5 == 0) {
        spark = (StgFx *)Pool_take_small_effect();
        if (spark != NULL) {
            spark->flag = 5;
            spark->kind = 0x80;
            spark->f3 = 0x41;
            spark->f0D = 2;
            spark->pos = *PS1_P(StgPos, *(u32 *)((u8 *)emitter + 0x44) /* PS1-layout */);
            position = &spark->pos;
            random_bits = rand();
            random_half = random_bits;
            dx = (random_half >> 2) & 0x1FF;
            if (!(random_bits & 1)) {
                dx = -dx;
            }
            dy = (random_half >> 6) & 0x1FF;
            if (!((random_half >> 4) & 1)) {
                dy = -dy;
            }
            position->x += dx;
            position->y += dy;
            position->z += ((random_half >> 8) & 0xFF) - 0x280;
        }
    }
    emitter->f0E++;
    if ((s8)emitter->f0E == 0x33) {
        Pool_release_small_effect((u8 *)emitter);
    }
}

extern u32 St17_flash_and_sphere_kinds[];

/* Calls the handler St17_flash_and_sphere_kinds[f3] with the record. */
void Stg_dispatch_subtype_b(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St17_flash_and_sphere_kinds[fx->f3])(fx);
}

extern u32 St17_screen_flash_states[];

/* Runs the state handler of a stage record: calls the function that the table St17_screen_flash_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St17_dispatch_screen_flash(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_screen_flash_states[obj->f08])(obj);
}

/* Twelve interleaved frame pairs. The second linker label starts at byte 1. */
extern u8 St17_screen_flash_frame_bytes_22[12 * 2];
extern u8 St17_screen_flash_frame_bytes_23[12 * 2 - 1];
/* One slot's x/z offset (St17_screen_flash_joint_offsets, indexed by f0D - 1), turned by the slot's matrix. */
typedef struct {
    u16 x;
    u16 z;
} St17FxOffset;
PS1_LAYOUT(St17FxOffset, 4);
extern St17FxOffset St17_screen_flash_joint_offsets[];

/* The kind 0x4F parent uses the class 0x20 joint layout from
 * Actor_joint_pose_build. Its kind 0x1A children use slots 1 through 3. */
typedef struct {
    u8 pad0[0x180];
    StgPos joint_pos[4];
    u8 pad1A0[0x48];
    MATRIX joint_mtx[4];
} St17FlashParentPose;
PS1_LAYOUT(St17FlashParentPose, 0x268);
STATIC_ASSERT(STG_OFF(St17FlashParentPose, joint_pos) == 0x180, st17_flash_parent_joint_pos_off);
STATIC_ASSERT(STG_OFF(St17FlashParentPose, joint_mtx) == 0x1E8, st17_flash_parent_joint_mtx_off);

/* Initializes the kind 0x1A effect before its screen flash.
 * Rotates the selected offset by the parent joint's matrix and adds the joint position.
 * The joint number (1 through 3) sets the delay before state 1 starts the flash. */
void St17_init_type_1A_screen_flash(StgRec *rec)
{
    StgFx *fx = (StgFx *)rec;
    St17FlashParentPose *parent;
    SVECTOR offset;
    StgPos joint_pos;
    VECTOR rotated;
    MATRIX joint_mtx;

    fx->f08 = 1;
    fx->f0E = 2;
    fx->f0F = 0;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0;
    fx->f18 = 0x2E404040;
    fx->f14 = 0x3D080029;
    fx->mask |= 0x20;
    fx->f22 = St17_screen_flash_frame_bytes_22[fx->f0F * 2]; /* NEEDED: f0F reread for both bytes; one u8 local costs 12 lines, 476 -> 472 B (formlint) */
    fx->f23 = St17_screen_flash_frame_bytes_23[fx->f0F * 2];
    fx->f24 = 0x30;
    parent = (St17FlashParentPose *)Nearobj_lookup_id((s8)fx->f0C);
    joint_mtx = parent->joint_mtx[(s8)fx->f0D];
    offset.vx = St17_screen_flash_joint_offsets[(s8)fx->f0D - 1].x;
    offset.vy = 0;
    offset.vz = St17_screen_flash_joint_offsets[(s8)fx->f0D - 1].z;
    ApplyMatrix(&joint_mtx, &offset, &rotated);
    joint_pos = parent->joint_pos[(s8)fx->f0D];
    rotated.vx += joint_pos.x;
    rotated.vy += joint_pos.y;
    rotated.vz += joint_pos.z;
    fx->f1C = rotated.vx;
    fx->f1E = rotated.vy;
    fx->f20 = rotated.vz;
    fx->f28 = (s8)fx->f0D * 10 + 0xA0;
}

/* Counts down the delay, then starts the four-tick screen flash. */
void St17_wait_for_screen_flash(StgRec *effect) {
    u32 timer;

    timer = effect->f28 - 1;
    effect->f28 = timer;
    if (timer == 0) {
        effect->f08 = 2;
        effect->f28 = 4;
    }
}

void St17_draw_screen_flash(u8);

/* Draws a full-screen tile whose brightness falls with the countdown,
 * then advances to the next effect state. */
void St17_step_screen_flash(StgRec *effect) {
    u32 timer;

    /* NEEDED (formlint plain variants): reread effect->f28 x2 cached in a new local of the field's own
     * type: 18 differing lines.
     */
    St17_draw_screen_flash((u8)effect->f28);
    timer = effect->f28 - 1;
    effect->f28 = timer;
    if (timer == 0) {
        effect->f08 = 3;
        effect->f00 |= 2;
    }
}

/* Advances the flash frame pair every two ticks and widens the quad each tick.
 * Frame 2 changes its colour word. Frame 11 advances to the release step. */
void St17_step_screen_flash_frames(StgRec *effect) {
    StgFx *fx = (StgFx *)effect;
    u32 timer;
    u8 frame; /* NEEDED: widening to u32 or s32 changes one instruction (formlint). */

    timer = fx->f0E - 1;
    fx->f0E = timer;
    if (((u32)timer << 0x18) == 0) {
        fx->f0E = 2;
        frame = fx->f0F + 1;
        fx->f0F = frame;
        fx->f22 = St17_screen_flash_frame_bytes_22[((s32)((u32)frame << 0x18)) >> 0x17];
        fx->f23 = St17_screen_flash_frame_bytes_23[(s8)fx->f0F * 2];
        if (fx->f0F == 2) {
            fx->f18 = 0x2E808080;
        }
        fx->f14 = 0x3D480009;
    }
    fx->f24 = fx->f24 + 1;
    if (fx->f0F == 0xB) {
        fx->f08 = 4;
    }
}

/* Decrements f0E; when it reaches 0, calls Pool_release_small_effect(obj). */
void St17_screen_flash_countdown_free(StgRec *obj) {
    u32 timer;

    timer = obj->f0E - 1;
    obj->f0E = timer;
    if (((u32)timer << 0x18) == 0) {
        Pool_release_small_effect((u8 *)obj);
    }
}

extern u32 St17_timed_sphere_states[];

/* Runs the state handler of a stage record: calls the function that the table St17_timed_sphere_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St17_dispatch_timed_sphere_effect(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_timed_sphere_states[obj->f08])(obj);
}

/* Seeds packet fields and the initial timer for the twelve-quad
 * sphere effect. Keeps the original variant and derives its delay. */
void St17_init_timed_sphere_effect(StgRec *record) {
    StgFx *effect = (StgFx *)record;

    effect->f08 = 1;
    effect->f18 = 0x2EC0C0C0;
    effect->f14 = 0x3D08002E;
    effect->f0E = 0x10;
    effect->f22 = 0xE0;
    effect->f09 = 0;
    effect->f0A = 0;
    effect->f0F = 0;
    effect->f23 = 0x60;
    effect->f0B = effect->f0D;
    effect->f0D = (s8)effect->f0D * 6 + 8;
}

/* A 2-byte entry of the table at 0x28 of the record (PS1-layout, 12 entries). */
typedef struct {
    u8 a;           /* 0x00 */
    u8 b;           /* 0x01 */
} Stg113C84Slot;
PS1_LAYOUT(Stg113C84Slot, 2);

/* Decrements f0D; only when it reaches 0: sets f08 = 2 and ORs kind with 2. When D_800C4C50 is not
 * 7 it takes ang = ((rand() & 0xF) + 0x10) << 6, h = ((rand() & 7) + 0xD) << 7, dy = rsin(h) * 0x4B
 * >> 8, a radius of rcos(h) * 0x4B >> 8 and f24 = 0x32; otherwise ang = (rand() & 0x1F) << 6, h =
 * ((rand() & 7) + 0xC) << 7, scale 0x19 with >> 6 and f24 = 0x64. Then with t = Nearobj_lookup_id(f0C):
 * f1C = t.pos.x + (rcos(ang) * radius >> 0xC), f20 = t.pos.z + (rsin(ang) * radius >> 0xC), f1E =
 * t.pos.y + dy; fills the 12 two-byte entries at +0x28 with (rand() & 0x1F, (rand() & 7) + 0xC);
 * then, when f0B has the mask 0x01, calls Sound_queue_command(0xA4, 0, 0) if rand() & 1 is nonzero, else
 * (0xA5, 0, 0); when it lacks that mask, calls Sound_queue_command(0xA4, 0, 0) if (rand() & 0xF) is 0. */
void St17_activate_delayed_random_effect(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    StgMove *t;
    Stg113C84Slot *slot;
    u32 i;
    s32 ang;
    u32 dy;
    u32 cnt;
    u32 h; /* one variable for the angle and then the horizontal radius, built in steps: a single expression takes the value through v0 first */

    slot = (Stg113C84Slot *)((u8 *)fx + 0x28); /* PS1-layout */
    cnt = fx->f0D - 1;
    fx->f0D = cnt;
    if (((u32)cnt << 0x18) == 0) { /* the original tests the shifted byte (sll 24), not a masked compare */
        fx->f08 = 2;
        fx->flag |= 2;
        /* the redundant scene condition is kept: its plain equivalent D_800C4C50 != 7 changes eight lines */
        if ((D_800C4C50 == 5) || (D_800C4C50 != 7)) {
            ang = (u32)((rand() & 0xF) + 0x10) << 6;
            h = rand() & 7;
            h += 0xD;
            h <<= 7;
            dy = (u32)(rsin(h) * 0x4B) >> 8;
            h = (u32)(rcos(h) * 0x4B) >> 8;
            fx->f24 = 0x32;
        } else {
            ang = (u32)(rand() & 0x1F) << 6;
            h = rand() & 7;
            h += 0xC;
            h <<= 7;
            dy = (u32)(rsin(h) * 0x19) >> 6;
            h = (u32)(rcos(h) * 0x19) >> 6;
            fx->f24 = 0x64;
        }
        t = (StgMove *)Nearobj_lookup_id(*(s8 *)&fx->f0C);
        fx->f1C = *(u16 *)&t->pos.x + (rcos(ang) * (s16)h >> 0xC);
        fx->f20 = *(u16 *)&t->pos.z + (rsin(ang) * (s16)h >> 0xC);
        fx->f1E = *(u16 *)&t->pos.y + dy;
        for (i = 0; i < 0xC; i++) {
            slot[i].a = rand() & 0x1F;
            slot[i].b = (rand() & 7) + 0xC;
        }
        if (fx->f0B & 1) {
            if (rand() & 1) {
                Sound_queue_command(0xA4, 0, 0);
            } else {
                Sound_queue_command(0xA5, 0, 0);
            }
        } else if (!(rand() & 0xF)) {
            Sound_queue_command(0xA4, 0, 0);
        }
    }
}

void St17_draw_sphere_quads(StgFx *, s32, s32);

/* Moves and expands the sphere effect while updating its packet color.
 * Advances to the release phase when the timer expires. */
void St17_step_sphere_effect_expansion(StgRec *record) {
    StgFx *effect = (StgFx *)record;
    s32 delta_z;
    s32 extent;
    s32 shade_tick;
    s32 ticks_left;
    s32 shade;
    s32 color;

    effect->f1C = (u16)effect->f1C + (rcos(0) * 0xA >> 0xC);
    delta_z = rsin(0) * 0xA >> 0xC;
    extent = effect->f0D;
    extent = extent + 1;
    shade_tick = (u8)effect->f0F; /* the original loads f0F zero-extended (lbu), as St17_step_sphere_effect_release */
    shade_tick = shade_tick + 1;
    effect->f20 = (u16)effect->f20 + delta_z;
    effect->f0E = effect->f0E - 1;
    ticks_left = (s8)effect->f0E; /* the original sign-extends the counter (sll/sra 24) before scaling; without the cast it differs by 3 lines and the function shrinks from 244 to 240 bytes */
    shade = ticks_left * 0xC;
    /* term order kept: other orders of the same sum put the constant on a different term or swap the shifts (2 to 17 differing lines) */
    color = 0x2E000000 + (ticks_left * 0xC0000) + (ticks_left * 0xC00) + shade;
    effect->f18 = color;
    effect->f0D = extent;
    effect->f0F = shade_tick;
    effect->f24 = (u16)effect->f24 + 8;
    St17_draw_sphere_quads(effect, color, shade);
    if ((s8)effect->f0E == 0) {
        effect->f08 = 3;
        effect->flag &= 0xFD;
    }
}

/* Moves and expands the sphere effect, then releases its record when
 * the final countdown reaches zero. */
void St17_step_sphere_effect_release(StgRec *record) {
    StgFx *effect = (StgFx *)record;
    s32 delta_z;
    s32 extent;
    s32 ticks_left;

    effect->f1C = (u16)effect->f1C + (rcos(0) * 0xA >> 0xC);
    /* delta_z is evaluated here: inlining it moves the rsin call after the counter loads, changes 31 listing lines and grows the function from 164 to 188 bytes */
    delta_z = rsin(0) * 0xA >> 0xC;
    /* load and add kept as separate statements: folding either into one expression changes 4 lines of the schedule */
    extent = effect->f0D;
    extent = extent + 1;
    ticks_left = (u8)effect->f0F; /* the original loads f0F zero-extended (lbu); without the cast it differs by 1 line */
    ticks_left = ticks_left - 1;
    effect->f20 = (u16)effect->f20 + delta_z;
    effect->f0D = extent;
    effect->f0F = ticks_left;
    St17_draw_sphere_quads(effect, extent, ticks_left);
    if (effect->f0F == 0) {
        Pool_release_small_effect((u8 *)effect);
    }
}


/* Emits 12 flat quads (one primitive each) around the effect's centre: the angle pairs of the table at +0x28 pick a point on a sphere of
 * radius 0x64 + 2 * f0D, the colour is f0F * 6 in all three bytes, and the texture word depends on the scene byte D_800C4C50 (7: +0x82, else +0x50).
 * FUNCTIONAL: 472 B against the 496 B of the original; the original holds a zero in a spare register (ORed into the two uv/clut words)
 * and spills the table pointer. The scene test is a switch (case 5 shares the default arm), as the asm compares 5, then 7. */
#ifdef NON_MATCHING
void St17_draw_sphere_quads(StgFx *fx, s32 a1, s32 a2) {
    u8 *ang;
    u32 *packet;
    StgPos pos;
    u32 i;
    u32 c;
    s32 radius;
    s32 sy;
    s16 h;
    u32 a;
    u32 b;

    PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
    ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
    c = (u8)(fx->f0F * 6);
    radius = (s8)fx->f0D * 2 + 0x64;
    i = 0;
    do {
        a = ang[(i & 0xFF) * 2 + 1] << 7;
        sy = rsin(a) * radius >> 12;
        h = rcos(a) * radius >> 12;
        b = ang[(i & 0xFF) * 2] << 7;
        pos.x = fx->f1C + (rcos(b) * h >> 12);
        pos.z = fx->f20 + (rsin(b) * h >> 12);
        pos.y = fx->f1E + sy;
        PC_HOOK(key_part, i);
        packet = Effect_take_sprite_primitive();
        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
        packet[3] = 0x3D480040;
        packet[5] = 0x4E005F;
        packet[7] = 0x1F40;
        packet[9] = 0x1F5F;
        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
        switch (D_800C4C50) {
        case 5:
        default:
            packet[6] = (s8)fx->f0D + 0x50;
            break;
        case 7:
            packet[6] = (s8)fx->f0D + 0x82;
            break;
        }
        i++;
        packet[8] = 0;
    } while ((i & 0xFF) < 0xC);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_draw_sphere_quads);
#endif

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* Queues the full-screen semitransparent tile and its draw mode for
 * St17_step_screen_flash. Shade sets the grey level in steps of 32.
 * The primitives advance the scratchpad cursor at 0x70 by 0x50 bytes. */
void St17_draw_screen_flash(u8 shade) {
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;
    u8 *base;
    s32 grey;

    grey = shade << 5;
    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->b0 = tile->g0 = tile->r0 = grey; /* chained: setRGB0(tile, grey, grey, grey) is 12 differing lines */
    tile->code |= 2;
    base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    dm = (DR_MODE *)(base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x2F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}

extern u32 St17_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St17_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_anim_handlers[obj->f08])(obj);
}

extern u32 St17_anim_scripts[]; /* the animation script addresses */
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);

/* Sets script and entry to St17_anim_scripts[script_id] (byte +3), entry_ticks to the byte at +2 of that
 * entry, ticks_shown to 0 and cur_image to the address D_800AD168 + 2 * (byte +0 + (byte +1 << 8))
 * of the script's first entry. Calls Pool_defer_classC0_free(h) when Stg_anim_advance returns nonzero; always
 * sets f08 = 1. */
void Stg_anim_start(StgRec *h) {
    ((StgAnim *)h)->script = ((StgAnim *)h)->entry = St17_anim_scripts[((StgAnim *)h)->script_id];
    ((StgAnim *)h)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)h)->entry)->dur;
    ((StgAnim *)h)->ticks_shown = 0;
    ((StgAnim *)h)->cur_image = PS1_A(D_800AD168) + (PS1_P(StgAnimCmd, ((StgAnim *)h)->script)->lo + ((u32)PS1_P(StgAnimCmd, ((StgAnim *)h)->script)->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)h) != 0) {
        Pool_defer_classC0_free((u8 *)h);
    }
    ((StgAnim *)h)->mode = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Increments f0D; when f0C < f0D (both signed), calls Stg_anim_advance and, when it returns nonzero,
 * Pool_defer_classC0_free. Always then calls Stg_anim_palette_step. */
void Stg_anim_update(StgRec *obj) {
    obj->f0D++;
    if (obj->f0C < obj->f0D) {
        if (Stg_anim_advance((StgAnim *)obj)) {
            Pool_defer_classC0_free((u8 *)obj);
        }
    }
    Stg_anim_palette_step((StgAnim *)obj);
}

extern u16 St17_anim_palette_bases[];
extern u16 St17_anim_palette_counts[];
extern u16 St17_anim_palette_fades[];

/* Per-frame step of an animation slot (called by Stg_anim_update): the script number (byte +3) selects a row of three halfwords in St17_anim_palette_bases: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by ticks_shown of entry_ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (Memory_copy_blocks32), only when the tick ticks_shown is 0. */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 sprite_palette_anim.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St17_anim_palette_bases[a->script_id * 3];
    s32 fade = St17_anim_palette_fades[a->script_id * 3];
    s32 n = St17_anim_palette_counts[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Saves cur_image to prev_image and reads the signed control byte at +3 of the entry. When it is -1
 * and entry_ticks equals ticks_shown, returns -1 at once; when it is below -1, sets entry to script
 * + (ctl & 0x7F) * 4; when it is >= 0, advances entry by 4; when it is -1 with the ticks unequal,
 * entry is left as is. Then reloads from entry: entry_ticks = byte +2, ticks_shown = 0, cur_image =
 * D_800AD168 + 2 * (byte +0 + (byte +1 << 8)); returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

extern s8 Game_stage;
extern u32 St17_texture_node_keys[];
/* The texture animator's one-time spawn, run by Stg_texture_update while the parent's f0F is 0: takes up to five class-0xC0
 * records (a NULL take is skipped) and sets kind 1, f2 = 6, subtype f3 = 0..4, f0F = 1 and the HED node
 * f1C = Stage_hed_find_node(St17_texture_node_keys[i + base]) (base 0 in STAGE_OPENING_FLIGHT, else 5), copying mask 0x20 of f06; then
 * releases the parent (Pool_defer_classC0_free, the deferred class-0xC0 free). Same family in st02, st17 and st1e. */
void Stg_texture_spawn_set(StgRec *obj) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != STAGE_OPENING_FLIGHT) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)Pool_take_classC0_object();
        if (fx != NULL) {
            fx->kind = 6;
            fx->flag = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = St17_texture_node_keys[i + base];
            fx->hed_node = Stage_hed_find_node(key);
            if (obj->f06 & 0x20) {
                fx->mask |= 0x20;
            }
        }
    }
    Pool_defer_classC0_free((u8 *)obj);
}

s32 *Stage_node_pair_read(s32 *out, s32 node, s32 sub, s32 pair);
u8 *Table_copy_row8(u8 *dst, u32 table, s32 i);
void Table_set_row8(s32 (*table)[2], s32 row, s32 *src);
/* The Stg_texture_cycle_pair4 family (pair 4, the U bytes cycled over four cells by mask 0x18 of f0C; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st1e.
 * Calls Stage_node_pair_read(packet_info, f1C, 0, 4) and Table_copy_row8(uvs, packet_info[2], 0), increments the byte f0C
 * and with t = (f0C & 0x18) * 8 stores t + 6, t + 1, t + 0x3D and t + 0x3F into the bytes 0, 2, 4
 * and 6 of uvs, then calls Table_set_row8 on the address packet_info[2], 0 and uvs. */
void Stg_texture_cycle_pair4(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u32 timer;
    s32 u_offset;

    Stage_node_pair_read(packet_info, obj->f1C, 0, 4);
    Table_copy_row8(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    u_offset = (timer & 0x18) * 8;
    uvs[0] = u_offset + 6;
    uvs[2] = u_offset + 1;
    uvs[4] = u_offset + 0x3D;
    uvs[6] = u_offset + 0x3F;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 St17_texture_frame_cells[];
extern u8 St17_texture_frame_ticks[];

/* The Stg_texture_sequence_pair4 family (pair 4, a 14-frame U sequence on the copied row; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st1e.
 * Calls Stage_node_pair_read(packet_info, f1C, 0, 4) and Table_copy_row8(uvs, packet_info[2], 0), increments the byte
 * f0C; when (s8)f0C equals St17_texture_frame_ticks[f0D * 2], increments f0D, clears f0C and sets f0D = 0 if it
 * reached 0xE. With t = St17_texture_frame_cells[f0D * 2] * 0x30 stores t + 1, t + 0x2E, t + 1 and t + 0x2E into
 * the bytes 0, 2, 4 and 6 of uvs, then calls Table_set_row8 on the address packet_info[2], 0 and uvs. */
void Stg_texture_sequence_pair4(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u32 timer;
    s32 u_offset;

    Stage_node_pair_read(packet_info, obj->f1C, 0, 4);
    Table_copy_row8(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == St17_texture_frame_ticks[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 0xE) {
            obj->f0D = 0;
        }
    }
    u_offset = St17_texture_frame_cells[obj->f0D * 2] * 0x30;
    uvs[0] = u_offset + 1;
    uvs[2] = u_offset + 0x2E;
    uvs[4] = u_offset + 1;
    uvs[6] = u_offset + 0x2E;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 St17_texture_pair5_ticks[];

/* The Stg_texture_sequence_pair5 family (pair 5, a 5-frame sequence; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st1e.
 * Like Stg_texture_sequence_pair4 with the last argument of Stage_node_pair_read = 5, the compare against
 * St17_texture_pair5_ticks[f0D * 2] and the f0D wrap at 5. With t = St17_texture_frame_cells[f0D * 2] * 0x30 stores t + 0x2E, t
 * + 0x2E, t + 1 and t + 1 into the bytes 0, 2, 4 and 6 of uvs, then calls Table_set_row8 on the
 * address packet_info[2], 0 and uvs. */
void Stg_texture_sequence_pair5(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u32 timer;
    s32 u_offset;

    Stage_node_pair_read(packet_info, obj->f1C, 0, 5);
    Table_copy_row8(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == St17_texture_pair5_ticks[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 5) {
            obj->f0D = 0;
        }
    }
    u_offset = St17_texture_frame_cells[obj->f0D * 2] * 0x30;
    uvs[0] = u_offset + 0x2E;
    uvs[2] = u_offset + 0x2E;
    uvs[4] = u_offset + 1;
    uvs[6] = u_offset + 1;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 St17_texture_pair6_ticks[];

/* The Stg_texture_sequence_pair6 family (pair 6, a 9-frame sequence; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st1e.
 * Like Stg_texture_sequence_pair4 with the last argument of Stage_node_pair_read = 6, the compare against
 * St17_texture_pair6_ticks[f0D * 2] and the f0D wrap at 9. With t = St17_texture_frame_cells[f0D * 2] * 0x30 (kept in a byte)
 * stores t, t + 0x2F, t and t + 0x2F into the bytes 0, 2, 4 and 6 of uvs, then calls Table_set_row8
 * on the address packet_info[2], 0 and uvs. */
void Stg_texture_sequence_pair6(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u32 timer;
    /* NEEDED (formlint plain variants): local u_offset: u8 -> u32: 6 differing lines, size 224 ->
     * 220 B. local u_offset: u8 -> s32: 6 differing lines, size 224 -> 220 B.
     */
    u8 u_offset;

    Stage_node_pair_read(packet_info, obj->f1C, 0, 6);
    Table_copy_row8(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == St17_texture_pair6_ticks[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 9) {
            obj->f0D = 0;
        }
    }
    u_offset = St17_texture_frame_cells[obj->f0D * 2] * 0x30;
    uvs[0] = u_offset;
    uvs[2] = u_offset + 0x2F;
    uvs[4] = u_offset;
    uvs[6] = u_offset + 0x2F;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 St17_texture_pair7_cells[24];  /* 12 pairs of bytes: a cell number 0..35 and a duration in frames */
extern u8 St17_texture_pair7_ticks[23];  /* PS1-layout: the same table from its first duration (the symbol the original reads them through); the match needs this separate symbol */

/* The Stg_texture_sequence_pair7 family (pair 7, a 12-frame sequence that changes rows 0 and 1; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st1e.
 * Object handler: steps through the table of (cell, duration) pairs, then draws two rectangles of the 6-column cell grid (40 pixel pitch) selected by the current cell. */
void Stg_texture_sequence_pair7(StgRec *obj) {
    s32 packet_info[4];
    u8 uvs[8];
    u32 timer;
    /* NEEDED (formlint plain variants): local cell: u8 -> u32: 12 differing lines, size 432 -> 424
     * B. local cell: u8 -> s32: 16 differing lines, size 432 -> 424 B.
     */
    u8 cell;
    s32 x;
    s32 y;

    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == St17_texture_pair7_ticks[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 0xC) {
            obj->f0D = 0;
        }
    }
    cell = St17_texture_pair7_cells[obj->f0D * 2];
    x = cell % 6 * 0x28;
    y = cell / 6 * 0x28;
    Stage_node_pair_read(packet_info, obj->f1C, 0, 7);
    Table_copy_row8(uvs, packet_info[2], 0);
    uvs[0] = x + 0x23;
    uvs[2] = x + 0x26;
    uvs[4] = x + 4;
    uvs[6] = x + 1;
    uvs[1] = y + 0x54;
    uvs[3] = y + 0x67;
    uvs[5] = y + 0x54;
    uvs[7] = y + 0x67;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
    Table_copy_row8(uvs, packet_info[2], 1);
    uvs[0] = x + 0x20;
    uvs[2] = x + 0x23;
    uvs[4] = x + 7;
    uvs[6] = x + 4;
    uvs[1] = y + 0x41;
    uvs[3] = y + 0x54;
    uvs[5] = y + 0x41;
    uvs[7] = y + 0x54;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 1, (s32 *)uvs);
}

/* Empty handler; no state changes or calls. */
void func_80114D30(void) {}

void Stg_texture_spawn_set(StgRec *obj);
extern u32 St17_texture_handlers[];

/* Per-frame step of the stage's texture animator (kind 6). With f0F == 0 (the parent) it runs Stg_texture_spawn_set, which spawns up to
 * five animator records (f0F = 1, subtype f03 = 0..4, f1C = a HED node; a NULL Pool_take_classC0_object() is skipped)
 * and then frees itself; otherwise it calls the
 * subtype's handler St17_texture_handlers[f03], which rewrites the UV bytes of one pair of that node's sublist 0 (texture animation). */
void Stg_texture_update(ObjHdr *h) {
    if ((s8)((StgRec *)h)->f0F == 0) {
        Stg_texture_spawn_set((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, St17_texture_handlers[((StgRec *)h)->f03])((StgRec *)h);
}

extern u32 St17_entry_variant_states[];

/* Runs the state handler of a stage record: calls the function that the table St17_entry_variant_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St17_dispatch_entry_variant(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_entry_variant_states[obj->f08])(obj);
}

extern s32 D_800989FC;
extern u32 D_800C1C84[];
extern u32 St17_entry_variant_handlers[];

/* When f09 is 0: returns if D_800C4C48[0] is nonzero; otherwise clears the halfword at D_800C1C84,
 * ORs f06 with 0x20 and switches on the byte D_800989FC: 1, 2, 3 set f03 = 0, 1, 2; any other value
 * sets f08 = 3 and returns. Then sets f1C = 0, state = 0, f0B = 0 and increments f09. Whenever it
 * gets to the end (also when f09 was not 0) calls the handler St17_entry_variant_handlers[f03] with obj. */
void St17_select_entry_variant_and_dispatch(StgRec *obj) {
    if (obj->f09 == 0) {
        if (D_800C4C48[0] != 0) {
            return;
        }
        *(s16 *)D_800C1C84 = 0;
        obj->f06 = obj->f06 | 0x20;
        switch (*(u8 *)&D_800989FC) {
        case 1:
            obj->f03 = 0;
            break;
        case 2:
            obj->f03 = 1;
            break;
        case 3:
            obj->f03 = 2;
            break;
        default:
            obj->f08 = 3;
            return;
        }
        obj->f1C = 0;
        obj->state = 0;
        obj->f0B = 0;
        obj->f09 = obj->f09 + 1;
    }
    PS1_FN(StgFn, St17_entry_variant_handlers[obj->f03])(obj);
}

extern u32 St17_air_battle_subtypes[];

/* Calls the handler St17_air_battle_subtypes[f3] with the record. */
void Stg_dispatch_subtype_c(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St17_air_battle_subtypes[fx->f3])(fx);
}

void Sound_key_off_voice(s16 voice);
void Actor_action_flags_reset(u8 *);
extern s8 Game_work;
extern s8 D_800C1B11;

/* Switch on f09. Case 0: calls Actor_action_flags_reset on the player, sets the player's f449 = 1 and its byte
 * +0x175 = 0, calls Sound_request_mix_fade(0x10); when D_80098A58 has the mask 0x08000000 also calls
 * Moji_stop_slot(0) and Cd_enqueue_2(0, 1, 0); then Moji_start_stage_message(0, 0x10) and f09++. Case 1: when
 * D_80098A58 lacks the mask 0x08000000: calls Sound_queue_command(0x182, 0, 0) and Sound_key_off_voice(0x10),
 * sets the bytes Game_work = 0xA and D_800C1B11 = 0, f08 = 3, f09 = 0, state = 0, f0B = 0. */
void St17_show_message_10_then_play_sound_182(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->f09) {
    case 0:
        Actor_action_flags_reset((u8 *)pl);
        pl->f449 = 1;
        *((u8 *)pl + 0x175) = 0; /* PS1-layout */
        Sound_request_mix_fade(0x10);
        if (D_80098A58 & 0x08000000) {
            Moji_stop_slot(0);
            Cd_enqueue_2(0, 1, 0);
        }
        Moji_start_stage_message(0, 0x10);
        obj->f09 = obj->f09 + 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Sound_queue_command(0x182, 0, 0);
            Sound_key_off_voice(0x10);
            Game_work = 0xA;
            D_800C1B11 = 0;
            obj->f08 = 3;
            obj->f09 = 0;
            obj->state = 0;
            obj->f0B = 0;
        }
        return;
    }
}

/* Hands the record `rec` back to the 0x24-byte actor pool at Pool_classC0_records: one call of Pool_defer_classC0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St17_defer_record_24_free_5014(StgRec *rec) {
    Pool_defer_classC0_free((u8 *)rec);
}

s32 Actor_end_check(u8 *);
void Stg_spawn_linked_records(StgRec *);
extern u32 St17_air_battle_pool_record_ptr;
extern u16 D_800C0F96[];

/* Spawns the linked scene records and places the player at the
 * entry pose. Waits for the player setup check, advances the cue,
 * and sets player flags before handing off to mode 1. */
void St17_step_player_entry_pose(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->state) {
    case 0:
        Stg_spawn_linked_records(controller);
        player->pos.y = -0x5C1;
        player->pos.z = -0x100;
        player->fix.y = 0xFA3F0000;
        player->fix.z = -0x1000000;
        player->pos.x = 0;
        player->fix.x = 0;
        player->rot.z = 0;
        player->rot.x = 0;
        player->rot.y = 0x800;
        player->f00 |= 3;
        player->fBD |= 0x40;
        player->pos2 = player->pos;
        player->fix2 = player->fix;
        player->rot2 = player->rot;
        player->carry = 1;
        player->f74 = 0;
        player->carry_addr = St17_air_battle_pool_record_ptr;
        controller->state += 1;
        break;
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            controller->state += 1;
        }
        break;
    case 2:
        player->f09 += 1;
        controller->state += 1;
        break;
    case 3:
        D_800C0F96[0] = 0;
        player->fBD = (player->fBD & 0xBF) | 0x20;
        controller->f08 = 1;
        controller->f09 = 0;
        controller->state = 0;
        controller->f0B = 0;
        break;
    }
}

/* Entry mode 2 spawns the linked records and starts the player at a fixed pose.
 * Saves that pose, selects the entry script and resets the controller for its next mode. */
void St17_place_player_for_entry_mode_2(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    Stg_spawn_linked_records(controller);
    player->pos.x = 0;
    player->pos.y = -0x5C1;
    player->pos.z = -0x100;
    player->fix.x = 0;
    player->fix.y = 0xFA3F0000;
    player->fix.z = -0x1000000;
    player->rot.x = player->rot.z = 0;
    player->rot.y = 0x800;
    player->f00 |= 3;
    player->pos2 = player->pos;
    player->fix2 = player->fix;
    player->rot2 = player->rot;
    player->carry = 1;
    player->f74 = 0;
    player->carry_addr = St17_air_battle_pool_record_ptr;
    controller->f08 = 1;
    controller->f09 = 0;
    controller->state = 0;
    controller->f0B = 0;
}

/* Entry mode 3 spawns the linked records and starts the player at a fixed pose.
 * Saves that pose, selects the entry script and resets the controller for its next mode. */
void St17_place_player_for_entry_mode_3(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    Stg_spawn_linked_records(controller);
    player->pos.x = 0;
    player->pos.y = -0x5C1;
    player->pos.z = -0x100;
    player->fix.x = 0;
    player->fix.y = 0xFA3F0000;
    player->fix.z = -0x1000000;
    player->rot.x = player->rot.z = 0;
    player->rot.y = 0x800;
    player->f00 |= 3;
    player->pos2 = player->pos;
    player->fix2 = player->fix;
    player->rot2 = player->rot;
    player->carry = 1;
    player->f74 = 0;
    player->carry_addr = St17_air_battle_pool_record_ptr;
    controller->f08 = 1;
    controller->f09 = 0;
    controller->state = 0;
    controller->f0B = 0;
}
