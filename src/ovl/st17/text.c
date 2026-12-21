/* st17 (ST17.BIN): STAGE_AIR_BATTLE, the game's save label "STAGE17" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "ovl/stgrect.h"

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

extern u8 D_800B5320;
extern u8 St17_pool_20_handler_rows[];
extern u8 St17_pool_40_handler_rows[];
extern u8 St17_pool_60_handlers[];
extern u8 St17_effect_kind_handlers[];
extern u8 St17_pool_C0_handlers[];
extern u8 St17_pool_E0_handlers[];

/* Install six stage table addresses in scratchpad 0x58..0x6C and clear D_800B5320.
 * The tables retain their address names because their contents are not identified. */
void St17_install_scratchpad_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&St17_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&St17_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&St17_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&St17_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&St17_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&St17_pool_E0_handlers);
    D_800B5320 = 0;
}

void St17_finish_entry_setup_idle(void);
extern u32 St17_entry_backdrop_lists[], St17_entry_spawn_lists[], St17_entry_scratchpad50_words[], St17_entry_environment_indices[];
extern u8 St17_entry_environment_records[], St17_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st17's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list;
 * D_800B55FE is set to 1; then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step St17_finish_entry_setup_idle follow. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St17_entry_backdrop_lists[D_800C1B61[0]]));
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
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &St17_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St17_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St17_environment_blocks[St17_entry_environment_indices[entry] * 8], &St17_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    St17_finish_entry_setup_idle();
}

/* Stg_entry_setup calls this empty stage-specific hook immediately after Map_overlay_select_stage_row(0). */
void St17_finish_entry_setup_idle(void) {}

extern s8 D_800C1B62[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
/* Dispatch the stage controller through St17_area_handler_rows using the two entry bytes,
 * passing D_800989F8 as the controller record. The table roles are not identified.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St17_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* The air battle area table selects this empty callback.
 * St17_shared_area_scene_handlers word 0. */
void St17_step_air_battle_area_00_idle(StgRec *unused_0) {}

/* The air battle area table selects this empty callback.
 * St17_shared_area_scene_handlers word 1. */
void St17_step_air_battle_area_01_idle(StgRec *unused_0) {}

/* The air battle area table selects this empty callback.
 * St17_shared_area_scene_handlers word 2. */
void St17_step_air_battle_area_02_idle(StgRec *unused_0) {}

s32 Sce_flag_test(u32 n);
void Scene_start_transition(s32 mode);

/* Starts scene modes 0x34 through 0x37 for the air battle.
 * The later modes wait for the preceding battle phase to set its
 * completion flag (0x605, 0x606 or 0x607). */
void St17_step_air_battle_transitions(StgRec *controller) {
    switch (controller->f04) {
    case 0:
        Scene_start_transition(0x34);
        controller->f04++;
        break;
    case 1:
        if (Sce_flag_test(0x605) != 0) {
            Scene_start_transition(0x35);
            controller->f04++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x606) != 0) {
            Scene_start_transition(0x36);
            controller->f04++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x607) != 0) {
            Scene_start_transition(0x37);
            controller->f04++;
        }
        break;
    case 4:
        break;
    }
}

void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

/* Per-frame update: saves the transform as the previous-frame copy and, on the first frame (f08 is 0),
 * initialises the record (Table_lookup_entry_stage) and advances f08. Then calls Actor_anim_select_yaw_pose when the byte fAC
 * differs from fAD, else Actor_anim_tick_b. */
void St17_init_and_step_model_clip(ObjHdr *obj) {
    u32 cur;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->prev_anim_id = ((StgRec *)obj)->anim_id;
    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, 0);
        ((StgRec *)obj)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)obj, 0x200, 0);
        ((StgRec *)obj)->f15E = 0x4210;
        ((StgRec *)obj)->f78 = 0;
        ((StgRec *)obj)->anim_id = 0;
        ((StgRec *)obj)->prev_anim_id = 0xFF;
        ((StgRec *)obj)->f08++;
    }
    cur = (u8)((StgRec *)obj)->anim_id; /* the (u8) is needed: without it 1 line differs */
    if (cur != ((StgRec *)obj)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, cur, 0);
        return;
    }
    Actor_anim_tick_b(obj);
}

extern u32 St17_axis_motion_phases[];

/* Runs the state handler of a stage record: calls the function that the table St17_axis_motion_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St17_dispatch_axis_motion_phase(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_axis_motion_phases[obj->f09])(obj);
}

void Actor_anim_tick_b(void *rec);

/* Initializes the actor model and clip, then steps its X or Z position according to f0C.
 * Saves the current transform and advances the animation every call. */
void St17_step_actor_axis_motion(StgRec *actor) {
    if (actor->state == 0) {
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, actor->f03, 0);
        actor->state++;
    }
    switch (actor->f0C) {
    case 1:
        actor->pos.x++;
        break;
    case 2:
        actor->pos.z -= 6;
        break;
    case 3:
        actor->pos.z += 2;
        break;
    }
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    Actor_anim_tick_b(actor);
}

#include "psyq/libc.h"

void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St17_row_table_actor_states[];

typedef void St17Hdl(StgRec *, u8 *);

/* Per-frame step of a stage object with a mode handler: copies the position, fixed-point position and rotation to their second copies,
 * stores a random halfword in f32E (the first halfword after the 0x328 group's header), runs the mode handler St17_row_table_actor_states[f08] on the
 * object and its 0x328 group, starts the animation (Actor_anim_select_yaw_pose, from fAC and f0C) when the byte fAC differs from fAD, else steps it
 * (Actor_anim_tick_b), queues the collision test (Hit_queue_test, kind 1) and remembers fAC in fAD. fAC is read as an unsigned byte, as the
 * original does. St17_pool_20_kind_0A_handlers[1]: sub 1 of the type-0x0A table (entry 0x0A of St17_pool_20_handler_rows). */
void St17_step_type_0A_sub_1_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    u16 *grp; /* the 0x328 group: its first halfword f328 is the handler's second argument, grp[3] is f32E */
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    grp = (u16 *)((u8 *)obj + 0x328); /* PS1-layout: the group starts at f328 */
    grp[3] = rand();
    PS1_FN(St17Hdl, St17_row_table_actor_states[obj->f08])(obj, (u8 *)grp /* PS1-layout: the 0x328 group */);
    if ((u8)obj->anim_id != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, obj->f0C);
    } else {
        Actor_anim_tick_b(obj);
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0);
    obj->prev_anim_id = obj->anim_id;
}

void Table_lookup_entry_alt(u8 *rec, u8 *key);
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, u8 *entry_val);

/* The block St17_init_row_table sets up (its second argument, the record's 0x328 group; PS1-layout, offsets from the block): a flag
 * halfword, three row positions from 0xC, three more from 0x24 and three word pairs from 0x3C, one entry per row. */
typedef struct {
    u8 pad0[4];
    u16 damage_flags;                        /* 0x04 */
    u8 pad6[6];
    StgPos pos[3];                  /* 0x0C */
    StgPos ofs[3];                  /* 0x24 */
    struct { s32 a, b; } words[3];  /* 0x3C */
} St17RowBlk;
PS1_LAYOUT(St17RowBlk, 0x54);

/* Set-up of a stage object and its three-entry block in blk (entries 8 bytes apart): flags 0x42, the 0x200 size words and
 * colour, then for entry i the halfwords x, y, 0x200 at +0xC, 0, y - 200, (i - 1) * 400 - 200 at +0x24 and two cleared words
 * at +0x3C; entry 0's x moves 0x100 left and entry 1's 0x100 right before Stg_row_table_alloc builds from +0xC. Counts byte +8. */
void St17_init_row_table(StgRec *obj, u8 *blk_arg) {
    St17RowBlk *blk = (St17RowBlk *)blk_arg;
    s8 i; /* stays s8: the asm sign-extends it each pass; s32 changes 26 lines and shrinks the function from 284 to 248 B */

    obj->f00 |= 0x42;
    Table_lookup_entry_alt((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f78 = 0;
    blk->damage_flags = 1;
    i = 0;
    do {
        blk->pos[i].x = obj->pos.x;
        blk->pos[i].y = obj->pos.y; /* read pos.y again: a cached local changes 18 lines, 284 -> 280 B */
        blk->pos[i].z = 0x200;
        blk->ofs[i].x = 0;
        blk->ofs[i].y = obj->pos.y - 200;
        blk->ofs[i].z = (i - 1) * 400 - 200;
        blk->words[i].a = blk->words[i].b = 0;
        i++;
    } while (i < 3);
    blk->pos[0].x -= 0x100;
    blk->pos[1].x += 0x100;
    Stg_row_table_alloc(obj, 0, (u8 *)blk->pos);
    obj->f08++;
}

void St17_apply_row_hit_to_stage_health(StgRec *obj, u8 *record_bytes);
void St17_register_row_hit_points(StgRec *rec, u8 *obj);

/* Mode 1 of the row-table actor. Apply the previous hit report to stage
 * health, then register the three row hit points for the next pass. */
void St17_step_row_table_hits(StgRec *actor, u8 *row_work) {
    St17_apply_row_hit_to_stage_health(actor, row_work);
    St17_register_row_hit_points(actor, row_work);
}

#include "distbyte.h"
extern s16 D_800C1B6C;
extern u32 D_800C1C84[];

/* Inspect three sub-record hit words and use the last qualifying word.
 * If enabled and the scene permits it, reduce D_800C1B6C and play the hit sound;
 * otherwise use sound 0xA3. The owning object is not identified. */
void St17_apply_row_hit_to_stage_health(StgRec *obj, u8 *record_bytes) {
    u16 cur;
    u8 *p;
    u32 v;
    u32 found;
    s8 i; /* narrow index: the asm sign-extends it each pass */

    i = 0;
    found = 0;
    do {
        p = record_bytes + i * 8; /* entry pointer kept in a local: the one-expression form adds the operands in the other order */
        v = *(u32 *)(p + 0x3C); /* PS1-layout */
        if ((v & 0x00FFFFFF) && (v & 0x1C000000)) {
            found = v;
        }
        i++;
    } while (i < 3);
    if ((s16)found != 0) {
        if (((St17RowBlk *)record_bytes)->damage_flags & 1) {
            if (*(u16 *)D_800C1C84 == 0) { /* PS1-layout */
                Camera_set_shake_from_distance(0x1E, 0x400, 0x2800, (s16 *)&((StgMove *)obj)->pos);
                cur = D_800C1B6C;
                cur -= found;
                D_800C1B6C = cur;
                if ((s16)cur <= 0) {
                    D_800C1B6C = 0;
                    *(u16 *)(record_bytes + 4) &= 0xFFFE; /* PS1-layout */
                }
                Sound_queue_command_at(0xA0, &((StgMove *)obj)->pos);
            }
        } else {
            Sound_queue_command_at(0xA3, &((StgMove *)obj)->pos);
        }
    }
}

s32 Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

/* Runs after St17_apply_row_hit_to_stage_health: for each of the three 8-byte hit entries at +0x3C, calls Nearobj_append_single with the entry's
 * +0x24 slot (arg f01 of rec) and then clears the hit word. */
void St17_register_row_hit_points(StgRec *rec, u8 *obj) {
    s8 i; /* narrow index: the asm sign-extends it each pass */
    s32 off;

    for (i = 0; i < 3; i++) {
        off = i * 8;
        Nearobj_append_single(obj + (off + 0x24), 0x140, 0, 0, rec->f01, obj + (off + 0x3C), 0x02000000, 0, 0x80); /* PS1-layout */
        *(u32 *)(obj + off + 0x3C) = 0; /* PS1-layout */
    }
}
