/* st18 (ST18.BIN): STAGE_FLUTTER_TAKEOFF, the game's save label "STAGE18" (docs/stages.md). */
#include "common.h"
#include "scene.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "actoranim.h"
#include "ovl/stgrect.h"

#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"

void Scene_start_transition(s32 arg0);

extern u32 St18_vertex5_script_12;
extern s16 St18_vertex5_script_12_ticks;

extern u32 St18_vertex5_script_10;
extern s16 St18_vertex5_script_10_ticks;

extern u32 St18_vertex6_script_12;
extern s16 St18_vertex6_script_12_ticks;
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern u32 St18_vertex6_script_10;
extern s16 St18_vertex6_script_10_ticks;

void St18_init_object_and_set_y_neg_190(StgRec *);
void St18_step_phase_and_transform(StgRec *);

void Stg_init_vertex_schedules(StgRec *);
void Stg_step_scheduled_animation(StgRec *);

void Stg_init_vertex_schedule_and_brightness(StgRec *);
void Stg_step_slot5_actor_and_brightness(StgRec *);

void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);

void Pool_release_small_effect(u8 *arg0);

#include "memmap.h"
#include "stgmove.h"
#include "plwork.h"

extern s8 D_800B5320;
extern s32 St18_pool_20_handler_rows;
extern s32 St18_pool_40_handler_rows;
extern s32 St18_pool_60_handlers;
extern s32 St18_effect_kind_handlers;
extern s32 St18_pool_C0_handlers;
extern s32 St18_pool_E0_handlers;

/* Stores the addresses of St18_pool_20_handler_rows, St18_pool_40_handler_rows, St18_pool_60_handlers, St18_effect_kind_handlers, St18_pool_C0_handlers and
 * St18_pool_E0_handlers as words at scratchpad offsets 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C, then clears
 * D_800B5320. */
/* Installs six table addresses at
 * scratchpad 0x58..0x6C and clears D_800B5320. Stage_main_step calls it
 * through D_80089714[0x18] each frame; main is outside this pool. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&St18_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&St18_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&St18_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&St18_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&St18_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&St18_pool_E0_handlers);
    D_800B5320 = 0;
}

void Stg_clear_entry_word(void);
extern u32 St18_entry_backdrop_lists[], St18_entry_spawn_lists[], St18_entry_scratchpad50_words[], St18_entry_environment_indices[];
extern u8 St18_entry_environment_records[], St18_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st18's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list;
 * D_800B55FE is cleared; then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step Stg_clear_entry_word follow. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St18_entry_backdrop_lists[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &St18_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St18_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St18_environment_blocks[St18_entry_environment_indices[entry] * 8], &St18_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}

extern u32 D_800989FC;
/* Clears the word D_800989FC. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 St18_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the handler at index (s8)D_800C1B61 of the table addressed by St18_area_handler_rows[D_800C1B62[0]],
 * passing the record at D_800989F8. */
/* Proposed Stg_dispatch_entry: selects the stage/entry table by D_800C1B62/D_800C1B61 and dispatches
 * D_800989F8. Other overlay copies defer the family rename.

 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St18_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* When f04 is 0, calls Scene_start_transition(0x30) and adds 1 to f04. */
/* Starts transition mode 0x30 once through Scene_start_transition, then advances f04. */
void Stg_begin_transition_30(StgRec *r) {
    if (r->f04 == 0) {
        Scene_start_transition(0x30);
        r->f04 += 1;
    }
}

/* The area table selects this empty callback.
 * St18_shared_area_scene_handlers word 1. */
void St18_step_area_01_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St18_shared_area_scene_handlers word 2. */
void St18_step_area_02_idle(StgRec *unused) {}

void St18_step_type_0E_frame_pairs(StgRec *);

/* Seeds the type 0x0E child effect's packet fields and random frame variant,
 * then runs its first frame update. */
void St18_init_type_0E_child_effect(StgRec *record) {
    StgFx *effect = (StgFx *)record;
    s32 variant;

    effect->f0E = 0;
    effect->f0D = 0;
    effect->flag |= 0x22;
    variant = rand();
    effect->f14 = 0x3CC00028;
    effect->f0F = variant & 3;
    effect->f18 = 0x2C808080;
    effect->f24 = 0x20;
    effect->f26 = 0;
    effect->pos.z = 0;
    effect->f08 += 1;
    St18_step_type_0E_frame_pairs(record);
}

/* Step of a rising stage object: in state 0 counts f0D up (state 1 at 0x10), turns f38.z by 128 and places f2C/f34 at the
 * parent's (f28) x/z plus (0, 0, f40 + 8000 * sin(f0D * 64)) turned by the heading f38.w; in state 1 counts f0D up (f08 + 1 at
 * 0x20); in both states lowers f30 by 2621440 (40 units of 16.16) through a double, as the original does. */
void Stg_step_rising_type_0E_effect(StgRec *r) {
    s32 rot[8]; /* a MATRIX written as words: identity, translation 0 */
    VECTOR v;
    VECTOR out;

    switch (r->state) {
    case 0:
        r->f0D++;
        if (r->f0D == 0x10) {
            r->state++;
        }
        r->f38.z = (s32)((double)r->f38.z + 128.0);
        v.vz = r->f40 + rsin((u32)(s32)r->f0D << 6) * 8000;
        v.vx = v.vy = 0; /* one chained assignment: vy is stored before vx, as in the original (v.vx = 0; v.vy = 0; changes 4 words) */
        /* the first word goes through a u32 view: the original orders it as a plain (non-array) store after the f38.w load;
         * a plain rot[0] = 0x1000 changes 12 lines */
        *(u32 *)&rot[0] = 0x1000;
        rot[1] = 0;
        rot[2] = 0x1000;
        rot[3] = 0;
        rot[4] = 0x1000;
        rot[5] = 0;
        rot[6] = 0;
        rot[7] = 0;
        RotMatrixY(r->f38.w, (MATRIX *)rot);
        ApplyMatrixLV((MATRIX *)rot, &v, &out);
        /* f28 is read again for each line (the original loads it twice): one cached parent changes 9 lines, 432 -> 428 bytes */
        r->f2C = out.vx + ((u32)(s32)PS1_P(StgFx, r->f28)->f1C << 16);
        r->f34 = out.vz + ((u32)(s32)PS1_P(StgFx, r->f28)->f20 << 16);
        /* the f30 step is written in each case (cc1 merges the tails): one shared step after the switch changes 6 lines and
         * shrinks the function from 432 to 428 bytes */
        r->f30 = (s32)((double)(s32)r->f30 - 2621440.0);
        break;
    case 1:
        r->f0D++;
        if (r->f0D == 0x20) {
            r->f08++;
        }
        r->f30 = (s32)((double)(s32)r->f30 - 2621440.0);
        break;
    }
}

extern u32 St18_type_0E_frame_pair_phases[]; /* a table of handler addresses (StgFn), indexed by f09 */
extern u32 St18_type_0E_frame_pair_lists[]; /* a table of byte-pair tables, indexed by f0F */
extern u8 St18_type_0E_frame_pair_counts[]; /* the frame count of each table, indexed by f0F */

extern u32 St18_type_0E_object_states[]; /* a table of handler addresses (StgFn), indexed by f08 */
extern u32 St18_type_0E_child_states[]; /* a table of handler addresses (StgFn), indexed by f08 */

/* Signed upper halfwords of the three 16.16 positions in the 0x48-byte StgFx slot. */
typedef struct {
    u8 pad00[0x2E];
    s16 x;
    u16 y_fraction;
    s16 y;
    u16 z_fraction;
    s16 z;
} St18ChildPosition;
PS1_LAYOUT(St18ChildPosition, 0x38);
STATIC_ASSERT(STG_OFF(St18ChildPosition, x) == 0x2E, st18_child_x_off);
STATIC_ASSERT(STG_OFF(St18ChildPosition, y) == 0x32, st18_child_y_off);
STATIC_ASSERT(STG_OFF(St18ChildPosition, z) == 0x36, st18_child_z_off);

/* Step the type 0x0E child's motion and refresh its draw packet.
 * Copy the integer position, compute rotation and step the selected
 * frame table, wrapping at the variant's frame count. */
/* NEEDED (formlint): a local holding the StgFx view changes 18 lines and increases the frame by eight bytes. */
void St18_step_type_0E_frame_pairs(StgRec *h) {
    s32 x, y, w; /* s32 temporaries: an s16 copy folds to lhu where the original has lh */
    u8 *pair;

    PS1_FN(StgFn, St18_type_0E_frame_pair_phases[((StgFx *)h)->f09])(h);
    x = ((St18ChildPosition *)h)->x;
    y = ((St18ChildPosition *)h)->y;
    w = ((St18ChildPosition *)h)->z;
    ((StgFx *)h)->f1C = x;
    ((StgFx *)h)->f1E = y;
    ((StgFx *)h)->f20 = w;
    ((StgFx *)h)->f26 = (s32)((u32)(u16)((StgFx *)h)->pos.z << 0x10) >> 0x18;
    ((StgFx *)h)->f0E = ((StgFx *)h)->f0E + 1;
    /* f0F is read again below, not cached in a local: caching it changes 14 lines and shrinks the function from 232 to 224 bytes */
    if ((s8)((StgFx *)h)->f0E >= St18_type_0E_frame_pair_counts[((StgFx *)h)->f0F]) {
        ((StgFx *)h)->f0E = 0;
    }
    pair = PS1_P(u8, St18_type_0E_frame_pair_lists[((StgFx *)h)->f0F]);
    ((StgFx *)h)->f22 = pair[(s8)((StgFx *)h)->f0E * 2];
    ((StgFx *)h)->f23 = pair[(s8)((StgFx *)h)->f0E * 2 + 1];
}

/* Calls Pool_release_small_effect with the record. */
void St18_defer_record_48_free_05B0(StgRec *h) {
    u8 *p = (u8 *)h;
    Pool_release_small_effect(p);
}

/* St18_type_0E_object_states[0], the first state of the emitter record (St18_run_type_0E_object runs St18_type_0E_object_states[f08] while f0C
 * is 0): loads the five-tick countdown f0D and moves on to St18_emit_type_0E_child_every_5_ticks. */
void St18_begin_type_0E_emission(StgRec *emitter) {
    emitter->f0D = 5;
    emitter->f08 = emitter->f08 + 1;
}



/* St18_type_0E_object_states[1], the emitter's active state: counts f0D down and, every fifth tick, allocates a
 * type-0x0E child (Pool_take_small_effect) that inherits the variant f03, links back through f28 and takes a
 * random +0x3E halfword and the emitter's f28 and f1E halfwords as its f40 and f30 (16.16). Reloads
 * the countdown even when the pool is full. */
void St18_emit_type_0E_child_every_5_ticks(StgRec *emitter) {
    StgRec *child;
    u32 variant;
    u8 countdown; /* NEEDED (formlint): the countdown stays a byte; a u32 or s32 local changes 1 line of the zero test */

    countdown = emitter->f0D - 1;
    emitter->f0D = countdown;
    if (((u32)countdown << 24) == 0) {
        child = (StgRec *)Pool_take_small_effect();
        if (child != NULL) {
            child->f00 = 1;
            child->f02 = 0xE;
            variant = emitter->f03;
            child->f0C = 1;
            child->f28 = PS1_A(emitter);
            child->f03 = variant;
            child->f06 = child->f06 | 0x20;
            *(u16 *)((u8 *)child + 0x3E) = rand() & 0xFFF; /* PS1-layout */
            child->f40 = (s32)((u32)*(s16 *)&emitter->f28 << 16);
            child->f30 = (s32)((u32)((StgFx *)emitter)->f1E << 16); /* the emitter is a StgFx-pool record (StgFx_spawn_type_0E): its y halfword */
        }
        emitter->f0D = 5;
    }
}

/* Calls Pool_release_small_effect with the record. */
void St18_defer_record_48_free_06A0(StgRec *h) {
    u8 *p = (u8 *)h;
    Pool_release_small_effect(p);
}

/* Calls the handler at index f08 of St18_type_0E_object_states when f0C is 0, otherwise of St18_type_0E_child_states, with the
 * record. */
void St18_run_type_0E_object(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgFn *fn;

    if (r->f0C == 0) {
        fn = PS1_FN(StgFn, St18_type_0E_object_states[r->f08]); /* kept as written (formlint: reread `r->f08` x2 cached in a new local of the field's own type gives 12 differing lines, size 108 -> 84 B) */
    } else {
        fn = PS1_FN(StgFn, St18_type_0E_child_states[r->f08]);
    }
    fn(r);
}

/* Spawns an effect record of kind 1 / type 0xE (Pool_take_small_effect; returns NULL when the pool is full, else the record): its position halfwords f1C/f1E/f20 are the three
 * halfwords at pos, f0C is 0, f3 is variant (picks the sub-handler), f06 gets bit 0x20 and the low halfword of f28 is radius (meaning unknown).
 * Arguments: pointer to an x/y/z halfword triple, a parameter, a variant byte. Returns the new record or NULL. */
/* Spawns a kind 1/type 0x0E effect at pos, with radius and sub-handler variant.
 * Returns NULL on pool exhaustion. Its emission handler uses the saved radius
 * to place child effects about the parent. */

StgFx *StgFx_spawn_type_0E(u16 *pos, s16 radius, s8 variant) {
    u32 pos_z;
    StgFx *fx = (StgFx *)Pool_take_small_effect();

    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0xE;
        fx->f1C = pos[0];
        fx->f1E = pos[1];
        pos_z = pos[2]; /* read early: the target loads it after the f1E store */
        fx->f0C = 0;
        fx->f3 = variant;
        fx->mask |= 0x20;
        *(s16 *)&fx->f28 = radius; /* PS1-layout: the low halfword */
        fx->f20 = pos_z;
        return fx;
    }
    return NULL;
}

/* Clears St18_vertex5_script_10_ticks, then calls Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(byte at the address
 * in St18_vertex5_script_10, 0x2A, 0x33, 6)). */
/* Clears the first script tick counter and applies its
 * current byte to model vertex pair 0x110010. */
void Stg_apply_slot5_vertex_pair_10(StgRec *rec) {
    St18_vertex5_script_10_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St18_vertex5_script_10), 0x2A, 0x33, 6));
}

/* Clears St18_vertex5_script_12_ticks, then calls Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(byte at the address
 * in St18_vertex5_script_12, 0x2A, 0x33, 6)). */
/* Clears the second script tick counter and applies its
 * current byte to model vertex pair 0x130012. */
void Stg_apply_slot5_vertex_pair_12(StgRec *rec) {
    St18_vertex5_script_12_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St18_vertex5_script_12), 0x2A, 0x33, 6));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void Stg_step_slot5_vertex_scripts(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, St18_vertex5_script_10)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St18_vertex5_script_10; /* read-modify-write through the global's address, as the original does (plain `St18_vertex5_script_10 += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot5_vertex_pair_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St18_vertex5_script_10_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St18_vertex5_script_10)[1]) { /* PS1-layout: duration halfword */
                St18_vertex5_script_10 += 4;
                Stg_apply_slot5_vertex_pair_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, St18_vertex5_script_12)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St18_vertex5_script_12; /* read-modify-write through the global's address, as the original does (plain `St18_vertex5_script_12 += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot5_vertex_pair_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St18_vertex5_script_12_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St18_vertex5_script_12)[1]) { /* PS1-layout: duration halfword */
                St18_vertex5_script_12 += 4;
                Stg_apply_slot5_vertex_pair_12(record);
            }
        }
    }
}

void Stg_step_slot5_vertex_scripts(StgRec *r);
extern u8 D_800C4C48[];
extern s32 Scene_script_second_selector_frames;
extern s32 St18_vertex5_scripts_10[];
extern s32 St18_vertex5_scripts_12[];
extern u32 St18_vertex5_schedule_10;
extern u32 St18_vertex5_schedule_12;

/* For each of two 6-byte entry lists (cursors St18_vertex5_schedule_10 and St18_vertex5_schedule_12), when the entry's first
 * byte is not 0xFF and its first halfword equals the halfword at +8 of D_800C4C48 and its second
 * halfword equals Scene_script_second_selector_frames (first list) or the word at +0x1C of D_800C4C48 (second list),
 * stores St18_vertex5_scripts_10[e[2]] in St18_vertex5_script_10 and calls Stg_apply_slot5_vertex_pair_10 (second list, St18_vertex5_scripts_12 into
 * St18_vertex5_script_12 and Stg_apply_slot5_vertex_pair_12) and adds 6 to the cursor. Always ends with Stg_step_slot5_vertex_scripts. */
/* Matches two six-byte schedule entries against scene
 * state/counters, selects scripts and runs their timed step. */
void Stg_trigger_slot5_vertex_scripts(StgRec *rec) {
    u16 *e;
    u8 *scene;

    e = PS1_P(u16, St18_vertex5_schedule_10); /* PS1-layout: 6-byte entries, a byte 0xFF ends the list */
    scene = D_800C4C48;
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)(D_800C4C48 + 8) && e[1] == Scene_script_second_selector_frames) { /* PS1-layout */
        St18_vertex5_script_10 = St18_vertex5_scripts_10[e[2]];
        Stg_apply_slot5_vertex_pair_10(rec);
        St18_vertex5_schedule_10 += 6;
    }
    e = PS1_P(u16, St18_vertex5_schedule_12);
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)&scene[8] && e[1] == *(s32 *)&scene[0x1C]) { /* PS1-layout: six-byte entries; scene halfword +8, word +0x1C. */
        St18_vertex5_script_12 = St18_vertex5_scripts_12[e[2]];
        Stg_apply_slot5_vertex_pair_12(rec);
        St18_vertex5_schedule_12 += 6;
    }
    Stg_step_slot5_vertex_scripts(rec);
}

extern u8 St18_vertex5_schedule_10_entries[];
extern u8 St18_vertex5_schedule_12_entries[];

/* This file's vertex records as their init handler uses them (PS1-layout, partial): 24 eight-byte vectors from +0x180, where
 * StgRec f180 types the first 11; the pad halfword of each is a brightness. */
typedef struct {
    u8 pad000[0x180];
    SVECTOR vertices[24]; /* 0x180 */
} StgVertexRec;
PS1_LAYOUT(StgVertexRec, 0x240);

/* Init handler: clears the record's scratch state (Table_lookup_entry_stage), sets the scale (0x200), points the slot-5 schedule cursors
 * at their tables, sets the 24 vertex brightness halfwords to 0x4210, clears f0E/f0F and advances f08. */
void Stg_init_vertex_schedule_and_brightness(StgRec *r) {
    s32 i;

    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    St18_vertex5_schedule_10 = PS1_A(St18_vertex5_schedule_10_entries);
    St18_vertex5_schedule_12 = PS1_A(St18_vertex5_schedule_12_entries);
    {
        /* The fill brightness (0x4210: 16,16,16 in 5:5:5); the asm holds it in its own register ahead of the loop
         * (11-01 named-constant ruling, as st15 func_80101DF8). Not const: const folds it into the loop and breaks the match. */
        u32 bright = 0x4210;
        for (i = 0x17; i >= 0; i--) {
            ((StgVertexRec *)r)->vertices[i].pad = bright; /* PS1-layout */
        }
    }
    STG_SET_BYTE_PAIR(r->f0E, r->f0F, 0, 0);
    r->f08++;
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x10, 0) and adds 1 to state. */
/* Selects animation 0x10 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_10(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x11, 0) and adds 1 to state. */
/* Selects animation 0x11 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_11(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x11, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x12, 0) and adds 1 to state. */
/* Selects animation 0x12 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_12(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x12, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x13, 0) and adds 1 to state. */
/* Selects animation 0x13 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_13(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x13, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x14, 0) and adds 1 to state. */
/* Selects animation 0x14 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_14(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x14, 0);
        rec->state++;
    }
}

/* State 0 calls Actor_anim_select_yaw_pose(rec, 0x1B, 0) and adds 1 to state. State 1, when the byte at the
 * address in f98 is 0x35, calls Actor_anim_select_yaw_pose(rec, 0x15, 0) and adds 1 to state. Other states do
 * nothing. */
/* Starts animation 0x1B once, waits for its current entry byte to reach 0x35,
 * then selects animation 0x15 and advances state. Called as a phase handler. */
void Stg_chain_animation_1B_15(StgRec *r) {
    s32 state;

    state = r->state;
    if (state != 1) {
        if (state < 2) {
            if (state == 0) {
                Actor_anim_select_yaw_pose((u8 *)r, 0x1B, 0);
                r->state++;
            }
        }
    } else if (*PS1_P(u8, r->f98) == 0x35) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x15, 0);
        r->state++;
    }
}

void Math_round_fixed_to_s16(s32 *arg0, s16 *arg1);

/* When state is 0, rounds the fixed-point position (words from +0x1C) into the halfword pos with
 * Math_round_fixed_to_s16, calls Actor_anim_select_yaw_pose(rec, 0x16, 0) and adds 1 to state. */
/* On phase entry, rounds the fixed-point position into pos, selects animation
 * 0x16 through Actor_anim_select_yaw_pose and advances state. */
void Stg_start_animation_16(StgRec *rec) {
    if (rec->state == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_select_yaw_pose((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x17, 0) and adds 1 to state. */
/* Selects animation 0x17 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_17(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x17, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x18, 0) and adds 1 to state. */
/* Selects animation 0x18 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_18(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x18, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x19, 0) and adds 1 to state. */
/* Selects animation 0x19 through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_19(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x19, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 0x1a, 0) and adds 1 to state. */
/* Selects animation 0x1A through Actor_anim_select_yaw_pose once at state zero,
 * then advances state. */
void Stg_start_animation_1A(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x1a, 0);
        rec->state++;
    }
}


/* Starts clip 0x10 and moves the actor forward.
 * After the initial countdown, increases f56 on each turning tick
 * until the second countdown expires. */
void Stg_step_actor_positive_turn(StgRec *actor) {
    u8 ticks_left;

    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0x10, 0);
        actor->f0C = 0x14;
        actor->f56 = 0x5DC;
        ((StgMove *)actor)->fix.x = 0xFEB60000;
        actor->f24 = 0xFE520000;
        actor->state += 1;
        break;
    case 1:
        ticks_left = actor->f0C - 1;
        actor->f0C = ticks_left;
        if (((u32)ticks_left << 0x18) == 0) {
            actor->f0C = 0x1C;
            actor->state += 1;
        }
        break;
    case 2:
        ticks_left = actor->f0C - 1;
        actor->f0C = ticks_left;
        if (((u32)ticks_left << 0x18) == 0) {
            actor->state += 1;
        }
        actor->f56 = actor->f56 + 0x14;
        break;
    }
    Actor_move_by_heading((u8 *)actor, 0x50, 0, 0);
}

/* Starts clip 2 and moves the actor forward.
 * After the initial countdown, decreases f56 by 0x14 each tick. */
void Stg_step_actor_negative_turn(StgRec *actor) {
    u8 ticks_left;

    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        actor->f0C = 0x14;
        ((StgMove *)actor)->fix.x = 0xFE5C0000;
        actor->f56 = 0;
        actor->f24 = 0xFF3D0000;
        actor->state += 1;
        break;
    case 1:
        ticks_left = actor->f0C - 1;
        actor->f0C = ticks_left;
        if (((u32)ticks_left << 0x18) == 0) {
            actor->f0C = 0x1C;
            actor->state += 1;
        }
        break;
    case 2:
        actor->f56 = actor->f56 - 0x14;
        break;
    }
    Actor_move_by_heading((u8 *)actor, 0x50, 0, 0);
}

void Actor_anim_tick_b(void *rec);
void Stg_trigger_slot5_vertex_scripts(StgRec *);
extern u32 D_800C4C78;
extern u16 St18_phase_1_frame_linked_states[];
extern u16 St18_phase_5_frame_linked_states[];
extern u16 St18_phase_2_frame_linked_states[];
extern u32 St18_slot5_actor_phases[];

/* Calls the handler at index f09 of St18_slot5_actor_phases, then when f0D is 0 rounds the position with
 * Math_round_fixed_to_s16 and calls Actor_anim_tick_b. Calls Stg_trigger_slot5_vertex_scripts. Then by f09, using the byte at the
 * address in f98 as an index, stores a halfword table value at +0x0C of the record D_800C4C78
 * points to. Case 1 uses St18_phase_1_frame_linked_states when the byte is at least 0x22, case 2 uses St18_phase_2_frame_linked_states when
 * it is below 5, case 5 uses St18_phase_5_frame_linked_states when fAC is 0x15 and the byte is at least 0x1B. Finally,
 * when the signed byte at +0x14B is not -1, steps f0E up or down between 0 and 0xF (f0F selects
 * the direction and flips at the ends) and stores f0E * 0x421 + 0x4210 as the halfword at
 * +0x226. */
/* Paired control bytes written together by the stage's state tables. */
typedef struct {
    u8 pad0[0x0C];
    union {
        struct { s8 f0C, f0D; } bytes;
        u16 value;
    } state;
} St18StatePair;
PS1_LAYOUT(St18StatePair, 0x0E);
STATIC_ASSERT(STG_OFF(St18StatePair, state) == 0x0C, st18statepair_state);

/* Runs the f09 phase and scene-triggered vertex scripts each frame, ticking
 * the animation when f0D is zero. Frame-indexed tables update the linked
 * actor state; f0E/f0F pulse brightness when the display flag allows it.
 * The object identity is unknown, so its address name remains. */
void Stg_step_slot5_actor_and_brightness(StgRec *rec) {
    u32 brightened;
    u32 dimmed;
    s32 phase;
    u32 frame_phase1;
    u32 frame_phase2;
    u32 frame_phase5;
    StgRec *linked_actor;

    PS1_FN(StgFn, St18_slot5_actor_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        Actor_anim_tick_b(rec);
    }
    Stg_trigger_slot5_vertex_scripts(rec);
    phase = rec->f09;
    linked_actor = PS1_P(StgRec, D_800C4C78);
    /* Caching rec->f98: formlint 29 differing lines, size 476 -> 468 B. */
    switch (phase) {                              /* irregular */
    case 1:
        frame_phase1 = *PS1_P(u8, rec->f98);
        if (frame_phase1 >= 0x22U) {
            ((St18StatePair *)linked_actor)->state.value = St18_phase_1_frame_linked_states[frame_phase1];
        }
        break;
    case 2:
        frame_phase2 = *PS1_P(u8, rec->f98);
        if (frame_phase2 < 5U) {
            ((St18StatePair *)linked_actor)->state.value = St18_phase_2_frame_linked_states[frame_phase2];
        }
        break;
    case 5:
        if ((u8) rec->anim_id == 0x15) {
            frame_phase5 = *PS1_P(u8, rec->f98);
            if (frame_phase5 >= 0x1BU) {
                ((St18StatePair *)linked_actor)->state.value = St18_phase_5_frame_linked_states[frame_phase5];
            }
        }
        break;
    }
    if (rec->f14B != -1) {
        if ((s8) rec->f0F == 0) {
            brightened = rec->f0E + 1;
            rec->f0E = brightened;
            if ((s8) brightened == 0xF) {
                rec->f0F = 1;
            }
        } else {
            dimmed = rec->f0E - 1;
            rec->f0E = dimmed;
            if (((u32)dimmed << 0x18) == 0) {
                rec->f0F = 0;
            }
        }
        *(s16 *)&rec->pad1E0[0x46] = (rec->f0E * 0x421) + 0x4210;
    }
}

/* An object-loop handler (St18_pool_40_handler_rows[5][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Stg_init_vertex_schedule_and_brightness((StgRec *)header);
    }
    Stg_step_slot5_actor_and_brightness((StgRec *)header);
}

/* Clears St18_vertex6_script_10_ticks, then calls Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(byte at the address
 * in St18_vertex6_script_10, 0x33, 0x37, 5)). */
/* Clears the first script tick counter and applies its
 * current byte to model vertex pair 0x110010. */
void Stg_apply_slot6_vertex_pair_10(StgRec *rec) {
    St18_vertex6_script_10_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St18_vertex6_script_10), 0x33, 0x37, 5));
}

/* Clears St18_vertex6_script_12_ticks, then calls Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(byte at the address
 * in St18_vertex6_script_12, 0x33, 0x37, 5)). */
/* Clears the second script tick counter and applies its
 * current byte to model vertex pair 0x130012. */
void Stg_apply_slot6_vertex_pair_12(StgRec *rec) {
    St18_vertex6_script_12_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St18_vertex6_script_12), 0x33, 0x37, 5));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void Stg_step_slot6_vertex_scripts(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, St18_vertex6_script_10)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St18_vertex6_script_10; /* read-modify-write through the global's address, as the original does (plain `St18_vertex6_script_10 += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot6_vertex_pair_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St18_vertex6_script_10_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St18_vertex6_script_10)[1]) { /* PS1-layout: duration halfword */
                St18_vertex6_script_10 += 4;
                Stg_apply_slot6_vertex_pair_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, St18_vertex6_script_12)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St18_vertex6_script_12; /* read-modify-write through the global's address, as the original does (plain `St18_vertex6_script_12 += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot6_vertex_pair_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St18_vertex6_script_12_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St18_vertex6_script_12)[1]) { /* PS1-layout: duration halfword */
                St18_vertex6_script_12 += 4;
                Stg_apply_slot6_vertex_pair_12(record);
            }
        }
    }
}

void Stg_step_slot6_vertex_scripts(StgRec *r);
extern s32 St18_vertex6_scripts_10[];
extern s32 St18_vertex6_scripts_12[];
extern u32 St18_vertex6_schedule_10;
extern u32 St18_vertex6_schedule_12;

/* For each of two 6-byte entry lists (cursors St18_vertex6_schedule_10 and St18_vertex6_schedule_12), when the entry's first
 * byte is not 0xFF and its first halfword equals the halfword at +8 of D_800C4C48 and its second
 * halfword equals Scene_script_second_selector_frames (first list) or the word at +0x1C of D_800C4C48 (second list),
 * stores St18_vertex6_scripts_10[e[2]] in St18_vertex6_script_10 and calls Stg_apply_slot6_vertex_pair_10 (second list, St18_vertex6_scripts_12 into
 * St18_vertex6_script_12 and Stg_apply_slot6_vertex_pair_12) and adds 6 to the cursor. Always ends with Stg_step_slot6_vertex_scripts. */
/* Matches two six-byte schedule entries against scene
 * state/counters, selects scripts and runs their timed step. */
void Stg_trigger_slot6_vertex_scripts(StgRec *rec) {
    u16 *e;
    u8 *scene;

    e = PS1_P(u16, St18_vertex6_schedule_10); /* PS1-layout: 6-byte entries, a byte 0xFF ends the list */
    scene = D_800C4C48;
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)(D_800C4C48 + 8) && e[1] == Scene_script_second_selector_frames) { /* PS1-layout */
        St18_vertex6_script_10 = St18_vertex6_scripts_10[e[2]];
        Stg_apply_slot6_vertex_pair_10(rec);
        St18_vertex6_schedule_10 += 6;
    }
    e = PS1_P(u16, St18_vertex6_schedule_12);
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)&scene[8] && e[1] == *(s32 *)&scene[0x1C]) { /* PS1-layout: six-byte entries; scene halfword +8, word +0x1C. */
        St18_vertex6_script_12 = St18_vertex6_scripts_12[e[2]];
        Stg_apply_slot6_vertex_pair_12(rec);
        St18_vertex6_schedule_12 += 6;
    }
    Stg_step_slot6_vertex_scripts(rec);
}

extern u8 St18_vertex6_schedule_10_entries[], St18_vertex6_schedule_12_entries[];

/* Init handler: clears the record's scratch state (Table_lookup_entry_stage), sets scale x, y and z to 0x200 and the colour
 * to 0x4210 (the StgScale halfwords at +0x158), points the stage's two schedule cursors (St18_vertex6_schedule_10 / _12)
 * at their first entries and advances f08. Called once (f08 == 0) by the object-loop handler Stg_init_and_run_object_b; the st15/st18/st1e copies share the body. */
void Stg_init_vertex_schedules(StgRec *rec) {
    StgScale *scale;

    Table_lookup_entry_stage((u8 *)rec, NULL);
    scale = (StgScale *)((u8 *)rec + 0x158); /* PS1-layout */
    STG_SET_HALF_PAIR(scale->x, scale->y, 0x200, 0x200);
    STG_SET_HALF_PAIR(scale->z, scale->colour, 0x200, 0x4210);
    St18_vertex6_schedule_10 = PS1_A(St18_vertex6_schedule_10_entries);
    St18_vertex6_schedule_12 = PS1_A(St18_vertex6_schedule_12_entries);
    rec->f08++;
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 1, 0) and adds 1 to state. */
void Stg_start_animation_1(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 2, 0) and adds 1 to state. */
/* Slot 1 of St18_scheduled_animation_phases. Selects animation 0x2 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_2(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 3, 0) and adds 1 to state. */
/* Selects animation 0x3 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_3(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 4, 0) and adds 1 to state. */
/* Selects animation 0x4 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_4(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 5, 0) and adds 1 to state. */
/* Selects animation 0x5 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_5(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 6, 0) and adds 1 to state. */
/* Selects animation 0x6 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_6(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 7, 0) and adds 1 to state. */
/* Selects animation 0x7 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_7(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
        rec->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 8, 0) and adds 1 to state. */
/* Selects animation 0x8 through Actor_anim_select_yaw_pose once at state zero, then
 * advances state. */
void Stg_start_animation_8(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        rec->state++;
    }
}

extern u32 St18_scheduled_animation_phases[]; /* a table of handler addresses (StgFn), indexed by f09 */
/* Dispatches f09, rounds and ticks animation when f0D is zero,
 * then runs the scene-triggered vertex scripts. */
void Stg_step_scheduled_animation(StgRec *rec) {
    PS1_FN(StgFn, St18_scheduled_animation_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b(rec);
    }
    Stg_trigger_slot6_vertex_scripts(rec);
}

/* An object-loop handler (St18_pool_40_handler_rows[6][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object_b(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Stg_init_vertex_schedules((StgRec *)header);
    }
    Stg_step_scheduled_animation((StgRec *)header);
}

/* Calls Table_lookup_entry_stage(rec, 0), sets f158 = 0x02000200, the word over f15C and f15E = 0x42100200
 * and f20 = 0xFE700000, calls Actor_anim_select_yaw_pose(rec, 0, 0) and adds 1 to f08. */
void St18_init_object_and_set_y_neg_190(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f20 = 0xFE700000;
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f08 += 1;
}

/* The sine height actor state table selects this empty callback.
 * St18_sine_height_actor_phases word 0. */
void St18_step_sine_height_actor_state_00_idle(StgRec *unused) {}

/* Spawns a type-0x0E effect at the actor's horizontal position.
 * Lowers the actor by one or two units per tick in the next two states. */
void Stg_spawn_type_0E_and_lower_actor(StgRec *rec) {
    s16 position[4];

    switch (rec->state) {
    case 0:
        rec->state++;
        /* Carry Q1 (2026-11-11): read rec before the may-alias position store. */
        position[0] = ((StgMove *)rec)->fix.x >> 16;
        position[1] = 0;
        position[2] = ((StgMove *)rec)->fix.z >> 16;
        StgFx_spawn_type_0E((u16 *)position, 0x1F4, 0);
        break;
    case 1:
        rec->f20 += 0xFFFF0000;
        break;
    case 2:
        rec->f20 += 0xFFFE0000;
        break;
    }
}

s32 rsin(s32);
/* When state is 0, clears f0C and adds 1 to state and returns. Otherwise increments the byte f0C
 * and sets f20 = rsin(f0C as a signed byte, scaled by 64) * 0x140 + 0xFC180000. */
/* A bobbing step: f0C is the phase and f20 the fixed-point height it gives (st1b has the same function). */
void Stg_step_sine_height(StgRec *r) {
    u8 phase;

    if (r->state == 0) {
        r->f0C = 0;
        r->state = r->state + 1;
        return;
    }
    phase = r->f0C + 1;
    r->f0C = phase;
    r->f20 = (u32)((u32)(rsin((s32)((u32)phase << 0x18) >> 0x12) * 0x140) + 0xFC180000);
}

void Actor_pose_build_yxz(u8 *);
extern u32 St18_sine_height_actor_phases[]; /* a table of handler addresses (StgFn), indexed by f09 */
/* Runs the f09 phase handler from St18_sine_height_actor_phases, rounds the fixed-point position to pos
 * (Math_round_fixed_to_s16) and updates the object transform through Actor_anim_step_pose/Actor_pose_build_yxz. */
void St18_step_phase_and_transform(StgRec *rec) {
    PS1_FN(StgFn, St18_sine_height_actor_phases[rec->f09])(rec);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

/* An object-loop handler (St18_pool_20_handler_rows[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object_c(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        St18_init_object_and_set_y_neg_190((StgRec *)header);
    }
    St18_step_phase_and_transform((StgRec *)header);
}

/* When f08 is 0, sets mask 0x04 in f00, calls Table_lookup_entry_stage(obj, NULL), clears the halfword at
 * +0x0C and adds 1 to f08. Every call then sets f40 = f0E * 0x10101, writes the words 0x1000, 0,
 * 0x1000, 0, 0x1000, 0, 0, 0 at +0x18..+0x34, writes the same eight words into a local matrix,
 * calls RotMatrix on the vector (0, 0x800, halfword at +0x0C) into it and calls MulMatrix with
 * the matrix at +0x18 and the local one. */
void Stg_build_object_matrix(ObjHdr *obj) {
    s32 rotation[8];
    s16 angles[4];

    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f00 |= 4;
        Table_lookup_entry_stage((u8 *)obj, NULL);
        STG_SET_BYTE_PAIR(((StgRec *)obj)->f0C, ((StgRec *)obj)->f0D, 0, 0);
        ((StgRec *)obj)->f08 = ((StgRec *)obj)->f08 + 1;
    }
    ((StgRec *)obj)->f40 = ((StgRec *)obj)->f0E * 0x10101;
    angles[0] = 0;
    angles[1] = 0x800;
    angles[2] = STG_GET_BYTE_PAIR_HALF(((StgRec *)obj)->f0C, ((StgRec *)obj)->f0D);
    *(s32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout: the matrix at 0x18 */
    *(s32 *)((u8 *)obj + 0x1C) = 0;
    *(s32 *)((u8 *)obj + 0x20) = 0x1000;
    *(s32 *)((u8 *)obj + 0x24) = 0;
    *(s32 *)((u8 *)obj + 0x28) = 0x1000;
    *(s32 *)((u8 *)obj + 0x2C) = 0;
    *(s32 *)((u8 *)obj + 0x30) = 0;
    *(s32 *)((u8 *)obj + 0x34) = 0;
    rotation[0] = 0x1000;
    rotation[1] = 0;
    rotation[2] = 0x1000;
    rotation[3] = 0;
    rotation[4] = 0x1000;
    rotation[5] = 0;
    rotation[6] = 0;
    rotation[7] = 0;
    RotMatrix((SVECTOR *)angles, (MATRIX *)rotation);
    MulMatrix((MATRIX *)((u8 *)obj + 0x18), (MATRIX *)rotation); /* PS1-layout: the matrix at 0x18 */
}


s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void Table_set_row8(s32 (*arg0)[2], s32 arg1, s32 *arg2);
void Pool_defer_classC0_free(u8 *arg0);
extern s32 St18_four_frame_uv_rows[4][2]; /* four 8-byte rows, next label D_80102814 */

/* Class C0 kind 0x0B owns a complete 0x24-byte pool record. */
typedef struct { STG_REC_HEAD_PREFIX u8 f0F; s32 f10; StgPos pos; s32 node_key; u32 f20; } St18UvOwned24;
PS1_LAYOUT(St18UvOwned24, 0x24);
STATIC_ASSERT(STG_OFF(St18UvOwned24, node_key) == 0x1C, uv_node_key_offset);

/* Steps a stage record's 4x4 counter: tick counts 0..3, then step advances; at step 4 the record is
 * released (Pool_defer_classC0_free). Otherwise it looks up step's table entry and passes it, with the word-2
 * address of the Stage_node_pair_read buffer built from the record's key, to Table_set_row8.
 * The (s8) casts on tick/step are needed: without them the compares and the table index change
 * (5, 4 and 1 differing lines; 172 -> 168 B). */
/* FAKEMATCH(frame-pad, edited body): the two pad words reserve sp+0x20..0x27 (frame ruling, 2026-11-07). Same-file Stg_build_object_matrix stores rotation words at sp+0x20 and sp+0x24 in the original asm. */
void St18_play_four_frame_uv_anim_once(ObjHdr *h) {
    St18UvOwned24 *rec = (St18UvOwned24 *)h;
    struct { s32 words[4]; s32 pad[2]; } pair;

    rec->f0C++;
    if ((s8)rec->f0C == 4) {
        rec->f0C = 0;
        rec->f0D++;
        if ((s8)rec->f0D == 4) {
            Pool_defer_classC0_free((u8 *)rec);
            return;
        }
    }
    Stage_node_pair_read(pair.words, rec->node_key, 0, 5);
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair.words[2]), 0, St18_four_frame_uv_rows[(s8)rec->f0D]);
}

u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
s32 Stage_hed_find_node(s32 arg0);

typedef struct { u8 kind; u8 pad1; u8 object_type; u8 pad3[0x9]; s8 frame_tick; s8 frame_index; u8 pad0E[0xE]; s32 node_key; } StgPoolSlotB; /* PS1-layout, partial: the pool slot's first 0x20 bytes */
PS1_LAYOUT(StgPoolSlotB, 0x20);

/* Take a small-pool slot and initialize it as type 0x0B, kind 1.
 * Clear both byte fields and obtain its key with Stage_hed_find_node(0xC0000).
 * Main's takeoff pool-slot handler also calls this allocator.
 */
void Stg_spawn_type_0B(void) {
    StgPoolSlotB *slot;

    slot = (StgPoolSlotB *)Pool_take_classC0_object();
    if (slot != NULL) {
        slot->kind = 1;
        slot->object_type = 0xB;
        slot->frame_index = 0;
        slot->frame_tick = 0;
        slot->node_key = Stage_hed_find_node(0xC0000);
    }
}
