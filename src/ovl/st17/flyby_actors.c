#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "nearobj.h"
#include "stgturn.h"
#include "scene.h"
#include "actorhelpers.h"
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
void Actor_move_by_heading(u8 *, s32, s32, s32);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Table_lookup_entry_alt(u8 *, u8 *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *rec);

/* Starts clip 1 at frame 0x2E with positive Z velocity.
 * The final motion adds to roll and accelerates toward negative X and positive Z. */
void St17_step_actor_positive_z_and_roll(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgMove *motion = (StgMove *)actor;

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    actor->prev_anim_id = actor->anim_id;
    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_alt((u8 *)actor, NULL);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* the word store, then f15E on top: both stay for the match */
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->vel_x = 0;
        actor->vel_z = 0xC0;
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0x2E);
        actor->f08++;
        break;
    case 2:
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, actor->vel_z);
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(actor);
        break;
    case 3:
        if (actor->f0C < 0x40) {
            actor->rot_z += 3;
            actor->f0C++;
        }
        if (actor->f0D < 0x3C) {
            actor->vel_x -= 8;
            actor->vel_z += 0x10;
            actor->f0D++;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, actor->vel_z);
        /* fallthrough */
    case 4:
        Actor_anim_step_pose(actor);
        Actor_pose_build_yxz((u8 *)actor);
        break;
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}

void Contact_carry_actor_pose(u8 *rec, u8 *o);
extern u32 Scene_slot_actors[];

/* Snapshots the previous transform and initializes the actor on entry.
 * Moves five units along negative X in state one and steps its animation. */
void St17_step_actor_negative_x(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgMove *motion = (StgMove *)actor;

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_alt((u8 *)actor, NULL);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* the word store, then f15E on top: both stay for the match */
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->vel_x = 0;
        actor->vel_y = 0;
        actor->vel_z = 0;
        actor->f0C = 0;
        actor->f0D = 0;
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->f08++;
        return;
    case 1:
        motion->pos.x -= 5;
        motion->fix.x = (u32)(u16)motion->pos.x << 16;
        motion->fix.y = (u32)(s32)motion->pos.y << 16;
        motion->fix.z = (u32)(s32)motion->pos.z << 16;
        Contact_carry_actor_pose(PS1_P(u8, Scene_slot_actors[2]), (u8 *)actor);
        /* fallthrough */
    case 2:
        Actor_anim_tick_b(actor);
        return;
    }
}

extern u32 St17_flyby_actor_phases[];

/* Runs the flyby movement phase, saves the transform and updates the actor model. */
void St17_step_flyby_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgMove *motion = (StgMove *)actor;

    PS1_FN(StgFn, St17_flyby_actor_phases[actor->f09])(actor);
    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    Actor_anim_step_pose(actor);
    Actor_pose_build_yxz((u8 *)actor);
}

void St17_spawn_flyby_fx_set_18(StgRec *obj);
extern u8 D_800C4C50;

/* Selects the first movement phase from the scene selector, spawning linked effects for
 * selectors 5 and 7. Sets the starting height and initializes the model and clip. */
void St17_init_flyby_actor(StgRec *actor) {
    s32 phase = 0;

    actor->f00 |= 2;
    switch (D_800C4C50) {
    case 0:
        actor->rot_z = 0x20;
        break;
    case 5:
        phase = 1;
        St17_spawn_flyby_fx_set_18(actor);
        break;
    case 7:
        phase = 2;
        St17_spawn_flyby_fx_set_18(actor);
        break;
    case 0xA:
        phase = 3;
        actor->rot_z = 0x40;
        break;
    }
    actor->pos.y = -0x1F40;
    actor->pos.x = 0;
    actor->pos.z = 0;
    actor->f09 = phase + 1;
    Table_lookup_entry_alt((u8 *)actor, &actor->f03);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
}

extern s32 D_800C4C58;
extern s16 D_800BBCF8[];

/* Bobs the flyby actor using the scratchpad phase and applies a roll from the
 * scene counter when f0C is set. */
void St17_step_flyby_bob_and_roll(StgRec *actor) {
    actor->pos.y += D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] >> 10;
    if (actor->f0C != 0) {
        actor->rot_z -= D_800BBCF8[D_800C4C58 & 0x3F] >> 10;
    }
}

extern u16 St17_flyby_roll_steps[];

/* Bobs the flyby actor using the scratchpad phase. At scene cue counts, enables or
 * clears a roll adjustment from the four-entry St17_flyby_roll_steps table. */
void St17_step_flyby_bob_and_rock(StgRec *actor) {
    u32 scratch_phase;

    switch (D_800C4C58) {
    case 0x28:
    case 0x46:
    case 0xA:
        actor->f0C = actor->f0C + 1;
        break;
    case 0x5A:
    case 0x3C:
    case 0x19:
        actor->f0C = 0;
        break;
    }
    scratch_phase = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    actor->pos.y += D_800BBCF8[scratch_phase & 0x3F] >> 10;
    if (actor->f0C != 0) {
        actor->rot_z += St17_flyby_roll_steps[scratch_phase & 3];
    }
}

/* Changes roll while the actor starts moving along X. Doubles the X step
 * when the turn ends. */
void St17_step_flyby_right_turn(StgRec *actor) {
    if (D_800C4C58 < 0x18) {
        actor->rot_z -= 4;
        return;
    }
    if (D_800C4C58 < 0x38) {
        actor->rot_z += 6;
        actor->pos.x += 0xA;
        return;
    }
    actor->pos.x += 0x14;
}

/* Moves right, starts a roll while slowing its X step, then moves along negative Z. */
void St17_step_flyby_right_then_back(StgRec *actor) {
    if (D_800C4C58 < 0x64) {
        actor->pos.x += 0x10;
        return;
    }
    if (D_800C4C58 < 0x7C) {
        actor->rot_z -= 4;
        actor->pos.x += 8;
        return;
    }
    actor->pos.z -= 0x30;
}

/* Places the actor at (0, -0x7D0, -0x4B0) with zero rotation on first entry,
 * then steps its negative Z motion. */
void St17_step_flyby_back_with_level_rotation(StgRec *actor) {
    if (actor->state == 0) {
        actor->pos.y = -0x7D0;
        actor->pos.x = 0;
        actor->pos.z = -0x4B0;
        actor->rot_x = 0;
        actor->f56 = 0;
        actor->rot_z = 0;
        actor->state++;
    }
    actor->pos.z -= 0x20;
}

/* Starts the actor at the rear of the flyby path, then bobs, changes its roll and
 * moves it left in two timed steps. */
void St17_step_flyby_left_exit(StgRec *actor) {
    if (actor->state == 0) {
        actor->pos.y = -0x1F40;
        actor->pos.x = 0;
        actor->pos.z = -0x1B58;
        actor->state++;
    }
    if (D_800C4C58 < 0x6E) {
        actor->pos.y += D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] >> 10;
        return;
    }
    if (D_800C4C58 < 0x86) {
        actor->rot_z += 3;
        return;
    }
    if (D_800C4C58 < 0xA6) {
        actor->rot_z -= 6;
        actor->pos.x -= 0xA;
        return;
    }
    actor->pos.x -= 0x19;
}

/* Calls Pool_take_small_effect() 0x18 times; each non-NULL result gets kind = 1, f2 = 0x1A, f3 = 1, f0C = obj f01, f0D = the loop index. */
void St17_spawn_flyby_fx_set_18(StgRec *obj) {
    StgFx *fx;
    u32 i;

    i = 0;
    do {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x1A;
            fx->f3 = 1;
            fx->f0C = obj->f01;
            fx->f0D = i;
        }
        i++;
    } while (i < 0x18);
}

u8 *Pool_take_class20_actor(void);
void Pool_defer_class20_free(u8 *rec);
/* Stg_rowtab_create: takes a free object record (Pool_take_class20_actor; returns NULL when there is none) and sets it up as a table of rows. owner is the stage record
 * creating it (its byte +1 is copied to +0x8A of the new record); count_arg is the row count (1..6: 0 or more than 6 frees the record again with Pool_defer_class20_free and
 * returns NULL); first_word is the starting value of the first word of the entries. The new record gets state 1, the type bytes 0x12 and 2, the constants
 * 3, 0x3F, 0x2E808080 at +0x88, +0x89, +0x98 and, from table = record + 0x88, two arrays indexed by the row: the tag bytes, contiguous at table + 4 + row (all 7), and the
 * entry groups, 0x80 bytes apart from table + 0x14 + 0x80 * row, each of eight entries 0x10 apart. In every entry the first word is first_word + 8 * row and the bytes +4..+7
 * are cleared; the bytes +8..+15 are not written here. Returns the new record. Its callers and the reader of the table are not
 * identified yet, so the name says only what it builds. */
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word) {
    u8 *rec;
    u8 *table;
    u8 *row_entries;
    u8 *entry;
    u32 row_count;
    s32 row_idx;
    u32 entry_idx;

    rec = Pool_take_class20_actor();
    row_count = (u8)count_arg; /* NEEDED (formlint): without the cast, 22 differing lines, size 324 -> 340 B */
    if (rec == NULL) {
        return NULL;
    }
    if (row_count == 0 || row_count >= 7) {
        Pool_defer_class20_free(rec);
        return NULL;
    }
    rec[0] = 1; /* PS1-layout: this record is not a StgRec; from +0x88 the tag bytes (+4, one per row) and the entry groups (+0x14, 0x80 bytes per row) are two separate arrays */
    ((ObjHdr *)rec)->kind = 0x12;
    rec[3] = 2;
    rec[0x88] = 3; /* PS1-layout */
    ((ObjHdr *)rec)->sub = 0;
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    ((ObjHdr *)rec)->mask |= 0x20;
    /* Carry Q1 (user 2026-11-11): owner and rec may alias; the asm reads
     * owner->f01 before the independent rec +0x8B..+0x98 stores. */
    rec[0x8A] = owner->f01; /* PS1-layout */
    table = rec + 0x88; /* PS1-layout */
    rec[0x8B] = count_arg; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(rec + 0x94) = 0; /* PS1-layout */
    row_idx = 0;
    if (row_count != 0) {
        do {
            *(&table[row_idx & 0xFF] + 4) = 7; /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order; NEEDED (formlint): without the mask, 13 differing lines */
            entry_idx = 0;
            row_entries = table + (((row_idx & 0xFF) << 7) + 0x14); /* PS1-layout; NEEDED (formlint): without the mask, 21 differing lines */
            do {
                entry = row_entries + ((entry_idx & 0xFF) << 4); /* PS1-layout; NEEDED (formlint): without the mask, 5 differing lines, size 324 -> 320 B */
                entry_idx += 1;
                *(s32 *)entry = first_word; /* PS1-layout */
                entry[4] = 0;
                entry[5] = 0;
                *(s16 *)(entry + 6) = 0;
            } while ((entry_idx & 0xFF) < 8); /* NEEDED (formlint): without the mask, 4 differing lines, size 324 -> 320 B */
            row_idx += 1;
            first_word += 8;
        } while ((row_idx & 0xFF) < row_count); /* NEEDED (formlint): without the mask, 4 differing lines, size 324 -> 320 B */
    }
    return rec;
}

/* Allocates a record with Pool_take_class20_actor (NULL when none) and, for kind 0, 1 or 3, fills it in: the table at +0x88 gets its
 * constants by kind and, for each row, eight 16-byte entries whose first word is entry_val (+8 per row). Any other kind frees the
 * record with Pool_defer_class20_free and returns NULL. Otherwise returns the record. */
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, u8 *entry_val) {
    u8 *rec;
    u8 *table;
    u8 *row;
    u8 *entry;
    u8 row_idx; /* narrow counters: the asm masks both with andi 0xff at each use */
    u8 entry_idx;

    rec = Pool_take_class20_actor();
    if (rec == NULL) {
        return NULL;
    }
    table = rec + 0x88; /* PS1-layout */
    rec[0] = 1; /* PS1-layout */
    ((ObjHdr *)rec)->kind = 0x12;
    ((ObjHdr *)rec)->sub = 0;
    rec[3] = kind; /* PS1-layout */
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    switch (kind) {
    case 0:
        rec[0x88] = 0; /* PS1-layout */
        rec[0x8B] = 3; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
        break;
    case 1:
        rec[0x88] = 1; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    case 3:
        rec[0x88] = 4; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 2; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    default:
        Pool_defer_class20_free(rec);
        return NULL;
    }
    table[1] = 0x3F; /* PS1-layout */
    table[2] = actor->f01; /* PS1-layout */
    row_idx = 0;
    *(u32 *)(table + 0xC) = 0; /* PS1-layout */
    if (table[3] != 0) { /* PS1-layout */
        do {
            *(table + row_idx + 4) = 7; /* PS1-layout; NEEDED form: table[row_idx + 4] swaps the addu operands (1 line off) */
            entry_idx = 0;
            row = table + ((row_idx << 7) + 0x14); /* PS1-layout */
            do {
                entry = row + (entry_idx << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = PS1_A(entry_val);
                entry[4] = 0; /* PS1-layout */
                entry[5] = 0; /* PS1-layout */
                *(s16 *)(entry + 6) = 0; /* PS1-layout */
            } while (entry_idx < 8);
            row_idx += 1;
            entry_val += 8;
        } while (row_idx < table[3]); /* PS1-layout */
    }
    return rec;
}

/* Stores value & 0x3F in the byte at +0x89. */
/* Stores the low six bits of value in f89. */
void Stg_set_f89_low6(StgRec89 *obj, s32 value) {
    obj->f89 = value & 0x3F;
}

extern u32 St17_spark_group_kinds[];
/* Calls St17_spark_group_kinds[f03](rec, rec + 0x88). */
void Stg_spark_class_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn2, St17_spark_group_kinds[obj->f03])(obj, (s32 *)((u8 *)obj + 0x88) /* PS1-layout: the row block past f88 */);
}

extern u16 D_800C1B6E;
extern s16 D_800C1B6C;
void Stg_spark_entry_step_and_draw(u8 *groups_bytes, s32 group_index, s32 entry_index);
/* With m = (s16)D_800C1B6E, count = 3 if D_800C1B6C <= m / 4, 2 if <= m / 2, 1 if <= m / 4 * 3, else 0. For each i below count: n = (the byte at sub_words + 4 + i) >> 3, Stg_spark_entry_step_and_draw(sub_words, i, j) for j below n, then that byte is incremented if it is below 0x40. */
void Stg_spark_groups_step_by_health(StgRec *unused_0, s32 *sub_words) {
    s32 m;
    s32 q;
    u8 i; /* matching: byte-sized i, j and n, separately from count (widening i/j changes 45 listing lines and the size, widening n four); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;
    u8 count; /* narrow like the original's byte counter: a u32 count swaps s3/s4 and the temp register of q * 3 */

    m = (s16)D_800C1B6E;
    q = m / 4;
    if (q >= D_800C1B6C) {
        count = 3;
    } else if (m / 2 >= D_800C1B6C) {
        count = 2;
    } else {
        count = (q * 3) >= D_800C1B6C;
    }
    i = 0;
    if (count != 0) {
        do {
            n = *((u8 *)sub_words + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw((u8 *)sub_words, i, j);
            }
            if (*((u8 *)sub_words + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)sub_words + i + 4) += 1; /* PS1-layout */
            }
            i++;
        } while ((u32)i < count); /* unsigned compare of the narrow count (sltu) */
    }
}
