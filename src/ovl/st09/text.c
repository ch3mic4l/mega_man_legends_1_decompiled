/* st09 (ST09.BIN): STAGE_RUINS, the game's save label "Ruins" (docs/stages.md). */
#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "ovl/stgrect.h"
#include "bearing.h"
#include "stgmove.h"

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

void Stg_actor_reaction_turn_quarter(StgRec *h);

void Camera_step_scene_script(void);
void Scene_step_script_record(void);


void Pool_release_small_effect(u8 *rec);

void Pool_defer_classE0_free(u8 *rec);

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern u8 St09_pool_20_handler_rows[];
extern u8 St09_pool_40_handler_rows[];
extern u8 St09_pool_60_handlers[];
extern u8 St09_effect_kind_handlers[];
extern u8 St09_pool_C0_handlers[];
extern u8 St09_pool_E0_handlers[];
/* Stores the addresses of St09_pool_20_handler_rows, St09_pool_40_handler_rows, St09_pool_60_handlers, St09_effect_kind_handlers, St09_pool_C0_handlers and St09_pool_E0_handlers into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St09_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St09_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St09_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St09_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St09_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St09_pool_E0_handlers);
}

extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern s8 D_800C356D;
extern u8 St09_entry_0_trigger_0_dest_stage;
extern u8 St09_entry_1_trigger_0_dest_stage;
extern u8 St09_entry_2_trigger_0_dest_entry;
extern u32 St09_entry_spawn_lists[];
extern u32 St09_entry_scratchpad50_words[];
extern u8 St09_entry_environment_records[];
extern u32 St09_entry_environment_indices[];
extern u8 St09_environment_blocks[];
extern u32 St09_entry_map_rows[];
void St09_entry_setup_set_flag_16(void);

/* The set-up of the entry D_800C1B61 selects (the controller calls it once per entry, then its next step, St09_entry_setup_set_flag_16): the entry's row of the
 * rectangle table (stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50,
 * then the spawn list (Stage_spawn_entry_list, with the place D_800C356D), the block and record (Scene_apply_environment) and Map_overlay_select_stage_row with the entry's word.
 * Entry-specific: entries 0 and 1 set a byte (St09_entry_0_trigger_0_dest_stage, St09_entry_1_trigger_0_dest_stage) to 0x1B when the scene D_800C1B62 is 7 or later, else 3; entry 2 sets
 * St09_entry_2_trigger_0_dest_entry to 1 when scene flag 6 is set and flag 0x2C is not (Sce_flag_test), else 0; the player's f44E becomes 1. This copy does not
 * call Backdrop_load_layers first, unlike most of the family. */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    entry = D_800C1B61[0];
    rect_off = entry * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    pl = (PL_WORK *)Player_work;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    switch (entry) {
    case 0:
        if (D_800C1B62[0] >= 7) {
            St09_entry_0_trigger_0_dest_stage = 0x1B;
        } else {
            St09_entry_0_trigger_0_dest_stage = 3;
        }
        break;
    case 1:
        if (D_800C1B62[0] >= 7) {
            St09_entry_1_trigger_0_dest_stage = 0x1B;
        } else {
            St09_entry_1_trigger_0_dest_stage = 3;
        }
        break;
    case 2:
        if (Sce_flag_test(6) != 0 && Sce_flag_test(0x2C) == 0) {
            St09_entry_2_trigger_0_dest_entry = 1;
        } else {
            St09_entry_2_trigger_0_dest_entry = 0;
        }
        break;
    }
    pl->f44E = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St09_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St09_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St09_environment_blocks[St09_entry_environment_indices[rec] * 8], &St09_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(St09_entry_map_rows[D_800C1B61[0]]);
    St09_entry_setup_set_flag_16();
}

extern s32 D_800989FC;

/* Calls Sce_flag_set(0x16) and clears D_800989FC. */
void St09_entry_setup_set_flag_16(void) {
    Sce_flag_set(0x16U);
    D_800989FC = 0;
}

extern u32 St09_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls a handler: the table St09_area_handler_rows[D_800C1B62[0]] is indexed by the signed byte D_800C1B61, and the handler gets the record D_800989F8.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St09_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void St09_load_entry_actor_slots(s8 mode);

/* Stage state machine on f04. If Sce_flag_test(0x7B0) is set: Scene_start_transition(0) and return. State 0: if Sce_flag_test(0xC) is clear, St09_load_entry_actor_slots(0) and f04 = 1, else f04 = 0xFF. State 1: once Sce_flag_test(0x60C) is set, Scene_start_transition(0x17), SCENE_STATE_BYTE = 0 and f04 = 0xFF. */
void St09_step_flag_transition(StgRec *r) {
    s32 s;

    if (Sce_flag_test(0x7B0U) != 0) {
        Scene_start_transition(0);
        return;
    }
    s = r->f04;
    if (s != 1) {
        if (s >= 2) {
            return;
        }
        if (s != 0) {
            return;
        }
        if (Sce_flag_test(0xCU) == 0) {
            St09_load_entry_actor_slots(0);
            r->f04 = 1;
        } else {
            r->f04 = 0xFF;
        }
    } else if (Sce_flag_test(0x60CU) != 0) {
        Scene_start_transition(0x17);
        SCENE_STATE_BYTE = 0;
        r->f04 = 0xFF;
    }
}

/* If Sce_flag_test(0x7B0) is set, calls Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0(StgRec *r) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

extern u32 St09_scene_f04_handlers[];

/* Calls the handler St09_scene_f04_handlers[f04] with the record. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *rec) {
    PS1_FN(StgFn, St09_scene_f04_handlers[rec->f04])(rec);
}

void Cd_enqueue_2(s32 file, s32 routine, s32 extra);
void Sound_key_off_voices_15_to_23(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32 offset_x, s32 offset_y, s32 offset_z);
void Scene_reset_script_counters(void);
void Stg_run_queued_obj_handlers(void);
void Player_clear_request(void);
void Moji_work_stop_all(void);
void Math_round_fixed_to_s16(s32 *fix, s16 *pos);
void Pool_apply_flags(s32 a, s32 b);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
extern u8 D_800A395C;
extern u32 D_800BC7F0;
extern u8 St09_junk_shop_scene_cues[];
extern u8 St09_junk_shop_camera_commands[];
extern u32 St09_spawned_slot_actors[];

/* The cutscene controller record (PS1-layout: overlaps StgRec's f0C and fA4, so it is its own type): a phase byte at 6, a frame counter at 0xC and the
 * address of its table of handler entries at 0xA4. */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01[0x5];
    u8 phase;         /* 0x06, the phase */
    u8 pad07[0x5];
    s32 phase_timer;         /* 0x0C, frames left in the phase */
    u8 pad10[0x94];
    u32 cues;        /* 0xA4, address of a table of Stg09HdlEnt (PS1_P) */
} Stg09Cut;
PS1_LAYOUT(Stg09Cut, 0xA8);

/* An entry of the controller's handler table: a code byte (0xFF ends the use of the table) and the handler address. */
typedef struct {
    u8 code;        /* 0x00 */
    u8 pad01[0x3];
    u32 fn;         /* 0x04, address of a handler (PS1_FN) */
} Stg09HdlEnt;
PS1_LAYOUT(Stg09HdlEnt, 8);

/* The junk shop husband's cutscene (scene 0x17, after his talk, event 0x60C; the scene handler St09_scene_f04_handlers points at): walks
 * the player in, turns him toward the husband once flag 0x60D is set and, once flag 0xC is set, releases the player and puts
 * him back at the fixed position (docs/pc-playthrough.md P12).
 * Cutscene state machine on f06 (record argument; PL_WORK at Player_work and the record St09_spawned_slot_actors[0] are also used). 0: once Actor_end_check(player) is nonzero, sets the player's kind = 3, f09 = 1, saved fixed position (0x58620000, 0xFDBF0000, 0x1D8B0000), saved rotation y = 0xDD4 and f448 = 0x30, sets a counter fC = 0x1E, calls Pool_apply_flags(0x3FE, 5) and ORs 3 into f00 and f06 of the scene record. 1: counts fC down and, when it reaches 0, sets fC = 0x24, f06 + 1, scene f09 = 1 and the halfword at +0xA = 0. 2: once Sce_flag_test(0x60D) is set, turns the player (f448 = 0xD on the first tick, then savedRot.y steps toward the scene record with Bearing_step_yaw, step limit 0x20, until fC runs out, then f448 = 0x30 and f06 + 1); state 2 then always falls into 3: once Sce_flag_test(0xC) is set, Actor_work_clear(player), f00 = 0, D_800A395C = 1, Pool_apply_flags(0x3FE, 0xA) and ORs 3 into f00 and f06 of the scene record. After the switch, while f06 is 1 or 2 it calls the handler named by the entry at fA4 unless its code is 0xFF; if Scene_check_skip_request() is then nonzero it stops sounds and Moji (Stg_run_queued_obj_handlers, Moji_work_stop_all, Player_clear_request, Cd_enqueue_2(0, 1, 0), Sound_key_off_voices_15_to_23), sets f06 = 3, Sce_flag_set(0xC) and puts the player back at the fixed position with rotation y = 0x961. */
void Stg_step_junk_shop_husband_scene(StgRec *h) {
    Stg09Cut *cut = (Stg09Cut *)h; /* PS1-layout */
    StgRec *scene = PS1_P(StgRec, St09_spawned_slot_actors[0]);
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (cut->phase) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            Scene_reset_script_counters();
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St09_junk_shop_camera_commands);
            cut->cues = PS1_A(St09_junk_shop_scene_cues);
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0x58620000;
            pl->savedFix.y = 0xFDBF0000;
            pl->savedFix.z = 0x1D8B0000;
            pl->fBD |= 0x10;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values); /* PS1-layout */
            pl->savedRot.y = 0xDD4;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            cut->phase_timer = 0x1E;
            cut->phase++;
            Pool_apply_flags(0x3FE, 5);
            scene->f00 |= 3;
            scene->f06 |= 3;
        }
        break;
    case 1:
        cut->phase_timer--;
        if (cut->phase_timer == 0) {
            cut->phase_timer = 0x24;
            cut->phase++;
            scene->f09 = 1;
            STG_SET_BYTE_PAIR(scene->state, scene->f0B, 0, 0);
        }
        break;
    case 2:
        if (Sce_flag_test(0x60D) != 0) {
            if (cut->phase_timer == 0x24) {
                pl->f448 = 0xD;
            }
            if (cut->phase_timer != 0 && --cut->phase_timer != 0) {
                pl->savedRot.y = (pl->savedRot.y + Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&scene->pos, pl->savedRot.y, 0x20)) & 0xFFF;
            } else {
                pl->f448 = 0x30;
                cut->phase++;
            }
        }
        /* fallthrough */
    case 3:
        if (Sce_flag_test(0xC) != 0) {
            Actor_work_clear((u8 *)pl);
            cut->f00 = 0;
            D_800A395C = 1;
            Pool_apply_flags(0x3FE, 0xA);
            scene->f00 |= 3;
            scene->f06 |= 3;
        }
        break;
    }
    if (cut->phase != 0) {
        if (cut->phase < 3) {
            Stg09HdlEnt *ent = PS1_P(Stg09HdlEnt, cut->cues);

            if (ent->code != 0xFF) {
                PS1_FN(StgHdlFn, ent->fn)((StgHdlRec *)cut);
            }
        }
        if (cut->phase != 0 && cut->phase < 3 && Scene_check_skip_request() != 0) {
            Stg_run_queued_obj_handlers();
            Moji_work_stop_all();
            Player_clear_request();
            Cd_enqueue_2(0, 1, 0);
            Sound_key_off_voices_15_to_23();
            cut->phase = 3;
            Sce_flag_set(0xC);
            pl->savedFix.x = 0x58620000;
            pl->savedFix.y = 0xFDBF0000;
            pl->savedFix.z = 0x1D8B0000;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values); /* PS1-layout */
            pl->savedRot.y = 0x961;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
        }
    }
}

/* Calls Camera_step_scene_script() then Scene_step_script_record(). */
void Stg_step_camera_and_scene_scripts(void) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u32 Scene_slot_actors[]; /* main's table of actor addresses */
typedef struct {
    u8 slot;
    u8 pad1[0x13];
} DispEnt; /* 0x14-byte entry, byte 0 is the actor slot */
PS1_LAYOUT(DispEnt, 0x14);
extern DispEnt St09_entry_slot_spawn_record[];
u8 *Scene_spawn_record(u8 *spawn_record);
extern s32 St09_spawned_slot_mask;

/* Clears St09_spawned_slot_mask; if mode is 0, for the one entry St09_entry_slot_spawn_record[0]: calls Scene_spawn_record on it, sets St09_spawned_slot_actors[slot] = Scene_slot_actors[slot] (slot is the entry's .slot), clears mask 0x20 in that record's f06 and sets the slot's flag (0x80000000 >> slot) in St09_spawned_slot_mask. */
void St09_load_entry_actor_slots(s8 mode) {
    s16 i; /* asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    s32 slot;
    u32 addr;

    St09_spawned_slot_mask = 0;
    if (mode == 0) {
        i = 0;
        do {
            slot = St09_entry_slot_spawn_record[i].slot;
            Scene_spawn_record((u8 *)&St09_entry_slot_spawn_record[i]);
            i++;
            addr = St09_spawned_slot_actors[slot] = Scene_slot_actors[slot];
            PS1_P(StgRec, addr)->f06 &= 0xDF;
            St09_spawned_slot_mask |= (1U << 31) >> slot;
        } while (i <= 0);
    }
}

s32 Pool_class_of_id(u32 id);

/* Runs the queued stage objects: each set bit of the queue mask (St09_spawned_slot_mask, bit 31 first) names a record in St09_spawned_slot_actors; class 0x20 records call a handler from the two-level table at scratchpad +0x58 (by kind, then sub), class 0x60 from the table at +0x60 (by kind). The state byte (+8) is set to 2 before the call and the bit is cleared afterwards. */
void Stg_run_queued_obj_handlers(void) {
    s32 i = 0;

    if (St09_spawned_slot_mask != 0) {
        do {
            if (St09_spawned_slot_mask & ((1u << 31) >> i)) {
                StgRec *obj = PS1_P(StgRec, St09_spawned_slot_actors[i]);

                switch (Pool_class_of_id(obj->f01)) {
                case 0x20:
                    obj->f08 = 2;
                    PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[obj->f02])[obj->f04])((ObjHdr *)obj);
                    break;
                case 0x60:
                    obj->f08 = 2;
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[obj->f02])((ObjHdr *)obj);
                    break;
                }
                St09_spawned_slot_mask &= ~((1u << 31) >> i);
            }
            i++;
        } while (St09_spawned_slot_mask != 0);
    }
}


/* If the flag (0x80000000 >> slot) is set in St09_spawned_slot_mask: takes the record St09_spawned_slot_actors[slot], and if Pool_class_of_id(f01) returns 0x20 or 0x60 sets f08 = 2 and calls the handler tab[f04], where tab = the table at word f02 of the table whose address is in scratchpad 0x58. Then clears the flag. */
void Stg_spawn_queue_run_slot(s8 slot) {
    s32 kind;
    StgRec *rec;
    u32 *disp;
    u32 *tab;

    if (St09_spawned_slot_mask & ((1U << 31) >> slot)) {
        rec = PS1_P(StgRec, St09_spawned_slot_actors[slot]);
        kind = Pool_class_of_id(rec->f01);
        if ((kind == 0x20) || (kind == 0x60)) {
            rec->f08 = 2;
            disp = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)));
            tab = PS1_P(u32, disp[rec->f02]);
            PS1_FN(ObjCall, tab[rec->f04])((ObjHdr *)rec);
        }
        St09_spawned_slot_mask &= ~((1U << 31) >> slot);
    }
}

void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);

/* The two child records Stg_obj_links_update moves (halfwords at +0x1C..0x20, PS1-layout). */
typedef struct {
    u8 pad00[0x1C];
    u16 x;          /* 0x1C */
    u16 y;          /* 0x1E */
    u16 z;          /* 0x20 */
} Stg09Mark;
PS1_LAYOUT(Stg09Mark, 0x22);

/* The group at 0x328 of the record as Stg_obj_links_update sees it (PS1-layout, offsets from 0x328): the flags, a halfword at +8, the 8 bytes at +0xC and the word at
 * +0x14 (the object Nearobj_append_single is started on), the turn step at +0x3C, the addresses of the two child records at +0x44 and the loop index at +0x4C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[6];
    u16 attack;        /* 0x08 */
    u8 pad0A[2];
    StgPos near_pos;      /* 0x0C */
    u32 hit;        /* 0x14 */
    u8 pad18[0x24];
    u16 turn;       /* 0x3C */
    u8 pad3E[6];
    u32 mark[2];    /* 0x44, addresses of Stg09Mark (PS1_P) */
    s32 idx;        /* 0x4C */
} Stg09GrpFx;
PS1_LAYOUT(Stg09GrpFx, 0x50);

extern u32 St09_obj_links_handlers[];
extern s16 St09_child_side_offsets[];
extern StgPos St09_child_step_saved_position;
extern StgPos32 St09_child_step_saved_fixed_position;
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_anim_step_pose(void *rec);
void Actor_pose_build_yaw(u8 *);

/* The linked-object actor's per-frame entry (the one-word kind table St09_pool_20_kind_02_subhandlers): saves the motion block, runs its mode
 * handler (St09_obj_links_handlers[f08]: Stg_obj_init_links, Stg_obj_links_step_head_track, ...), steps or restarts its animation
 * (Actor_anim_step_pose / Actor_anim_select_no_yaw_pose) and draws it (Actor_pose_build_yaw). Then moves each of its two linked records to the point
 * St09_child_side_offsets[i] turned by its heading, and queues Nearobj_append_single above f180[0] when f00 mask 0x02 and group flag 0x04 are set. */
void Stg_obj_links_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    Stg09GrpFx *grp;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f32A = rand();
    PS1_FN(StgFn, St09_obj_links_handlers[obj->f08])(obj);
    grp = (Stg09GrpFx *)((u8 *)obj + 0x328); /* PS1-layout */
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_step_pose(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x13A)) = grp->turn;
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    grp->idx = 0;
    do {
        St09_child_step_saved_position = ((StgMove *)obj)->pos;
        St09_child_step_saved_fixed_position = ((StgMove *)obj)->fix;
        obj->f64 = obj->f56;
        ((StgMove *)obj)->pos = *(StgPos *)&obj->f180[2]; /* PS1-layout */
        ((StgMove *)obj)->fix.x = (s32)((u32)((StgMove *)obj)->pos.x << 16);
        ((StgMove *)obj)->fix.y = (s32)((u32)((StgMove *)obj)->pos.y << 16);
        ((StgMove *)obj)->fix.z = (s32)((u32)((StgMove *)obj)->pos.z << 16);
        obj->f56 = (grp->turn + (u16)obj->f56) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0, -0x200, St09_child_side_offsets[grp->idx]);
        PS1_P(Stg09Mark, grp->mark[grp->idx])->x = ((StgMove *)obj)->pos.x;
        PS1_P(Stg09Mark, grp->mark[grp->idx])->y = ((StgMove *)obj)->pos.y;
        PS1_P(Stg09Mark, grp->mark[grp->idx])->z = ((StgMove *)obj)->pos.z;
        ((StgMove *)obj)->pos = St09_child_step_saved_position;
        ((StgMove *)obj)->fix = St09_child_step_saved_fixed_position;
        obj->f56 = obj->f64;
        grp->idx++;
    } while (grp->idx < 2);
    if ((obj->f00 & 2) && (grp->flags & 4)) {
        grp->near_pos = *(StgPos *)&obj->f180[0]; /* PS1-layout */
        grp->near_pos.y = grp->near_pos.y + 0x1E;
        Nearobj_append_single((u8 *)grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, grp->attack | 0x4880000, 0x800000, 0);
    }
    grp->hit = 0;
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St09_linked_actor_collision_bounds[]; /* the overlay table whose address f78 holds */

/* The two record addresses at 0x368 of this object's record (PS1-layout: the bytes of StgRec's f368..f36E; the third address is f370;
 * the st1d copy's St1dLinks). */
typedef struct {
    u32 link_a; /* 0x368 */
    u32 link_b; /* 0x36C */
} St09Links;
PS1_LAYOUT(St09Links, 8);

/* Stg_obj_init_links: first-mode handler of a stage record (obj). Clears the halfwords f54 and f58 and the words +0x64, +0x44 and +0x48, ORs 2 into the flags byte f00, calls
 * Table_lookup_entry_stage(obj, 0), sets the constants 0x02000200 (+0x158), 0x200 (+0x15C), 0x26 (+0x328) and 4 (+0x360), clears the words +0x32C, +0x330, +0x33C, +0x340 and
 * the halfwords +0x35C, +0x35E, +0x364, hands +0x34C to Chase_init with the byte +0xF of the record's table row (D_80098844[f02]) and -0x60, and looks
 * up three other records with Nearobj_lookup_id: the one named by the signed byte f0D (address stored at +0x368), the one named by its byte +0xD (+0x36C) and the
 * one named by the byte +0xE of the first (+0x370). It also sets f78 to the address of an overlay table, f10 = 0, mode 1, state 0, the three halfwords f6E, fB0 and fB2
 * to the table row's byte +8 times 0x10, calls Actor_anim_select_yaw_pose(obj, 0, 0) and sets f15E = 0x4210. What the looked-up records are is not known. */
void Stg_obj_init_links(StgRec *obj) {
    s32 scale;
    u8 *link_a;
    St09Links *links = (St09Links *)((u8 *)obj + 0x368); /* PS1-layout */

    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is set again below */
    obj->f328 = 0x26;
    STG_SET_HALF_PAIR(obj->f32C, obj->f32E, 0, 0);
    STG_SET_HALF_PAIR(obj->f330, obj->f332, 0, 0);
    obj->f33C = 0;
    obj->f340 = 0;
    Chase_init((u8 *)obj + 0x34C, PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xF], -0x60); /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
    obj->f35C = 0;
    obj->f35E = 0;
    obj->f364 = 0;
    obj->f360 = 4;
    link_a = Nearobj_lookup_id(obj->f0D);
    links->link_a = PS1_A(link_a);
    links->link_b = PS1_A(Nearobj_lookup_id((s8)link_a[0xD])); /* PS1-layout */
    obj->f370 = PS1_A(Nearobj_lookup_id((s8)PS1_P(u8, links->link_a)[0xE])); /* PS1-layout */
    scale = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8] * 0x10;
    obj->f78 = PS1_A(St09_linked_actor_collision_bounds);
    obj->f10 = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    obj->f6E = scale;
    obj->fB0 = scale;
    obj->fB2 = scale;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f15E = 0x4210;
}

s32 Stg_obj_links_check_hit(StgRec *);
extern u32 St09_linked_actor_modes[];

/* The group at 0x328 of the record as the wrapper Stg_obj_links_step_spin sees it (PS1-layout, offsets from 0x328): the flags at the start, a countdown halfword at +0xA,
 * countdowns at +0x34 and +0x36, the heading at +0x3C, the halfword at +0x38, the addresses of three objects at +0x40, +0x44 and +0x48 and of the effect record at +0x50. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x8];
    s16 hit_damage;         /* 0x0A */
    u8 pad0C[0x28];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u16 death_timer;        /* 0x38 */
    u8 pad3A[0x2];
    u16 turn;        /* 0x3C */
    u8 pad3E[0x2];
    u32 link_a;        /* 0x40, address of an object (PS1_P) */
    u32 link_b;        /* 0x44, address of an object (PS1_P) */
    u32 link_c;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x4];
    u32 death_fx;        /* 0x50, address of the effect record (PS1_P) */
} Stg09Grp328;
PS1_LAYOUT(Stg09Grp328, 0x54);

/* Mode 1 step of the linked-object actor (init Stg_obj_init_links): contact flag 0x100 (Chase_step_toward_player_with_yaw), the hit test on group flag 2, a head turn
 * toward the player (group f3C, limit 0x40, kept inside a window), the f09 handler, then on the done flag the next f09;
 * counts its timers down and on group flag 0x800 a timed effect. Also in st1d. */
void Stg_obj_links_step_head_track(StgRec *r) {
    Stg09Grp328 *g = (Stg09Grp328 *)((u8 *)r + 0x328); /* PS1-layout */
    StgFx *fx;
    s32 base;
    s16 turn; /* the s32 bearing narrowed to a halfword, as in the original: an s32 local changes the code and the size */

    if (Chase_step_toward_player_with_yaw((u8 *)r + 0x34C /* PS1-layout */, (u8 *)r, (r->f56 + (u16)r->f364) & 0xFFF) != 0) {
        r->f328 |= 0x100;
    } else {
        r->f328 &= 0xFEFF;
    }
    if (g->flags & 2) {
        Stg_obj_links_check_hit(r);
    }
    base = (r->f56 + g->turn) & 0xFFF; /* a local: passed straight, cc1 narrows the load of f56 to lhu */
    turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, base, 0x40);
    r->f64 = turn;
    if (((g->turn + turn + 0x500) & 0xFFF) < 0xA00) {
        g->turn = g->turn + turn;
    }
    PS1_FN(StgFn, St09_linked_actor_modes[r->f09])(r); /* reread, not cached in a local: a local is 44 differing lines, 716 -> 720 B (formlint) */
    if (g->flags & 1) {
        switch (r->f09) {
        case 6:
            r->f09 = 8;
            break;
        case 7:
            r->f09 = 9;
            break;
        case 4:
            r->f09 = 1;
            break;
        case 12:
            r->f09 = 3;
            break;
        case 0:
        case 3:
        case 11:
        case 13:
            if (g->flags & 0x100) {
        case 8:
        case 9:
                r->f09 = 4;
            } else {
        default:
                r->f09 = 0;
            }
            break;
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        g->flags &= 0xFFFE;
    }
    if (g->f34 != 0) {
        g->f34 -= 1;
    }
    if (g->hit_damage != 0) {
        g->hit_damage -= 1;
    }
    if (g->f36 != 0) {
        g->f36 -= 1;
    }
    if (g->flags & 0x800) {
        g->death_timer -= 1;
        if ((s16)g->death_timer < 0) {
            fx = (StgFx *)Pool_take_small_effect();
            g->death_fx = PS1_A(fx);
            if (fx != 0) {
                fx->flag = 5;
                PS1_P(StgFx, g->death_fx)->kind = 0x80; /* f50 read three times: one cached local gives 9 differing lines, 716 -> 708 B (formlint) */
                PS1_P(StgFx, g->death_fx)->f3 = 0x41;
                PS1_P(StgFx, g->death_fx)->pos = r->pos;
            }
            Pool_defer_class20_free((u8 *)r);
            Pool_release_small_effect(PS1_P(u8, g->link_b));
            Pool_release_small_effect(PS1_P(u8, g->link_c));
            PS1_P(StgRec, g->link_a)->f0F |= 2;
            Stage_pickup_drop_row(r, (StgPos *)r->f180, 0);
            Sound_queue_command_at(0xA1, (StgPos *)r->f180);
        }
    }
}

/* Mode 4 step of the linked-object actor (init Stg_obj_init_links): the hit test on group flag 2, turns its part angle (+0x364) each frame, runs the f09
 * handler and on the done flag goes on to f09 8, 9 or 2; on group flag 0x800 a timed kind 5 effect with sound 0xA1.
 * Also in st1d. */
void Stg_obj_links_step_spin(StgRec *r) {
    Stg09Grp328 *g = (Stg09Grp328 *)((u8 *)r + 0x328); /* PS1-layout */
    StgFx *fx;
    StgPos *pos;

    if (g->flags & 2) {
        Stg_obj_links_check_hit(r);
    }
    r->f364 = ((u16)r->f364 - 0x80 - *(u8 *)&r->f32A) & 0xFFF;
    PS1_FN(StgFn, St09_linked_actor_modes[r->f09])(r);
    if (g->flags & 1) {
        switch (r->f09) { /* f09 read again after the handler call, which may change it (one cached local: 18 differing lines, formlint) */
        case 6:
            r->f09 = 8;
            break;
        case 7:
            r->f09 = 9;
            break;
        default:
            r->f09 = 2;
            break;
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        g->flags &= 0xFFFE;
    }
    if (g->hit_damage != 0) {
        g->hit_damage -= 1;
    }
    if (g->flags & 0x800) {
        *(u16 *)&g->f36 -= 1;
        if (g->f36 < 0) {
            fx = (StgFx *)Pool_take_small_effect();
            g->death_fx = PS1_A(fx);
            if (fx != 0) {
                fx->flag = 5;
                PS1_P(StgFx, g->death_fx)->kind = 0x80; /* f50 read three times: one cached local gives 9 differing lines, 448 -> 440 B (formlint) */
                PS1_P(StgFx, g->death_fx)->f3 = 0x41;
                PS1_P(StgFx, g->death_fx)->pos = r->pos;
            }
            Pool_defer_class20_free((u8 *)r);
            Pool_release_small_effect(PS1_P(u8, g->link_b));
            Pool_release_small_effect(PS1_P(u8, g->link_c));
            pos = (StgPos *)r->f180;
            PS1_P(StgRec, g->link_a)->f0F |= 2;
            Stage_pickup_drop_row(r, pos, 1);
            Sound_queue_command_at(0xA1, pos);
        }
    }
}

/* Entry 2 of the mode table of the linked-object actor (init Stg_obj_init_links): frees the record (Pool_defer_class20_free) and its two linked records at +0x36C
 * and +0x370 (Pool_release_small_effect). Also in st1d. */
void Stg_obj_links_release(StgRec *h) {
    u8 *base = (u8 *)h;

    Pool_defer_class20_free(base);
    Pool_release_small_effect(PS1_P(u8, *(u32 *)(base + 0x36C) /* PS1-layout */));
    Pool_release_small_effect(PS1_P(u8, h->f370));
}

/* The group at 0x328 of the record as the actor slots of this file see it (PS1-layout, offsets from 0x328): flags, a countdown at +4, a halfword at +8,
 * the 8 bytes at +0xC and the word at +0x14 (the object Nearobj_append_single is started on). */
typedef struct {
    u16 flags;    /* 0x00 */
    u8 pad02[2];
    u16 timer;    /* 0x04 */
    u8 pad06[2];
    u16 attack;      /* 0x08 */
    u8 pad0A[2];
    SVECTOR near_pos;   /* 0x0C, a copy of f180[0] */
    u32 hit;      /* 0x14 */
    u32 near_slots;      /* 0x18: the near-object flags word that Nearobj_append_single reads and writes at its sixth argument + 4 */
} Stg02Timer;
PS1_LAYOUT(Stg02Timer, 0x1C);

/* Entry 0 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 0 for 0x1E frames, then the done flag (group mask 1).
 * Also in st1d. */
void Stg_obj_links_idle_wait(StgRec *r) {
    Stg02Timer *g = (Stg02Timer *)((u8 *)r + 0x328); /* PS1-layout */

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0;
        r->f32C = 0x1E;
        r->f330 = 0;
        /* fallthrough */
    case 1:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 1;
        }
        return;
    }
}

/* The group at 0x328 of the record as func_80103920 sees it (PS1-layout, offsets from 0x328): the flags at the start, the countdown halfwords at +0x34 and
 * +0x36, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58, and the
 * hit mask word at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x32];
    s16 f34;        /* 0x34 */
    s16 pick_delay;        /* 0x36 */
    u8 pad38[0x4];
    u16 turn;        /* 0x3C */
    u8 pad3E[0x2];
    u32 link_a;        /* 0x40, address of an object (PS1_P) */
    u32 link_b;        /* 0x44, address of an object (PS1_P) */
    u32 link_c;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 shot;        /* 0x54, address of the made record (PS1_P) */
    u32 target;        /* 0x58, address of the player record (PS1_P) */
    s32 move_hits;        /* 0x5C, the hit mask */
} Stg1dGrp328E;
PS1_LAYOUT(Stg1dGrp328E, 0x60);
s32 Stg_branch_pick_weighted(StgRec *r);
/* Walk state: turns toward the target player (group +0x58) and walks 0x100 a frame on the ground (Record_height_probe,
 * footstep sound 0xB6), leaving it for f09 0xA on a height step over 0x20, 0xB on a wall hit, 0xC when close (f80) or
 * on a weighted pick when the player is in view (variant f03 0), 4 at the end of the walk time; variant 1 fires a shot
 * record (Pool_take_class60_actor) when the player is in its aim window. Also in st1d. */
void Stg_walk_chase_player(StgRec *r) {
    Stg1dGrp328E *g = (Stg1dGrp328E *)((u8 *)r + 0x328); /* PS1-layout */

    STG_SET_HALF_PAIR_WORD(r->f380, r->f382, PS1_A(Player_work));
    if (r->f33C & 0x02000000) {
        r->f330 = 0;
    }
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 1;
        r->f330 = 0;
        r->f35E = (r->f32A & 0x1F) + 0x10;
        if (r->f03 == 0) {
            r->f35C = 0x12C;
        }
    case 1:
        if (r->fA6 == 2) {
            Sound_queue_command_at(0xB6, &r->pos);
        }
        r->f64 = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&PS1_P(PL_WORK, g->target)->pos, r->f56, 0x10);
        r->f56 = ((u16)r->f56 + r->f64) & 0xFFF;
        Actor_move_by_heading((u8 *)r, 0x100, 0, 0);
        g->move_hits = Contact_move_actor((u8 *)r);
        r->pos.y = Record_height_probe((u8 *)r);
        /* `arg0->pos.y` is read 4 times: cached in a local it gives 17 differing lines (formlint) */
        ((StgMove *)r)->fix.y = (u32)(s32)r->pos.y << 16;
        if (r->pos.y - ((StgMove *)r)->pos2.y >= 0 ? r->pos.y - ((StgMove *)r)->pos2.y >= 0x21 : ((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
            r->f09 = 0xA;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* matching: the combined halfword clear */
            r->pos.y = ((StgMove *)r)->pos2.y;
            ((StgMove *)r)->fix.y = ((StgMove *)r)->fix2.y;
            return;
        }
        if (g->move_hits & 0xF00) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            r->f09 = 0xB;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* matching: the combined halfword clear */
            return;
        }
        if ((r->f03 == 0) && (g->f34 == 0)) {
            r->f09 = 4;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* matching: the combined halfword clear */
            return;
        }
        if ((u32)r->f80 <= 0x1FFFFU) {
            r->f09 = 0xC;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* matching: the combined halfword clear */
            if (r->fA4 < 0xF) {
                g->flags |= 8;
            } else {
                g->flags &= 0xFFF7;
            }
            return;
        }
        if ((r->f03 == 0) && (g->pick_delay == 0)) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C /* PS1-layout */), r->f56, 0x100, (VECTOR *)&PS1_P(PL_WORK, g->target)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->target)->rot.y, 0x100) != 0) {
                switch (Stg_branch_pick_weighted(r)) {
                case 0:
                    g->flags |= 0x40;
                case 1:
                    r->f09 = 0xC;
                    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* matching: the combined halfword clear */
                    g->flags |= 0x200;
                    if (r->fA4 < 0xF) {
                        g->flags |= 8;
                    } else {
                        g->flags &= 0xFFF7;
                    }
                    break;
                }
            }
        }
        if ((r->f03 == 1) && (g->f34 == 0)) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C /* PS1-layout */), (r->f56 + g->turn) & 0xFFF, 0x18, (VECTOR *)&PS1_P(PL_WORK, g->target)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->target)->rot.y, 0x300) != 0) {
                g->shot = PS1_A(Pool_take_class60_actor());
                if (g->shot != 0) {
                    /* PS1-layout: the made record's bytes 0, 2 and 3 are stored through its address (PS1_P) */
                    *PS1_P(u8, g->shot) = 1;
                    PS1_P(u8, g->shot)[2] = 9;
                    PS1_P(u8, g->shot)[3] = 0;
                    *(StgPos *)(PS1_P(u8, g->shot) + 0x14) = r->pos; /* PS1-layout */
                    ((StgMove *)PS1_P(u8, g->shot))->fix = ((StgMove *)r)->fix;
                    Position_add_rotated_offset((s16 *)(PS1_P(u8, g->shot) + 0x14) /* PS1-layout */, (s32 *)(PS1_P(u8, g->shot) + 0x1C) /* PS1-layout */, (r->f56 + g->turn) & 0xFFF, 0x6E0, -0xD00, 0);
                    PS1_P(StgRec, g->shot)->f64 = r->f56;
                    g->f34 = 0x3C;
                    PS1_P(StgRec, g->link_a)->f0F |= 1;
                    PS1_P(StgRec, g->link_b)->f09 = 0;
                    PS1_P(StgRec, g->link_c)->f09 = 0;
                }
            }
        }
        break;
    }
}

s32 Bearing_in_windows_vec(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);

/* Entry 3 of the f09 table of the linked-object actor (st09 St09_linked_actor_modes): charges forward. Animation 2 with the attack value f330 (byte
 * 0xA of the kind record D_80098844[f02]); while group flag 0x100 holds it moves 0x200 a frame on the ground, a height step of 0x21 or
 * more sends it to f09 0xA, a wall to f09 0xB, and far from its target (f80 above 0x480000) facing it to f09 0xD. Without flag 0x100
 * it is done (flag 1). */
void Stg_obj_links_charge_forward(StgRec *obj) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)obj + 0x328); /* PS1-layout */
    StgRec *target;

    STG_SET_HALF_PAIR_WORD(obj->f380, obj->f382, PS1_A(Player_work));
    if (obj->f33C & 0x02000000) {
        obj->f330 = 0;
    }
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 2;
        obj->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xA]; /* PS1-layout: per-kind descriptor byte +0xA */
    case 1:
        if (obj->fA6 == 2) {
            Sound_queue_command_at(0xB6, &obj->pos);
        }
        if (!(group->f00 & 0x100)) {
            group->f00 |= 1;
            break;
        }
        Actor_move_by_heading((u8 *)obj, 0x200, 0, 0);
        group->f5C = Contact_move_actor((u8 *)obj);
        obj->pos.y = Record_height_probe((u8 *)obj);
        ((StgMove *)obj)->fix.y = (u32)(s32)obj->pos.y << 16;
        /* NEEDED: arg0->pos.y is re-read at each use; cached in a local it is 17 differing lines */
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0 ? obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - obj->pos.y >= 0x21) {
            obj->f09 = 0xA;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0); /* matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            obj->pos.y = ((StgMove *)obj)->pos2.y;
            ((StgMove *)obj)->fix.y = ((StgMove *)obj)->fix2.y;
        } else if ((group->f5C & 0xF00) || (group->f14 & 0x02000000)) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            obj->f09 = 0xB;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0); /* matching: the combined halfword clear (two named byte clears change the code and grow the function) */
        } else if ((u32)obj->f80 > 0x480000U) {
            target = PS1_P(StgRec, group->target);
            if (Bearing_in_windows_vec((VECTOR *)((u8 *)target + 0x1C /* PS1-layout */), target->f56, 0x800, (VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400) != 0) {
                obj->f09 = 0xD;
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0); /* matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                if (obj->fA6 == 1) {
                    group->f00 |= 8;
                } else {
                    group->f00 &= 0xFFF7;
                }
            }
        }
        break;
    }
}

/* Entry 2 of the f09 table of the linked-object actor (init Stg_obj_init_links): sets animation 0 once and holds (no done flag: it waits for
 * another handler to change f09). Also in st1d. */
void Stg_obj_links_idle_hold(StgRec *r) {
    if (r->state == 0) {
        r->state = 1U;
        r->anim_id = 0;
        r->f330 = 0;
    }
}

/* Entry 4 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 5, cues its linked records (+0x368 f0F mask 1, the f09 of
 * +0x36C and +0x370 cleared) and turns toward its target (group +0x58) for 4 frames by a quarter of the first bearing,
 * then the done flag. Also in st1d. */
void Stg_timed_turn_to_target(StgRec *actor) {
    s32 step; /* the turn step f66 (s16, sign-extended), read once for its absolute value */
    StgGrp328 *group = (StgGrp328 *)((u8 *)actor + 0x328); /* PS1-layout */
    St09Links *links = (St09Links *)((u8 *)actor + 0x368); /* PS1-layout */

    STG_SET_HALF_PAIR_WORD(actor->f380, actor->f382, PS1_A(Player_work));
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 5;
        actor->f66 = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)(PS1_P(u8, group->target) + 0x14), actor->f56, 0x800) >> 2; /* PS1-layout */
        actor->f32C = 4;
        actor->f330 = 0;
        PS1_P(u8, links->link_a)[0xF] |= 1;
        PS1_P(u8, links->link_b)[9] = 0;
        PS1_P(u8, actor->f370)[9] = 0;
    case 1:
        group->f04 -= 1;
        if (group->f04 < 0) {
            group->f00 |= 1;
        }
        step = actor->f66;
        actor->f56 = (actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)(PS1_P(u8, group->target) + 0x14), actor->f56, step < 0 ? -step : step)) & 0xFFF; /* PS1-layout: the position at +0x14 of the target */
        break;
    }
}

/* Entry 5 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 5, spins (f56 + 0x80 a frame) for 0x10 frames, then the
 * done flag. Also in st1d. */
void Stg_obj_links_spin_16_frames(StgRec *r) {
    u32 t;
    StgGrp328 *p328 = (StgGrp328 *)((u8 *)r + 0x328); /* PS1-layout: the group at +0x328 */

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 5;
        r->f32C = 0x10;
        r->f330 = 0;
        /* fallthrough */
    case 1:
        r->f56 = ((u16)r->f56 + 0x80) & 0xFFF;
        t = (u16)p328->f04 - 1;
        p328->f04 = t;
        if ((s16)t <= 0) {
            p328->f00 = p328->f00 | 1;
        }
        break;
    }
}

s32 Contact_move_actor(u8 *rec);
s32 Record_height_probe(u8 *rec);

/* The group at 0x328 as the state handler Stg_obj_links_hop_back sees it (PS1-layout, offsets from 0x328): the flags, the timer at +0x4, a halfword at +0x8 and the
 * collision result word at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    u16 timer;      /* 0x04 */
    u8 pad06[0x2];
    u16 attack;        /* 0x08 */
    u8 pad0A[0x52];
    s32 move_hits;        /* 0x5C */
} Stg09Grp5C;
PS1_LAYOUT(Stg09Grp5C, 0x60);

/* Entry 6 of the linked-object actor's f09 table St09_linked_actor_modes (hops back), a handler whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase; phase 2 falls into 3). Phase 0 sets the animation 0x20, clears
 * group flag 0x20 and, with +0x6E not above 0, flag 4, keeps the low 12 bits of +0x56 and moves (Actor_move_by_heading with -0x460) and probes (Contact_move_actor). Phase 1 sets the
 * speeds +0x44 = -0x190, +0x46 = 0, timer 3 and moves with +0x44 and -0x960. Phase 2 counts the timer down to phase 3 and +0x46 = 0x158. Phases 2 and 3 move by +0x44 and +0x46 and
 * keep the probe result in the group (+0x5C): bits 0xF00 stop +0x44, bit 0x1000 starts phase 4 (animation 0x21, +0x44 = -0xA0, timer 6). Phase 4 counts the timer down
 * while +0x46 = 16 * (3 - timer), moves and on bit 0x1000 goes to phase 5 (timer 0xA); phase 5 sets group flag 1 when the timer underflows. */
void Stg_obj_links_hop_back(StgRec *r) {
    Stg09Grp5C *g = (Stg09Grp5C *)((u8 *)r + 0x328); /* PS1-layout */
    s16 t; /* s16, not s32: the timer reads are sign-extended halfword loads (sll/sra 16) in the asm */
    s32 v;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0x20;
        g->attack = 0;
        g->flags &= 0xFFDF;
        r->f56 &= 0xFFF;
        if (r->f6E <= 0) {
            g->flags &= 0xFFFB;
        }
        Actor_move_by_heading((u8 *)r, -0x460, 0, 0);
        Contact_move_actor((u8 *)r);
        return;
    case 1:
        r->state = 2;
        r->vel_x = -0x190;
        r->vel_y = 0;
        g->timer = 3;
        Actor_move_by_heading((u8 *)r, r->vel_x, -0x960, 0);
        Contact_move_actor((u8 *)r);
        return;
    case 2:
        g->timer--;
        if ((s16)g->timer < 0) {
            r->state = 3;
            r->vel_y = 0x158;
        }
        /* fallthrough */
    case 3:
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
        g->move_hits = Contact_move_actor((u8 *)r);
        if (g->move_hits != 0) {
            if (g->move_hits & 0xF00) {
                r->vel_x = 0;
            }
            if (g->move_hits & 0x1000) {
                r->anim_id = 0x21;
                r->state = 4;
                r->vel_x = -0xA0;
                r->vel_y = 0;
                g->timer = 6;
            }
        }
        break;
    case 4:
        t = g->timer;
        if (t != 0) {
            g->timer = t - 1;
        }
        v = 3 - g->timer;
        r->vel_y = v * 0x10;
        Actor_move_by_heading((u8 *)r, r->vel_x, (s32)((u32)v << 0x14) >> 0xC, 0);
        g->move_hits = Contact_move_actor((u8 *)r);
        if (g->move_hits != 0) {
            if (g->move_hits & 0xF00) {
                r->vel_x = 0;
            }
            if (g->move_hits & 0x1000) {
                r->state = 5;
                g->timer = 0xA;
            }
        }
        break;
    case 5:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 1;
        }
        break;
    default:
        break;
    }
}

/* Entry 7 of St09_linked_actor_modes (hops forward): the twin of Stg_obj_links_hop_back with the signs of the speeds turned (PS1-layout; group at +0x328, the byte +0xA is the phase, phase 2 falls into 3): phase 0 sets the
 * animation 0x1E, moves by +0x460 and probes; phase 1 sets +0x44 = 0x190, +0x46 = 0, timer 3 and moves with +0x44 and -0x960; phases 2 and 3 move by +0x44 and +0x46
 * and keep the probe result in the group (+0x5C): bits 0xF00 stop +0x44, bit 0x1000 starts phase 4 (animation 0x1F, +0x44 = 0xA0, timer 6); phase 4 steps +0x46 up with the
 * timer and on bit 0x1000 goes to phase 5 (timer 0xA); phase 5 sets group flag 1 when the timer underflows. */
void Stg_obj_links_hop_forward(StgRec *r) {
    Stg09Grp5C *g = (Stg09Grp5C *)((u8 *)r + 0x328); /* PS1-layout */
    s16 t; /* s16, not s32: the timer reads are sign-extended halfword loads (sll/sra 16) in the asm */
    s32 v;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0x1E;
        g->attack = 0;
        g->flags &= 0xFFDF;
        r->f56 &= 0xFFF;
        if (r->f6E <= 0) {
            g->flags &= 0xFFFB;
        }
        Actor_move_by_heading((u8 *)r, 0x460, 0, 0);
        Contact_move_actor((u8 *)r);
        return;
    case 1:
        r->state = 2;
        r->vel_x = 0x190;
        r->vel_y = 0;
        g->timer = 3;
        Actor_move_by_heading((u8 *)r, r->vel_x, -0x960, 0);
        Contact_move_actor((u8 *)r);
        return;
    case 2:
        g->timer--;
        if ((s16)g->timer < 0) {
            r->state = 3;
            r->vel_y = 0x158;
        }
        /* fallthrough */
    case 3:
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
        g->move_hits = Contact_move_actor((u8 *)r);
        if (g->move_hits != 0) {
            if (g->move_hits & 0xF00) {
                r->vel_x = 0;
            }
            if (g->move_hits & 0x1000) {
                r->anim_id = 0x1F;
                r->state = 4;
                r->vel_x = 0xA0;
                r->vel_y = 0;
                g->timer = 6;
            }
        }
        break;
    case 4:
        t = g->timer;
        if (t != 0) {
            g->timer = t - 1;
        }
        v = 3 - g->timer;
        r->vel_y = v * 0x10;
        Actor_move_by_heading((u8 *)r, r->vel_x, (s32)((u32)v << 0x14) >> 0xC, 0);
        g->move_hits = Contact_move_actor((u8 *)r);
        if (g->move_hits != 0) {
            if (g->move_hits & 0xF00) {
                r->vel_x = 0;
            }
            if (g->move_hits & 0x1000) {
                r->state = 5;
                g->timer = 0xA;
            }
        }
        break;
    case 5:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 1;
        }
        break;
    default:
        break;
    }
}

/* State machine on state with a countdown at +0x32C (group at +0x328). 0: fAC = 0x1C, timer = 7, f08 of the group = 0. States 1, 2 and 3 each count the timer down and advance when it is below 0 (timers 7, 6, 0xA then 7). While counting in state 3 it follows the ground (Actor_move_by_heading(0xF0), Contact_move_actor, Record_height_probe into pos.y and f20) and, if pos.y differs from pos2.y by more than 0x20, sets f09 = 0xA, clears the halfword at +0xA and restores pos.y and f20 from pos2 and fix2. State 4 (also reached by falling through from 3 in the same call): counts the timer down and, when it is below 0, ORs 0x21 into the group flags. */
void Stg_obj_links_timed_step_forward(StgRec *r) {
    Stg02Timer *g = (Stg02Timer *)((u8 *)r + 0x328); /* PS1-layout */
    s32 y;
    s32 y2;
    s32 d;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0x1C;
        g->timer = 7;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        r->state = 2;
        g->timer = 6;
        /* fallthrough */
    case 2:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        r->state = 3;
        g->timer = 0xA;
        /* fallthrough */
    case 3:
        g->timer--;
        if ((s16)g->timer < 0) {
            r->state = 4;
            g->timer = 7;
        } else {
            Actor_move_by_heading((u8 *)r, 0xF0, 0, 0);
            Contact_move_actor((u8 *)r);
            r->pos.y = Record_height_probe((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16; /* matching form: pos.y read again here and below (one cached local changes 15 lines, tools/formlint.py) */
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                r->f09 = 0xA;
                STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                r->pos.y = ((StgMove *)r)->pos2.y;
                r->f20 = ((StgMove *)r)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 0x21;
        }
        break;
    default:
        break;
    }
}

/* Entry 9 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 0x1D and a phased countdown that moves it back (-0x50, then
 * -0x80 a frame) on the ground (a height step over 0x20 restores it and gives f09 0xA); sets group flags 0x21 at the end.
 * Also in st1d. */
void Stg_timed_step_back(StgRec *r) {
    Stg02Timer *g = (Stg02Timer *)((u8 *)r + 0x328); /* PS1-layout */
    s16 y; /* kept s16: s32 changes 8 lines */
    s16 y2; /* kept s16: s32 changes 5 lines */
    s32 d;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0x1D;
        g->timer = 0xD;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer--;
        if ((s16)g->timer < 0) {
            r->state = 2;
            g->timer = 3;
        } else {
            Actor_move_by_heading((u8 *)r, -0x50, 0, 0);
            Contact_move_actor((u8 *)r);
            r->pos.y = Record_height_probe((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                r->f09 = 0xA;
                STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                r->pos.y = ((StgMove *)r)->pos2.y;
                r->f20 = ((StgMove *)r)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        r->state = 3;
        g->timer = 8;
        /* fallthrough */
    case 3:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        r->state = 4;
        g->timer = 4;
        return;
    case 4:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 0x21;
        }
        Actor_move_by_heading((u8 *)r, -0x80, 0, 0);
        Contact_move_actor((u8 *)r);
        r->pos.y = Record_height_probe((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        y = r->pos.y;
        y2 = ((StgMove *)r)->pos2.y;
        d = y - y2;
        if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
            r->f09 = 0xA;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
            r->pos.y = ((StgMove *)r)->pos2.y;
            r->f20 = ((StgMove *)r)->fix2.y;
        }
        break;
    default:
        break;
    }
}

/* The group at 0x328 as Stg_approach_player uses it: a flag halfword (bit 0 = turn finished), a countdown timer, a counter cleared on entry and the address of the player record (PS1_P). */
typedef struct {
    u16 flags;
    u8 pad02[0x2];
    s16 timer;
    u8 pad06[0x2];
    s16 attack;
    u8 pad0A[0x4E];
    u32 player;
} Stg09Approach;
PS1_LAYOUT(Stg09Approach, 0x5C);
/* Five-state approach of a st09 record towards the player: state 0 starts a 10 frame ramp that grows the field f46 (fed to Actor_move_by_heading),
 * state 2 waits for Contact_move_actor to report bit 0x1000, state 3 waits 3 frames, then picks a turn step towards the player (a third of the
 * angle Bearing_step_yaw finds) and state 4 turns the heading f56 by that step each frame, setting flag bit 0 once its 3 frames have run out. */
void Stg_approach_player(StgRec *rec) {
    Stg09Approach *grp = (Stg09Approach *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 turn_step;

    STG_SET_HALF_PAIR_WORD(rec->f380, rec->f382, PS1_A(Player_work));
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x11;
        grp->timer = 0xA;
        grp->attack = 0;
    case 1:
        grp->timer = grp->timer - 1;
        if (grp->timer < 0) {
            rec->state = 2;
        } else {
            rec->vel_y = 0xA - grp->timer;
        }
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, (u32)(s32)rec->vel_y << 7, 0);
        if (!(Contact_move_actor((u8 *)rec) & 0x1000)) {
            break;
        }
        rec->state = 3;
        rec->anim_id = 0x12;
        grp->timer = 3;
    case 3:
        grp->timer = grp->timer - 1;
        if (grp->timer >= 0) {
            break;
        }
        rec->state = 4;
        rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)PS1_P(PL_WORK, grp->player) + 0x14), rec->f56, 0x800) / 3; /* PS1-layout */
        grp->timer = 3;
    case 4:
        grp->timer = grp->timer - 1;
        if (grp->timer < 0) {
            grp->flags |= 1;
        }
        turn_step = rec->f66;
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)PS1_P(PL_WORK, grp->player) + 0x14), rec->f56, turn_step < 0 ? -turn_step : turn_step)) & 0xFFF; /* PS1-layout */
        break;
    }
}

/* Entry 11 of the f09 table of the linked-object actor (init Stg_obj_init_links) (after a wall hit in Stg_walk_chase_player): animation 0x13, steps
 * back (-0xF0 a frame) on the ground for 0xD frames (a height step over 0x20 sends it to f09 0xA), waits 6 more, then
 * the done flag. Also in st1d. */
void Stg_step_back_on_ground(StgRec *r) {
    Stg02Timer *g = (Stg02Timer *)((u8 *)r + 0x328); /* PS1-layout */
    s32 dy;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0x13;
        r->f32C = 0xD;
        r->f330 = 0;
        /* fallthrough */
    case 1:
        g->timer--;
        if ((s16)g->timer < 0) {
            r->state = 2;
            r->anim_id = 0;
            g->timer = 6;
        } else {
            Actor_move_by_heading((u8 *)r, -0xF0, 0, 0);
            Contact_move_actor((u8 *)r);
            ((StgMove *)r)->pos.y = Record_height_probe((u8 *)r);
            ((StgMove *)r)->fix.y = (u32)(s32)(((StgMove *)r)->pos.y) << 16;
            dy = ((StgMove *)r)->pos.y - ((StgMove *)r)->pos2.y;
            if (dy >= 0 ? dy >= 0x21 : ((StgMove *)r)->pos2.y - ((StgMove *)r)->pos.y >= 0x21) {
                r->f09 = 0xA;
                ((StgStateHw *)r)->state_f0B = 0;
                ((StgMove *)r)->pos.y = ((StgMove *)r)->pos2.y;
                ((StgMove *)r)->fix.y = ((StgMove *)r)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 1;
        }
        break;
    }
}

#include "stgmove.h"
#include "bearing.h"

/* The group at 0x328 of the record as Stg_dash_and_slide_attack sees it (PS1-layout, offsets from 0x328): the flags at the start, a countdown halfword at +4 and a
 * second halfword at +8, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 timer;        /* 0x04 */
    u8 pad06[0x2];
    s16 attack;        /* 0x08 */
    u8 pad0A[0x32];
    u16 turn;        /* 0x3C */
    u8 pad3E[0x2];
    u32 link_a;        /* 0x40, address of an object (PS1_P) */
    u32 link_b;        /* 0x44, address of an object (PS1_P) */
    u32 link_c;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 shot;        /* 0x54, address of the made record (PS1_P) */
    u32 target;        /* 0x58, address of the player record (PS1_P) */
} Stg09Grp328BC;
PS1_LAYOUT(Stg09Grp328BC, 0x5C);

/* Entry 12 of the f09 table of the linked-object actor (init Stg_obj_init_links) (Stg_walk_chase_player sends a close player here): dashes forward (0x200
 * a frame) on the ground, then slides; a bounce plays 0xB8 and, with group flag 0x200 and the player in range, makes a
 * record at +0x354; waits for flag 0x40, then turns 0x400 away (flag 8 picks the side) and sets the done flag. Also in st1d. */
void Stg_dash_and_slide_attack(StgRec *r) {
    Stg09Grp328BC *g = (Stg09Grp328BC *)((u8 *)r + 0x328); /* PS1-layout */
    s32 d;
    s32 n;
    s32 v;

    STG_SET_HALF_PAIR_WORD(r->f380, r->f382, PS1_A(Player_work));
    switch (r->state) {
    case 0:
        r->state = 1;
        if (g->flags & 8) {
            r->anim_id = 0x18;
            r->vel_z = -0x1C;
        } else {
            r->anim_id = 0x14;
            r->vel_z = 0x1C;
        }
        g->timer = 5;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            r->state = 2;
            r->anim_id = r->anim_id + 1;
            g->timer = 0xA;
            Sound_queue_command_at(0xB7, &r->pos);
            return;
        }
        Actor_move_by_heading((u8 *)r, 0x200, 0, 0);
        Contact_move_actor((u8 *)r);
        r->pos.y = Record_height_probe((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        d = r->pos.y - ((StgMove *)r)->pos2.y;
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            goto snap_back; /* both distance tests reach the same snap-back code */
        }
        if (((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
snap_back:
            r->f09 = 0xA;
            ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            r->pos.y = *(u16 *)((u8 *)r + 0x2E); /* PS1-layout */
            r->f20 = *(u32 *)&r->f38;
            return;
        }
    default:
        return;
    case 2:
        v = (u16)g->timer - 1;
        n = 5 - v;
        g->timer = v;
        r->vel_y = n * 4;
        Actor_move_by_heading((u8 *)r, 0, (s32)((u32)n << 18) >> 12, r->vel_z * 0x10);
        if (Contact_move_actor((u8 *)r) & 0x1000) {
            Sound_queue_command_at(0xB8, &r->pos);
            if (g->flags & 0x200) {
                StgRec *target = PS1_P(StgRec, g->target);

                if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C /* PS1-layout */), (r->f56 + g->turn) & 0xFFF, 0x18, (VECTOR *)((u8 *)target + 0x1C /* PS1-layout */), target->f56, 0x300) != 0) {
                    g->flags &= 0xFDFF;
                    g->shot = PS1_A(Pool_take_class60_actor());
                    if (g->shot != 0) {
                        /* PS1-layout: the made record's bytes 0, 2 and 3 are stored through its address (PS1_P) */
                        *PS1_P(u8, g->shot) = 1;
                        PS1_P(u8, g->shot)[2] = 9;
                        PS1_P(u8, g->shot)[3] = 0;
                        *(StgPos *)(PS1_P(u8, g->shot) + 0x14) = r->pos; /* PS1-layout */
                        ((StgMove *)PS1_P(u8, g->shot))->fix = ((StgMove *)r)->fix;
                        Position_add_rotated_offset((s16 *)(PS1_P(u8, g->shot) + 0x14) /* PS1-layout */, (s32 *)(PS1_P(u8, g->shot) + 0x1C) /* PS1-layout */, (r->f56 + g->turn) & 0xFFF, 0x6E0, -0xD00, 0);
                        PS1_P(StgRec, g->shot)->f64 = r->f56;
                        PS1_P(StgRec, g->link_a)->f0F |= 1;
                        PS1_P(StgRec, g->link_b)->f09 = 0;
                        PS1_P(StgRec, g->link_c)->f09 = 0;
                    }
                }
            }
            r->state = 3;
            r->anim_id = r->anim_id + 1;
            g->timer = 4;
            return;
        }
        break;
    case 3:
        g->timer = g->timer - 1;
        if ((g->timer < 0) && (g->flags & 0x40)) {
            r->state = 4;
            g->timer = 0xF;
        }
        /* fallthrough */
    case 4:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            g->flags |= 1;
            if (g->flags & 0x40) {
                if (g->flags & 8) {
                    r->f56 = r->f56 + 0x400;
                } else {
                    r->f56 = r->f56 - 0x400;
                }
                r->f56 = r->f56 & 0xFFF;
            }
            g->flags &= 0xFFBF;
        }
        break;
    }
}

/* The group at 0x328 as Stg_lunge_then_turn_to_player sees it (PS1-layout, offsets from 0x328): flags at the start, the countdown at +4, a halfword at +8, the player record's address at +0x58 and
 * the bounce mask returned by Contact_move_actor at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 timer;        /* 0x04 */
    u8 pad06[0x2];
    s16 attack;        /* 0x08 */
    u8 pad0A[0x4E];
    u32 target;        /* 0x58, address of the player record (PS1_P) */
    u32 move_hits;        /* 0x5C, Contact_move_actor's result */
} Stg09Grp328D;
PS1_LAYOUT(Stg09Grp328D, 0x60);

/* Entry 13 of the f09 table of the linked-object actor (init Stg_obj_init_links): a short forward move (0x180 a frame for 6 frames; a height step gives
 * f09 0xA, a wall 0xB), a 4-frame pause, then a 3-step turn toward the player (a third of the bearing each), then the done
 * flag. Also in st1d. */
void Stg_lunge_then_turn_to_player(StgRec *r) {
    Stg09Grp328D *g = (Stg09Grp328D *)((u8 *)r + 0x328); /* PS1-layout */
    s32 d;
    s32 lim;

    STG_SET_HALF_PAIR_WORD(r->f380, r->f382, PS1_A(Player_work));
    switch (r->state) {
    case 0:
        r->state = 1;
        if (g->flags & 8) {
            r->anim_id = 0x1B;
        } else {
            r->anim_id = 0x17;
        }
        g->timer = 6;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            r->state = 2;
            g->timer = 4;
            goto slide;
        }
        Actor_move_by_heading((u8 *)r, 0x180, 0, 0);
        g->move_hits = Contact_move_actor((u8 *)r);
        r->pos.y = Record_height_probe((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        d = r->pos.y - ((StgMove *)r)->pos2.y;
        if (d >= 0) {
            if (d < 0x21) {
                goto bounce;
            }
            goto snap_back; /* both distance tests reach the same snap-back code */
        }
        if (((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
snap_back:
            r->f09 = 0xA;
            ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            r->pos.y = *(u16 *)((u8 *)r + 0x2E); /* PS1-layout */
            r->f20 = *(u32 *)&r->f38;
            return;
        }
bounce:
        if (g->move_hits & 0xF00) {
            r->f09 = 0xB;
            ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout */
        }
        return;
    case 2:
slide:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            r->state = 3;
            r->f66 = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)(PS1_P(u8, g->target) + 0x14) /* PS1-layout */, r->f56, 0x800) / 3;
            g->timer = 3;
            /* fallthrough */
    case 3:
            g->timer = g->timer - 1;
            if (g->timer < 0) {
                g->flags |= 1;
            }
            lim = r->f66;
            r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)(PS1_P(u8, g->target) + 0x14) /* PS1-layout */, r->f56, lim < 0 ? -lim : lim)) & 0xFFF;
        }
        break;
    }
}

extern u8 St09_branch_heading_offsets[];

/* Sets f64 = 0 and f4C of the group at +0x328 to 0, then loops while f4C < 2: adds St09_branch_heading_offsets[f4C] to f64 and stops when f64 > (f02 of the group & 0xF). Returns f4C. */
s32 Stg_branch_pick_weighted(StgRec *r) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)r + 0x328); /* PS1-layout */

    r->f64 = 0;
    for (s->f4C = 0; s->f4C < 2; s->f4C++) {
        r->f64 += St09_branch_heading_offsets[s->f4C];
        if ((s16) r->f64 > (s->f02 & 0xF)) {
            break;
        }
    }
    return s->f4C;
}

extern u8 St09_linked_actor_hit_origin[];

/* The hit check of the linked-object actor, run by Stg_obj_links_step_head_track and Stg_obj_links_step_spin on group flag 2
 * (same asm as the st1d copy). Takes the count in f33C & PSX_TAG_ADDR_MASK (stored at +0x374); if nonzero and mask 0x38000000 of f33C is set: saves f6E in fB2, subtracts the count from f6E (when f6E <= 0 sets mask 0x820 and clears mask 2 of the group flags, count = byte +9 of the descriptor D_80098844[f02]), and if mask 0x20 is set adds the count to f332 and, when mask 0x20000000 is set or f332 has reached byte +9 of the descriptor, plays Sound_queue_command_at(0xA2), turns the record toward the source (Bearing_between_svec, f09 = 6 or 7, f56 set from the bearing) and clears the halfwords at +0xA and +0x332; otherwise plays 0xA0. Without mask 0x20 it plays 0xA2 or 0xA0 by the same test. Sets f15E = 0x7FFF whether or not mask 0x20 was set. If the count is nonzero but mask 0x38000000 is clear it plays 0xA3; with a zero count nothing happens. Returns 1. */
s32 Stg_obj_links_check_hit(StgRec *r) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)r + 0x328); /* PS1-layout: the group at +0x328 */
    s32 id;
    s32 tick;

    tick = r->f33C & PSX_TAG_ADDR_MASK;
    STG_SET_HALF_PAIR_WORD(r->f374, r->f376, tick);
    if (tick != 0) {
        if (r->f33C & 0x38000000) {
            r->fB2 = r->f6E;
            r->f6E -= *(u32 *)((u8 *)r + 0x374); /* PS1-layout */
            if (r->f6E <= 0) {
                /* NEEDED (formlint): reread group->f00 x2 cached in a new local of the field's own type: 20 differing lines, size 616 -> 604 B. */
                group->f00 = (group->f00 & 0xFFFD) | 0x820;
                STG_SET_HALF_PAIR_WORD(r->f374, r->f376, PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9]);
            }
            if (group->f00 & 0x20) {
                r->f332 += *(u32 *)((u8 *)r + 0x374); /* PS1-layout */
                if ((r->f33C & 0x20000000) || !(r->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9])) { /* PS1-layout: per-kind descriptor byte +9 */
                    Sound_queue_command_at(0xA2, &r->pos);
                    if (group->f22 & 1) {
                        r->f64 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)((u8 *)r + 0x344)); /* PS1-layout */
                        if ((((r->f56 - r->f64) + 0x400) & 0xFFF) < 0x800) {
                            r->f09 = 6;
                            r->f56 = r->f64;
                        } else {
                            r->f09 = 7;
                            r->f56 = ((u16)r->f64 + 0x800) & 0xFFF;
                        }
                    } else {
                        r->f64 = Bearing_between_svec((SVECTOR *)St09_linked_actor_hit_origin, (SVECTOR *)((u8 *)r + 0x344)); /* PS1-layout */
                        if ((((r->f64 - r->f56) + 0x400) & 0xFFF) < 0x800) {
                            r->f09 = 7;
                            r->f56 = r->f64;
                        } else {
                            r->f09 = 6;
                            r->f56 = ((u16)r->f64 + 0x800) & 0xFFF;
                        }
                    }
                    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                    group->f0A = 0;
                } else {
                    Sound_queue_command_at(0xA0, &r->pos);
                }
            } else {
                if ((r->f33C & 0x20000000) || !(r->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9])) { /* PS1-layout: per-kind descriptor byte +9 */
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
                Sound_queue_command_at(id, &r->pos);
            }
            r->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &r->pos);
        }
    }
    return 1;
}

extern u32 St09_actor_frame_handlers[];
typedef void StgU8Fn(u8 *);

/* The per-frame step (ObjCall) of the hopping +0x328 actor: copies fAC to fAD and pos, fix and rot to their previous copies,
 * sets the colour f15E = 0x4210 and a random f32A (rand()), runs the outer handler st09 St09_actor_frame_handlers[f08] (init, modes, ...), then restarts
 * the animation (Actor_anim_select_yaw_pose) when fAC changed, else steps it (Actor_anim_tick_b). With f00 mask 2 it draws (Shadow_queue_actor, 0x30,
 * 0x200); with f00 mask 1 and group flag 4 it copies the 8 bytes at +0x180 to +0x334 and calls Nearobj_append_single (0x50) from there.
 * The hit word +0x33C is cleared every frame. */
void Stg_actor_frame_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    Stg02Timer *grp;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f32A = rand();
    PS1_FN(StgU8Fn, St09_actor_frame_handlers[rec->f08])((u8 *)rec);
    grp = (Stg02Timer *)((u8 *)rec + 0x328); /* PS1-layout */
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (grp->flags & 4)) {
        grp->near_pos = rec->f180[0];
        Nearobj_append_single((u8 *)grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, rec->f01, (u8 *)grp + 0x14 /* PS1-layout */, grp->attack | 0x4880000, 0x800000, 0);
    }
    grp->hit = 0;
}

extern u8 St09_hopping_actor_collision_bounds[];
/* Outer handler 0 (init) of the hopping +0x328 actor: clears the motion words and the group, sets the size words 0x200, group
 * flags 0 (f03 mask 0x20) or 0xE, the kind index +0x32E = 1 when f0C has mask 0x10, the contact record +0x34C (Chase_init,
 * byte 0xF of the kind row), the HP f6E = fB0 = fB2 = (byte 8 of the kind row << 4) * ((f0F & 0x7F) + 1) and f78 = st09 St09_hopping_actor_collision_bounds (a data row; its use is not read here).
 * Then f08 = 1 (Stg_actor_mode_update) with, for f03 mask 0x40, mode 8 (Stg_actor_hops_forward), pos.y += 0x20 (0x20 lower,
 * negative Y is up) and animation 0xC; else mode 0 (Stg_actor_wait_or_wake) on the ground (Record_height_probe) with animation 0. */
void Stg_actor_setup(u8 *h) {
    StgRec *rec = (StgRec *)h;
    StgGrp328 *group;
    s32 hit_points;
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    if (rec->f03 & 0x20) {
        group->f00 = 0;
    } else {
        group->f00 = 0xE;
    }
    STG_SET_HALF_PAIR(group->f04, group->f06, 0, 0);
    if (rec->f0C & 0x10) {
        group->f06 = 1;
    }
    STG_SET_HALF_PAIR(group->f08, group->f0A, 0, 0);
    group->f14 = 0;
    group->f18 = 0;
    /* NEEDED (formlint): rec->f02 is read again at each use; caching it gives 74 differing lines. */
    Chase_init((u8 *)group + 0x24 /* PS1-layout */, PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 0xF], -0x60);
    group->f34 = 0;
    group->f36 = 0;
    group->f38 = 4;
    group->f3A = rec->pos.w;
    group->f40 = 0;
    group->f44 = 0;
    group->f48 = 0;
    hit_points = (PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 8] << 4) * ((rec->f0F & 0x7F) + 1);
    rec->f10 = 0;
    rec->f78 = PS1_A(St09_hopping_actor_collision_bounds);
    rec->f6E = hit_points;
    rec->fB0 = hit_points;
    rec->fB2 = hit_points;
    if (rec->f03 & 0x40) {
        rec->f08 = 1;
        rec->f09 = 8;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        ((StgMove *)rec)->pos.y += 0x20;
        ((StgMove *)rec)->fix.y = ((u32)((StgMove *)rec)->pos.y) << 16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
    } else {
        height = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        rec->f08 = 1;
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    }
    rec->f15E = 0x4210;
}

s32 Chase_step_toward_player(void *, u8 *);
s32 Stg_turn_pick_weighted(StgRec *obj);
s32 Stg_actor_take_hit(StgRec *rec);
extern u32 St09_actor_mode_handlers[];

/* The group at 0x328 as the wrapper Stg_actor_mode_update sees it (PS1-layout, offsets from 0x328): the flags at the start, a halfword at +0x6, three countdown halfwords
 * at +0xA, +0x34 and +0x36, a fourth at +0x38 and the address of the effect record at +0x40. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x4];
    s16 desc_row;        /* 0x06 */
    u8 pad08[0x2];
    s16 fA;         /* 0x0A */
    u8 pad0C[0x28];
    s16 fire_cooldown;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u16 death_timer;        /* 0x38 */
    u8 pad3A[0x6];
    u32 death_fx;        /* 0x40, address of the effect record (PS1_P) */
} Stg09Grp328BB;
PS1_LAYOUT(Stg09Grp328BB, 0x44);

/* The mode wrapper of the hopping +0x328 actor (outer handler f08 = 1): group flag 0x10 = Chase_step_toward_player finds the +0x34C record in
 * contact (never with f03 mask 0x20); group flag 2 runs Stg_actor_take_hit; then the mode st09 St09_actor_mode_handlers[f09]. When the mode sets group
 * flag 1 ("done"): mode 1 returns to f0E; mode 6 goes to 5 (Stg_bounce_update) when f6E < 0x33; else mode 9 with flag 0x10, or
 * Stg_turn_pick_weighted. Counts +0x35C, +0x35E and +0x332 down to 0; with group flag 0x40 counts +0x360 and, below 0, starts an
 * effect (Pool_take_small_effect, kind 5, at pos), calls Pool_defer_class20_free and Stage_pickup_drop_row (with +0x32E) and plays sound 0xA1 (the death
 * path: Stg_actor_take_hit sets flag 0x40 when f6E <= 0). */
void Stg_actor_mode_update(u8 *h) {
    StgRec *rec = (StgRec *)h;
    Stg09Grp328BB *grp = (Stg09Grp328BB *)((u8 *)rec + 0x328); /* PS1-layout */
    StgFx *fx;
    StgPos *pos;

    if (!(rec->f03 & 0x20) && Chase_step_toward_player((u8 *)rec + 0x34C, (u8 *)rec) != 0) { /* PS1-layout */
        grp->flags |= 0x10;
    } else {
        grp->flags &= 0xFFEF;
    }
    if (grp->flags & 2) {
        Stg_actor_take_hit(rec);
    }
    /* NEEDED: rec->f09 is re-read for the switch; cached in a local it is 22 differing lines (formlint) */
    PS1_FN(StgFn, St09_actor_mode_handlers[rec->f09])(rec);
    if (grp->flags & 1) {
        switch (rec->f09) {
        case 1:
            rec->f09 = rec->f0E;
            break;
        case 6:
            if (rec->f6E < 0x33) {
                rec->f09 = 5;
            } else if (grp->flags & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        default:
            if (grp->flags & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->f03 &= 0xBF;
        grp->flags &= 0xFFFE;
    }
    if (grp->fire_cooldown != 0) {
        grp->fire_cooldown -= 1;
    }
    if (grp->f36 != 0) {
        grp->f36 -= 1;
    }
    if (grp->fA != 0) {
        grp->fA -= 1;
    }
    if (grp->flags & 0x40) {
        grp->death_timer -= 1;
        if ((s16)grp->death_timer < 0) {
            fx = (StgFx *)Pool_take_small_effect();
            grp->death_fx = PS1_A(fx);
            if (fx != 0) {
                fx->flag = 5;
                /* NEEDED: grp->f40 is re-read at each store; cached in a local it is 8 differing lines, size 612 -> 604 B (formlint) */
                PS1_P(StgFx, grp->death_fx)->kind = 0x80;
                PS1_P(StgFx, grp->death_fx)->f3 = 0x41;
                PS1_P(StgFx, grp->death_fx)->pos = rec->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            pos = (StgPos *)rec->f180;
            Stage_pickup_drop_row(rec, pos, grp->desc_row);
            Sound_queue_command_at(0xA1, pos);
        }
    }
}

/* Calls Pool_defer_class20_free on the record. */
void St09_defer_record_3C0_free_3A48(u8 *rec) {
    Pool_defer_class20_free(rec);
}

s32 Sce_flag_test(u32 n);
/* State machine on state. 0: state = 1 (2 if mask 0x80 of f03 is set), fAC = 0, f32C = 0x1E, f330 = 0, clears mask 0x80 of f03, and falls into 1 in the same call (also when state was set to 2). 1: counts the halfword at +0x32C down and sets mask 1 of the halfword at +0x328 once below 0. 2: sets mask 0x20 in f328; then sets f09 = 3 and clears the halfword at +0xA, except that with mask 0x20 of f03 set it needs Sce_flag_test(f362) != 0, and otherwise with f80 (as unsigned) > 0x31FFFF it needs the +0x33C count (f33C & PSX_TAG_ADDR_MASK) != 0 (with f80 not above that it sets them without a test). */
void Stg_actor_wait_or_wake(StgRec *r) {
    s32 ok;
    u32 left;
    Stg02Timer *grp;

    grp = (Stg02Timer *)((u8 *)r + 0x328); /* PS1-layout */
    switch (r->state) {
    case 0:
        r->state = 1;
        if (r->f03 & 0x80) {
            r->state = 2;
        }
        r->anim_id = 0;
        r->f32C = 0x1E;
        r->f330 = 0;
        r->f03 = (r->f03 & 0x7F);
        /* fallthrough */
    case 1:
        left = grp->timer - 1;
        grp->timer = left;
        if ((s16)left < 0) {
            grp->flags |= 1;
            return;
        }
        return;
    case 2:
        r->f328 |= 0x20;
        if (r->f03 & 0x20) {
            ok = Sce_flag_test((u32)(u16)r->f362);
            goto block_15;
        }
        if ((u32)r->f80 > 0x31FFFFU) {
            ok = r->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (ok != 0) {
                goto block_16;
            }
        } else {
block_16:
            r->f09 = 3;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        }
        break;
    }
}

/* Mode 1 of the hopping +0x328 actor (entry 1 of its f09 table st09 St09_actor_mode_handlers): turns to face the player. State 0 sets the turn limit
 * f66 = |Bearing_step_yaw(pos, player, f56, 0x800)| >> 3 (an eighth of the angle to the player) and the counter +0x32C = 8; each
 * frame then turns f56 toward the player by at most f66 (the step kept at +0x36C) and counts down, setting group flag 1
 * ("mode done") once the counter is below 0. Wander walk and the approach send here after a wall or a height step. */
void Stg_actor_turn_to_player(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
    s16 step;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f66 = (u32)(Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0 ? -Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)
                                                                                      : Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)) >> 3;
        grp->f04 = 8;
        grp->f08 = 0;
    case 1:
        grp->f04 -= 1;
        if ((s16)(u16)grp->f04 < 0) {
            grp->f00 |= 1;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f66);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        break;
    }
}

/* State machine on state. 0: state = 1, fAC = 1, halfword +0x330 = 0, falls into 1: plays Sound_queue_command_at(0xB0) when fA6 == 1; f56 += f66 (mod 0x1000); follows the ground (Actor_move_by_heading(0x34), Contact_move_actor into +0x370, Record_height_probe into pos.y and fix.y). If pos.y differs from pos2.y by more than 0x20 it restores pos and fix from pos2 and fix2, else if the +0x370 value has mask 0xF00 it leaves them; both set f09 = 1, clear the halfword at +0xA and set f0E = 4 if mask 0x10 of the group flags is set, else 2. Otherwise, if mask 0x10 is set it sets mask 1. */
void Stg_actor_wander_walk(StgRec *rec) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
    s32 height;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f330 = 0;
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        group->f48 = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* one halfword store over state and f0B (splitting both clears into named byte clears changes nine listing lines and adds 8 bytes) */
            if (group->f00 & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (group->f48 & 0xF00) { /* the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* one halfword store over state and f0B (splitting both clears into named byte clears changes nine listing lines and adds 8 bytes) */
            if (group->f00 & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (group->f00 & 0x10) {
            group->f00 |= 1;
        }
        break;
    }
}
