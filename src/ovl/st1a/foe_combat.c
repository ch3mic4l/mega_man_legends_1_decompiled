/* DATA-OK: decompiled control flow, record offsets and packet constants; no game data. */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "nearobj.h"
#include "ovl/st1a_decls.h"
/* Switch on the byte at +9 (f09). Case 0: Actor_anim_select_yaw_pose(rec, 0x11, 0) and f09++. Case 1:
 * Actor_anim_tick_b(rec) and f09++. Case 3: St1a_start_script_track_1_b(owner, 9), St1a_start_script_track_0_b(owner, 5), f09++,
 * then falls into case 4, which calls Actor_anim_tick_b(rec). Cases 2 and 5 do nothing. */
void MainGate_step_kind_13_scene_01_anim_11(StgRec *h, StgRec *owner) {
    switch (h->f09) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)h, 0x11, 0);
        goto next;
    case 1:
        Actor_anim_tick_b(h);
    next:
        h->f09++;
        break;
    case 3:
        St1a_start_script_track_1_b(owner, 9);
        St1a_start_script_track_0_b(owner, 5);
        h->f09++;
        /* fallthrough */
    case 4:
        Actor_anim_tick_b(h);
        break;
    case 2:
    case 5:
        break;
    }
}

/* Switch on f09. Case 0: St1a_start_script_track_1_b(owner, 1), St1a_start_script_track_0_b(owner, 1), Actor_anim_select_yaw_pose(rec,
 * 0x12, 0), f09++. Cases 1 and 3: Actor_anim_tick_b(rec). Case 2: f56 = 0, Actor_anim_select_yaw_pose(rec, 0x13,
 * 0), f09++. Then, whatever f09 was, switches on D_800C4C58: 0x32 calls St1a_start_script_track_1_b(owner, 4),
 * 0x78 calls St1a_start_script_track_1_b(owner, 1). */
void MainGate_step_kind_13_scene_02_anims_12_13(StgRec *record, StgRec *owner) {
    switch (record->f09) {
    case 0:
        St1a_start_script_track_1_b(owner, 1);
        St1a_start_script_track_0_b(owner, 1);
        Actor_anim_select_yaw_pose((u8 *)record, 0x12, 0);
        record->f09++;
        break;
    case 1:
    case 3:
        Actor_anim_tick_b(record);
        break;
    case 2:
        record->f56 = 0;
        Actor_anim_select_yaw_pose((u8 *)record, 0x13, 0);
        record->f09++;
        break;
    }
    switch (D_800C4C58) {
    case 0x32:
        St1a_start_script_track_1_b(owner, 4);
        break;
    case 0x78:
        St1a_start_script_track_1_b(owner, 1);
        break;
    }
}

/* Switch on f09. Case 0: Actor_anim_select_yaw_pose(rec, 0x14, 0), f09++. Cases 1 and 3: Actor_anim_tick_b(rec).
 * Case 2: Actor_anim_select_yaw_pose(rec, 0, 0), f09++. Then switches on D_800C4C58: 0 calls
 * St1a_start_script_track_0_b(other, 2) and St1a_start_script_track_1_b(other, 5); 0x96 calls St1a_start_script_track_1_b(other, 2). */
void MainGate_step_kind_13_scene_04_anims_14_00(StgRec *rec, StgRec *other) {
    switch (rec->f09) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *) rec, 0x14, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
    case 3:
        Actor_anim_tick_b((u8 *) rec);
        break;
    case 2:
        Actor_anim_select_yaw_pose((u8 *) rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    }
    switch (D_800C4C58) {
    case 0x0:
        St1a_start_script_track_0_b(other, 2);
        St1a_start_script_track_1_b(other, 5);
        break;
    case 0x96:
        St1a_start_script_track_1_b(other, 2);
        break;
    }
}

/* Calls Actor_anim_tick_b(rec), then switches on D_800C4C58: 0 calls St1a_start_script_track_0_b(owner, 1) and
 * St1a_start_script_track_1_b(owner, 4); 0x82 calls St1a_start_script_track_1_b(owner, 4); 0x78 and 0xBE call
 * St1a_start_script_track_1_b(owner, 1). */
void MainGate_step_kind_13_scene_05_track_cues(StgRec *record, StgRec *owner) {
    Actor_anim_tick_b(record);
    /* matching form: St1a_start_script_track_1_b is called in each arm; one call after the switch (the argument chosen per arm) changes 15 lines and shrinks the function from 160 to 140 bytes */
    switch (D_800C4C58) {
    case 0x0:
        St1a_start_script_track_0_b(owner, 1);
        St1a_start_script_track_1_b(owner, 4);
        break;
    case 0x82:
        St1a_start_script_track_1_b(owner, 4);
        break;
    case 0x78:
    case 0xBE:
        St1a_start_script_track_1_b(owner, 1);
        break;
    }
}

/* Calls Actor_anim_tick_b(rec), then switches on D_800C4C58: 0 calls St1a_start_script_track_0_b(owner, 1) and
 * St1a_start_script_track_1_b(owner, 1); 0x28, 0x78 and 0x104 call St1a_start_script_track_1_b(owner, 4); 0x6E, 0xE6 and 0x17C
 * call St1a_start_script_track_1_b(owner, 1). */
void MainGate_step_kind_13_scene_0E_track_cues(StgRec *record, StgRec *owner) {
    Actor_anim_tick_b(record);
    /* matching form: St1a_start_script_track_1_b is called in each arm and the three identical arguments-4 arms stay apart; merged into one arm they change 20 lines and shrink the function from 240 to 212 bytes */
    switch (D_800C4C58) {
    case 0x0:
        St1a_start_script_track_0_b(owner, 1);
        St1a_start_script_track_1_b(owner, 1);
        break;
    case 0x28:
        St1a_start_script_track_1_b(owner, 4);
        break;
    case 0x78:
        St1a_start_script_track_1_b(owner, 4);
        break;
    case 0x104:
        St1a_start_script_track_1_b(owner, 4);
        break;
    case 0x17C:
    case 0xE6:
    case 0x6E:
        St1a_start_script_track_1_b(owner, 1);
        break;
    }
}

/* Calls Actor_anim_tick_b(record); unused is unused. */
void St1a_step_actor_animation_801C(StgRec *record, StgRec *unused) {
    Actor_anim_tick_b(record);
}

/* Byte f09: 0 calls Actor_anim_select_yaw_pose(rec, 0x15, 0) and increments f09; 1 calls Actor_anim_tick_b(rec);
 * other values do nothing. Then, whatever f09 was, switches on D_800C4C58: 0 calls
 * St1a_start_script_track_0_b(owner, 3) and St1a_start_script_track_1_b(owner, 3); 0x14 and 0x3C call St1a_start_script_track_1_b(owner, 6);
 * 0x28 and 0x91 call St1a_start_script_track_1_b(owner, 3). */
void MainGate_step_kind_13_scene_10_anim_15(StgRec *h, StgRec *owner) {
    u8 *record_bytes = (u8 *)h;
    s32 s = h->f09;

    if (s != 1) {
        if (s < 2) {
            if (s == 0) {
                Actor_anim_select_yaw_pose(record_bytes, 0x15, 0);
                h->f09++;
            }
        }
    } else {
        Actor_anim_tick_b(record_bytes);
    }
    /* matching form: St1a_start_script_track_1_b is called in each arm and the arms for 0x14 and 0x3C stay apart; merged they change 8 lines and shrink the function from 252 to 244 bytes */
    switch (D_800C4C58) {
    case 0x0:
        St1a_start_script_track_0_b(owner, 3);
        St1a_start_script_track_1_b(owner, 3);
        break;
    case 0x14:
        St1a_start_script_track_1_b(owner, 6);
        break;
    case 0x3C:
        St1a_start_script_track_1_b(owner, 6);
        break;
    case 0x28:
    case 0x91:
        St1a_start_script_track_1_b(owner, 3);
        break;
    }
}

extern u32 St1a_kind_13_scene_mode_handlers[];
typedef void StgFnRecRec(StgRec *, StgRec *);

/* Handler of the table St1a_kind_13_variant_0_states (StgFnSub shape: record and sub-record): when St1a_kind_13_scene_mode_handlers has an entry for the stage
 * D_800C4C51, saves the previous position, fixed-point position and rotation, runs that entry with the sub-record,
 * then MainGate_step_kind_13_script_pair, and calls Shadow_queue_actor with 0x64 and 0x200. */
void MainGate_step_kind_13_scene_indexed_mode(void *h, void *owner) {
    StgRec *record = (StgRec *)h;
    StgMove *m = (StgMove *)record;
    u8 *stage_idx = &D_800C4C51;

    if (St1a_kind_13_scene_mode_handlers[*stage_idx] != 0) {
        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        PS1_FN(StgFnRecRec, St1a_kind_13_scene_mode_handlers[*stage_idx])(record, (StgRec *)owner);
        MainGate_step_kind_13_script_pair(record, PS1_A(owner));
        Shadow_queue_actor((u8 *)record, 0x64, 0x200, 0);
    }
}

/* Calls the function at St1a_kind_13_variant_0_states[f08] with (rec, &rec->f4E0); unused is unused. */
void MainGate_step_kind_13_variant_0(void *record, void *unused) {
    StgRec *r = (StgRec *)record;

    PS1_FN(StgFnSub, St1a_kind_13_variant_0_states[r->f08])(record, &r->f4E0);
}

/* Initializes the actor, sets the owner's states to 4 and 7, and starts animation 0x16.
 * Advances the actor's f08 phase after the calls. */
void St1a_init_actor_owner_states(void *record, void *owner) {
    StgRec *rec = (StgRec *)record;

    St1a_init_record_eighth_scale(rec, owner);
    St1a_start_script_track_0_b(owner, 4);
    St1a_start_script_track_1_b(owner, 7);
    Actor_anim_select_yaw_pose((u8 *)rec, 0x16, 0);
    rec->f08++;
}

/* With SCENE_STATE_BYTE == 1, switches on D_800C4C58: 0x73 and 0x46 call St1a_start_script_track_1_b(owner, 8);
 * 0xAF and 0x64 call St1a_start_script_track_1_b(owner, 7); 0xE6 increments D_800C4C4E. Always then calls
 * Actor_anim_tick_b(record). */
void MainGate_step_kind_13_variant_1_scene_cues(void *record, void *owner) {
    if (SCENE_STATE_BYTE == 1) {
        switch (D_800C4C58) {
        case 0x73:
        case 0x46:
            St1a_start_script_track_1_b(owner, 8);
            break;
        case 0xAF:
        case 0x64:
            St1a_start_script_track_1_b(owner, 7);
            break;
        case 0xE6:
            D_800C4C4E += 1;
            break;
        }
    }
    Actor_anim_tick_b(record);
}

/* Calls the function at St1a_kind_13_variant_1_states[f08] with (rec, &rec->f4E0), then MainGate_step_kind_13_script_pair(rec, the PS1
 * address of owner). */
void MainGate_step_kind_13_variant_1(void *h, void *owner) {
    StgRec *record = (StgRec *)h;

    PS1_FN(StgFnSub, St1a_kind_13_variant_1_states[record->f08])(record, &record->f4E0);
    MainGate_step_kind_13_script_pair(record, PS1_A(owner));
}

/* Calls the function at St1a_kind_13_variants[f03] with (rec, &rec->f4E0). */
void MainGate_step_kind_13_actor(ObjHdr *h) {
    StgRec *record = (StgRec *)h;

    PS1_FN(StgFnSub, St1a_kind_13_variants[record->f03])(record, &record->f4E0);
}

/* The 0x14-byte block initialised by Stg_scene_synced_actor_init: f02 selects the
 * animation entry and f12 gates the extra update; the cursor bytes lie between. */
typedef struct {
    u16 shade_step;
    s16 anim_entry;
    u8 cursors[0xE];
    u8 shadow_on;
    u8 pad13;
} StgAnimCursorBlock;
PS1_LAYOUT(StgAnimCursorBlock, 0x14);

/* Copies pos, fix and rot to pos2, fix2 and rot2 and fAD = fAC. Calls the function at
 * St1a_scene_synced_actor_states[f08] with (rec, D_800C4C48, f4E0), then St1a_step_model_row_script_pair_rows_0D_0F(rec, f4E0). When fAC != fAD
 * it calls Actor_anim_select_yaw_pose(rec, fAC, the halfword f02 of the sub-record), else Actor_anim_tick_b(rec).
 * When the byte at +0x12 of the sub-record is nonzero, calls Shadow_queue_actor(rec, 0x80, 0x200, 0). St1a_pool_40_kind_13_handlers[1]: class-0x40 kind 0x13, sub 1. */
void MainGate_step_kind_13_sub_1_actor(ObjHdr *header) {
    StgRec *obj = (StgRec *)header;

    /* NEEDED: u32 and s32 anim_id each differ by 1 line (288 -> 288 B). */
    u8 anim_id;
    /* D7: the typed block supplies distinct fields f02 and f12 after the calls. */
    StgAnimCursorBlock *cursor_block;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    cursor_block = (StgAnimCursorBlock *)obj->f4E0;
    PS1_FN(StgFnArgs, St1a_scene_synced_actor_states[obj->f08])(obj, D_800C4C48, cursor_block);
    St1a_step_model_row_script_pair_rows_0D_0F(obj, cursor_block);
    anim_id = obj->anim_id;
    if (anim_id != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)anim_id, (s32)cursor_block->anim_entry);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (cursor_block->shadow_on != 0) {
        Shadow_queue_actor((u8 *)obj, 0x80, 0x200, 0);
    }
}

/* An init step of a stage object (st1a): sets the record's flags, pose and the two colour words (f158, f15C/f15E), clears f78, sets
 * fAD to 0xFF and the first two halfwords of the init block to 0, runs the two init calls Stg_start_first_script_cursor_f / Stg_start_second_script_cursor_f on the
 * block, then splits on f03: 0 gives colour 0x421, fAC 1, init byte 0x12 = 0 and state f08 = 1; otherwise colour 0x4210, fAC 0,
 * byte 0x12 = 1 and f08 = 2. Ends with f09, state and f0B cleared. rec: the object; scene: unused (the scene record); block: its
 * 0x14-byte init block (StgAnimCursorBlock). St1a_scene_synced_actor_states[0]; Stg_step_scene_synced_actor is [1]. */
void Stg_scene_synced_actor_init(StgRec *rec, void *scene, void *block) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f78 = 0;
    rec->prev_anim_id = 0xFF;
    ((StgAnimCursorBlock *)block)->shade_step = 0;
    ((StgAnimCursorBlock *)block)->anim_entry = 0;
    Stg_start_first_script_cursor_f(rec, block, 0);
    Stg_start_second_script_cursor_f(rec, block, 0);
    if (rec->f03 == 0) {
        rec->f15E = 0x421;
        rec->anim_id = 1;
        ((StgAnimCursorBlock *)block)->shadow_on = 0;
        rec->f08 = 1;
    } else {
        rec->f15E = 0x4210;
        rec->anim_id = 0;
        ((StgAnimCursorBlock *)block)->shadow_on = 1;
        rec->f08 = 2;
    }
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

/* Table handler: switch on f09 (0 to 17), keyed on the other record scene's f09 and f10. Most
 * states wait for particular (scene->f09, scene->f10) values, then call Stg_start_first_script_cursor_f /
 * Stg_start_second_script_cursor_f on the 0x4E0 sub-record with a table index, and/or set fAC, sub f02 = 0 and
 * f09++; states 0, 1, 2, 12, 14, 16 and 17 first set fAD = 0xFF. State 1 steps sub f00 and sets
 * f15E = ((f00 >> 3) + 1) * 0x421 (as s16) until it equals 0x4210, then clears f00 and f09++.
 * State 4 (scene f09 0xC, f10 1) sets sub f12 = 1 and subtracts 0x100 from pos.z and fix.z. State
 * 15 waits for fA4 == 0x27; state 16 clears sub f12 on scene f09 0x21, f10 1; state 17 does
 * nothing more. */
void Stg_step_scene_synced_actor(StgRec *record, void *scene_data, void *sub_data) {
    StgRec *scene = (StgRec *)scene_data; /* the table's type passes void *: the scene record and the 0x4E0 sub-record */
    StgAnimCursorBlock *sub = (StgAnimCursorBlock *)sub_data; /* PS1-layout: the 0x14-byte sub-record at 0x4E0 */
    s32 shade_step;
    s16 shade; /* narrow on purpose: the original compares the sign-extended product with 0x4210 */
    u16 moved_z; /* narrow on purpose: the original shifts the halfword it has just stored */

    switch (record->f09) {
    case 0:
        record->prev_anim_id = 0xFF;
        if (scene->f09 == 6 && scene->f10 == 0x3C) {
            record->f09 += 1;
        }
        break;
    case 1:
        record->prev_anim_id = 0xFF;
        sub->shade_step += 1;
        shade_step = ((s16)sub->shade_step >> 3) + 1;
        shade = shade_step * 0x421;
        record->f15E = shade;
        if (shade == 0x4210) {
            sub->shade_step = 0;
            record->f09 += 1;
        }
        break;
    case 2:
        record->prev_anim_id = 0xFF;
        if (scene->f09 == 8) {
            if (scene->f10 == 0x1E) {
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 8);
                break;
            }
        }
        if (scene->f09 == 0xA && scene->f10 == 0xA) {
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 9);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 9);
            record->f09 += 1;
        }
        break;
    case 3:
        if (scene->f09 == 0xB && scene->f10 == 0x1E) {
            record->anim_id = 2;
            sub->anim_entry = 0;
            record->f09 += 1;
        }
        break;
    case 4:
        if (scene->f09 == 0xC && scene->f10 == 1) {
            sub->shadow_on = 1;
            moved_z = record->pos.z - 0x100;
            record->pos.z = moved_z;
            ((StgMove *)record)->fix.z = (u32)moved_z << 16;
        }
        if (record->fA7 == -1) {
            record->anim_id = 3;
            sub->anim_entry = 0;
            record->f09 += 1;
        }
        break;
    case 5:
        if (scene->f09 == 0xD && scene->f10 == 1) {
            record->anim_id = 4;
            sub->anim_entry = 0;
            record->f09 += 1;
        }
        break;
    case 6:
        if (scene->f09 == 0xD) {
            switch (scene->f10) {
            case 0x1E:
            case 0x7D:
            case 0xD2:
            case 0x104:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 10);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 10);
                break;
            case 0x69:
            case 0xC0:
            case 0xEB:
            case 0x14D:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 1);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 1);
                break;
            case 0x16D:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 3);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xB);
                break;
            case 0x17C:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xC);
                break;
            case 0x1AE:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 3);
                break;
            }
        } else if (scene->f09 == 0xF && scene->f10 == 1) {
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 4);
        } else if (scene->f09 == 0x10 && scene->f10 == 1) {
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 3);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 5);
            record->f09 += 1;
        }
        break;
    case 7:
        if (scene->f09 == 0x10) {
            switch (scene->f10) {
            case 0xA:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xC);
                break;
            case 0x23:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 5);
                break;
            case 0x50:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 5);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xC);
                break;
            case 0x82: /* identical to case 0x50, kept apart: merged arms compile to one block, the original has two */
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 5);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xC);
                break;
            case 0x64:
            case 0xB4:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 3);
                break;
            case 0xC8:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 6);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xC);
                break;
            case 0x122:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 6);
                break;
            case 0x12C:
                record->anim_id = 5;
                sub->anim_entry = 0;
                record->f09 += 1;
                break;
            }
        }
        break;
    case 8:
        if (scene->f09 == 0x10) {
            if (scene->f10 == 0x140) {
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xD);
            } else if (scene->f10 == 0x168) {
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 7);
            }
        } else if (scene->f09 == 0x12 && scene->f10 == 1) {
            record->f56 = 0x100;
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 4);
            record->anim_id = 4;
            sub->anim_entry = 0;
            record->f09 += 1;
        }
        break;
    case 9:
        if (scene->f09 == 0x12) {
            switch (scene->f10) {
            case 0x1E:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xD);
                break;
            case 0x78:
                record->anim_id = 6;
                sub->anim_entry = 0;
                break;
            case 0xDC:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 4);
                break;
            }
        } else if (scene->f09 == 0x14 && scene->f10 == 1) {
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 1);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 1);
            record->f09 += 1;
        }
        break;
    case 10:
        if (scene->f09 == 0x14) {
            switch (scene->f10) {
            case 0x14:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xA);
                break;
            case 0x9F: /* the three arms are identical, kept apart as the original has three blocks */
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xA);
                break;
            case 0x116:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xA);
                break;
            case 0x87:
            case 0xFE:
            case 0x1A4:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 1);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 1);
                break;
            case 0x1A9:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 7);
                record->anim_id = 7;
                sub->anim_entry = 0;
                break;
            case 0x217:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 4);
                break;
            case 0x1AE:
            case 0x230:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xD);
                break;
            }
        } else if (scene->f09 == 0x15 && scene->f10 == 1) {
            record->f56 = 0x400;
            record->anim_id = 4;
            sub->anim_entry = 0;
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 4);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 8);
            record->f09 += 1;
        }
        break;
    case 11:
        if (scene->f09 == 0x16) {
            switch (scene->f10) {
            case 0x28:
            case 0x69:
            case 0xBE:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 8);
                break;
            case 0xA:
            case 0x3C:
            case 0x78:
            case 0xC8:
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xE);
                break;
            }
        } else if (scene->f09 == 0x17 && scene->f10 == 1) {
            record->f56 = 0;
            record->anim_id = 8;
            sub->anim_entry = 0;
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 1);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 1);
            record->f09 += 1;
        }
        break;
    case 12:
        record->prev_anim_id = 0xFF;
        if (scene->f09 == 0x18 && scene->f10 == 0xA) {
            record->f09 += 1;
        }
        break;
    case 13:
        if (scene->f09 == 0x19 && scene->f10 == 1) {
            record->anim_id = 9;
            sub->anim_entry = 0;
            record->f09 += 1;
        }
        break;
    case 14:
        record->prev_anim_id = 0xFF;
        if (scene->f09 == 0x1E) {
            switch (scene->f10) {
            case 0x1E:
            case 0x5A:
            case 0xFA:
            case 0x19A:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 10);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 10);
                break;
            case 0x3C:
            case 0xDC:
            case 0x190:
            case 0x1D6:
                Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 1);
                Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 1);
                break;
            }
        } else if (scene->f09 == 0x1F && scene->f10 == 0xA) {
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 0xA);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 0xA);
            record->f09 += 1;
        }
        break;
    case 15:
        if (scene->f09 == 0x1F && scene->f10 == 0x14) {
            Stg_start_first_script_cursor_f(record, (StgInitA *)sub, 1);
            Stg_start_second_script_cursor_f(record, (StgInitB *)sub, 1);
        }
        if (record->fA4 == 0x27) {
            record->anim_id = 9;
            sub->anim_entry = 0x27;
            record->f09 += 1;
        }
        break;
    case 16:
        record->prev_anim_id = 0xFF;
        if (scene->f09 == 0x21 && scene->f10 == 1) {
            sub->shadow_on = 0;
            record->f09 += 1;
        }
        break;
    case 17:
        record->prev_anim_id = 0xFF;
        break;
    }
}

/* The scene synced actor state table selects this empty callback.
 * St1a_scene_synced_actor_states word 2. */
void Stg_step_scene_synced_actor_state_02_idle(StgRec *unused, void *unused1, void *unused2) {}

/* Sets fE = 0, fC = 0, fD = -1 and f04 = St1a_first_script_cursor_scripts_f[script_index] on the init record cursor. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_f(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St1a_first_script_cursor_scripts_f[script_index];
}

/* Sets f11 = 0, fF = 0, f10 = -1 and f08 = St1a_second_script_cursor_scripts_f[script_index] on the init record cursor. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_f(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St1a_second_script_cursor_scripts_f[script_index];
}

/* Two scrolling-text cursors in one block (PS1-layout): the address of a byte string at +4 and +8, the byte last read at +0xC and +0xF,
 * the byte last used at +0xD and +0x10, the index into each string at +0xE and +0x11. */
typedef struct {
    u8 pad0[0x4];
    u32 str1;       /* 0x04 */
    u32 str2;       /* 0x08 */
    u8 cur1;        /* 0x0C */
    s8 prev1;       /* 0x0D */
    s8 idx1;        /* 0x0E */
    u8 cur2;        /* 0x0F */
    s8 prev2;       /* 0x10 */
    s8 idx2;        /* 0x11 */
} StgTextCur2;
PS1_LAYOUT(StgTextCur2, 0x14);
/* Steps two byte-script cursors: 0x7E holds and 0x7F wraps to index zero.
 * A changed byte updates model f88 target rows 0xD and 0xF from source
 * rows 0xE and 0x10, using keys 0xE000D and 0x10000F. The nearby
 * St1a_step_model_row_script_pair_rows_04_06 uses the same cursor mechanism with different row keys. */
void St1a_step_model_row_script_pair_rows_0D_0F(StgRec *rec, void *cursors) {
    StgTextCur2 *sequence_pair = (StgTextCur2 *)cursors;
    s8 first_cursor = sequence_pair->idx1; /* matching: the index locals stay signed bytes (an s32 first_cursor changes twelve listing lines and frame offsets; an s32 second_cursor changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s32 first_next_byte = PS1_P(s8, sequence_pair->str1)[first_cursor + 1];
    s8 second_cursor; /* a second pair of locals: reusing first_cursor and first_next_byte for the second cursor changes the scheduling; matching: the index locals stay signed bytes (an s32 first_cursor changes twelve listing lines and frame offsets; an s32 second_cursor changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s32 second_next_byte;

    if (first_next_byte != 0x7E) {
        if (first_next_byte == 0x7F) {
            sequence_pair->idx1 = 0;
        } else {
            sequence_pair->idx1 = first_cursor + 1;
        }
    }
    sequence_pair->cur1 = PS1_P(u8, sequence_pair->str1)[sequence_pair->idx1];
    if ((s8)sequence_pair->cur1 != sequence_pair->prev1) {
        Model_rows_copy_with_delta(rec->f88, 0xE000D, Math_pack_divmod_scaled((s8)sequence_pair->cur1, 0x3E, 0x3A, 4));
    }
    sequence_pair->prev1 = sequence_pair->cur1;
    second_cursor = sequence_pair->idx2;
    /* `sequence_pair->str2` is read 2 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    second_next_byte = PS1_P(s8, sequence_pair->str2)[second_cursor + 1];
    if (second_next_byte != 0x7E) {
        if (second_next_byte == 0x7F) {
            sequence_pair->idx2 = 0;
        } else {
            sequence_pair->idx2 = second_cursor + 1;
        }
    }
    sequence_pair->cur2 = PS1_P(u8, sequence_pair->str2)[sequence_pair->idx2];
    if ((s8)sequence_pair->cur2 != sequence_pair->prev2) {
        Model_rows_copy_with_delta(rec->f88, 0x10000F, Math_pack_divmod_scaled((s8)sequence_pair->cur2, 0x3E, 0x3A, 4));
    }
    sequence_pair->prev2 = sequence_pair->cur2;
}

extern u32 St1a_foe_states[];
extern s16 Player_life;
/* The head of the sub-record at 0x440 (PS1-layout): `flags.w` is the packed view of the flags halfword (+0x440) and the random
 * halfword (+0x442, `s->f02 = rand()` in Stg_foe_step_combat_actor), read whole; `flags.h` is the flags halfword written alone. Word +0x18. */
typedef struct {
    union {
        u32 w;
        u16 h;
    } flags;         /* 0x00 */
    u8 pad04[0x14];
    u32 f18;         /* 0x18 */
    u8 pad1C[0x5E];
    s16 cue_priority; /* 0x7A (0x4BA), an arming counter: lh in this handler and in the hop, ring, spin and hit handlers */
} StgFoeFlags;
PS1_LAYOUT(StgFoeFlags, 0x7C);


/* Per-frame handler of class-0x40 kind 0x13 sub 2 (St1a_pool_40_kind_13_handlers[2]): runs the state handler St1a_foe_states[f08], then, while the
 * halfword at +0x4BA is below 2, sets flag 0x200 of the sub-record if Player_life <= 0 (also arming +0x4BA/+0x4B8 and
 * sound 0x1E9 when mask 0x10200 of the packed word is clear: flag 0x200 and the low bit of the random halfword), else clears
 * it. Always clears sub word +0x18. */
void MainGate_step_kind_13_sub_2_actor(ObjHdr *h) {
    StgFoeFlags *sub; /* the 0x440 sub-record, taken after the state handler */

    PS1_FN(StgFn, St1a_foe_states[((StgRec *)h)->f08])((StgRec *)h);
    sub = (StgFoeFlags *)((u8 *)h + 0x440); /* PS1-layout */
    if (sub->cue_priority < 2) {
        if (Player_life <= 0) {
            if (!(sub->flags.w & 0x10200)) {
                sub->cue_priority = 2;
                *(s16 *)((u8 *)h + 0x4B8) = 0x3C; /* PS1-layout */
                Sound_queue_command_at(0x1E9, &((StgMove *)h)->pos);
            }
            sub->flags.h |= 0x200;
        } else {
            sub->flags.h &= 0xFDFF;
        }
    }
    sub->f18 = 0;
}

extern s32 St1a_foe_combat_thresholds[5];

/* The sub-record at 0x440 of the record as Stg_foe_init_combat_actor initialises it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;       /* 0x00 */
    u8 pad02[0x2];
    u32 f04;         /* 0x04 */
    u32 f08;         /* 0x08 */
    u32 collide_result; /* 0x0C */
    u8 pad10[0x8];
    u32 f18;         /* 0x18 */
    u32 f1C;         /* 0x1C */
    u8 pad20[0x32];
    s8 near_entry_index; /* 0x52 */
    s8 probe_index;  /* 0x53 */
    u32 f54;         /* 0x54 */
    u32 effect0;     /* 0x58, address of an effect object */
    u32 effect1;     /* 0x5C, address of an effect object */
    u32 effect2;     /* 0x60, address of an effect object */
    u32 effect3;     /* 0x64, address of an effect object */
    u8 pad68[0x8];
    u16 f70;         /* 0x70 */
    u8 f72;          /* 0x72 */
    u8 f73;          /* 0x73 */
    u32 threshold_cursor; /* 0x74, address of the list of thresholds */
    u16 cue_hold;    /* 0x78 */
    s16 cue_priority; /* 0x7A */
    u8 f7C;          /* 0x7C */
    u8 f7D;          /* 0x7D */
    u8 f7E;          /* 0x7E */
    u8 f7F;          /* 0x7F */
} StgFoeInit;
PS1_LAYOUT(StgFoeInit, 0x80);

/* The head of the effect object Pool_take_class60_actor hands out, as this initialiser fills it (PS1-layout). */
typedef struct {
    s8 f00;          /* 0x00 */
    u8 pad01;
    u8 f02;          /* 0x02 */
    u8 pad03[0x3];
    u8 f06;          /* 0x06 */
    u8 pad07[0x5];
    u8 fC;           /* 0x0C */
    u8 fD;           /* 0x0D */
} StgFoeEff;
PS1_LAYOUT(StgFoeEff, 0xE);

void Stg_foe_step_combat_actor(StgRec *foe);

/* Sets the colour halfword (the pad of the 16 vectors from 0x180) of a foe record to c. */
static inline void Foe_set_tint(StgRec *rec, u16 c) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        *(s16 *)((u8 *)rec + 0x186 + i * 8) = c; /* PS1-layout: the pad halfword of the 16 vectors from 0x180 (the loop runs past f180[10]) */
    }
}

/* Set-up of a foe record: f00 mask 0x02, the model (Table_lookup_entry_stage) and scale, the grey tint 0x4210 on the 16 vectors from 0x180, and
 * clears of the record and its block at +0x440. Takes four effect objects (Pool_take_class60_actor) into the block, hit points from byte 8 of
 * Stage_class_40_kind_table[f02] (<< 7) into f6E/fB0/fB2 and their 90/60/40/10 % thresholds into St1a_foe_combat_thresholds (block f74); sets f08 = 1, then calls
 * Actor_anim_select_yaw_pose, Hud_row_take and Stg_foe_step_combat_actor. The caller is not in C yet and the foe kind is unknown. */
/* Initialize the foe's model and tint, allocate its four effects,
 * set its HP thresholds, and register the HUD row before its first update. */
void Stg_foe_init_combat_actor(StgRec *foe) {
    StgFoeInit *combat = (StgFoeInit *)((u8 *)foe + 0x440); /* PS1-layout */
    u8 *effect;
    s32 hit_points;

    foe->f00 |= 2;
    Table_lookup_entry_stage((u8 *)foe, NULL);
    foe->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(foe, 0x200, 0);
    foe->f15E = 0; /* the original clears f15E again after the pair store (without it: ten listing lines differ, 4 bytes shorter) */
    Foe_set_tint(foe, 0x4210);
    foe->rot_x = 0;
    foe->rot_z = 0;
    STG_SET_HALF_PAIR(foe->f64, foe->f66, 0, 0);
    STG_SET_HALF_PAIR(foe->vel_x, foe->vel_y, 0, 0);
    STG_SET_HALF_PAIR(foe->vel_z, foe->f4A, 0, 0);
    combat->flags = 0x26;
    combat->f04 = 0;
    combat->f08 = 0;
    combat->f18 = 0;
    combat->f1C = 0;
    Chase_init((u8 *)combat + 0x28 /* PS1-layout */, 0, -0x60);
    combat->collide_result = 0;
    combat->near_entry_index = 0;
    combat->probe_index = 0;
    combat->f54 = 0;
    combat->f70 = 0;
    combat->f72 = 0;
    combat->f73 = 0;
    combat->cue_priority = -1;
    combat->cue_hold = 0;
    combat->f7E = 0;
    combat->f7C = 0;
    combat->f7D = 0;
    combat->f7F = 0;
    effect = Pool_take_class60_actor();
    combat->effect0 = PS1_A(effect);
    if (effect != NULL) {
        *effect = 1;
        /* combat->f58 read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, combat->effect0)->f02 = 0x34;
        PS1_P(StgFoeEff, combat->effect0)->fC = foe->f01;
        PS1_P(StgFoeEff, combat->effect0)->fD = 5;
        foe->f10F = -1;
        PS1_P(StgFoeEff, combat->effect0)->f06 |= 0x20;
    }
    effect = Pool_take_class60_actor();
    combat->effect1 = PS1_A(effect);
    if (effect != NULL) {
        *effect = 1;
        /* combat->f5C read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, combat->effect1)->f02 = 0x34;
        PS1_P(StgFoeEff, combat->effect1)->fC = foe->f01;
        PS1_P(StgFoeEff, combat->effect1)->fD = 0xA;
        foe->f123 = -1;
        PS1_P(StgFoeEff, combat->effect1)->f06 |= 0x20;
    }
    effect = Pool_take_class60_actor();
    combat->effect2 = PS1_A(effect);
    if (effect != NULL) {
        *effect = 1;
        /* combat->f60 read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, combat->effect2)->f02 = 0x34;
        PS1_P(StgFoeEff, combat->effect2)->fC = foe->f01;
        PS1_P(StgFoeEff, combat->effect2)->fD = 6;
        foe->f113 = -1;
        PS1_P(StgFoeEff, combat->effect2)->f06 |= 0x20;
    }
    effect = Pool_take_class60_actor();
    combat->effect3 = PS1_A(effect);
    if (effect != NULL) {
        *effect = 1;
        /* combat->f64 read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, combat->effect3)->f02 = 0x34;
        PS1_P(StgFoeEff, combat->effect3)->fC = foe->f01;
        PS1_P(StgFoeEff, combat->effect3)->fD = 0xB;
        foe->f127 = -1;
        PS1_P(StgFoeEff, combat->effect3)->f06 |= 0x20;
    }
    hit_points = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + foe->f02 * 4))[8] << 7; /* PS1-layout: entry of the table, byte +8 */
    foe->f6E = hit_points;
    foe->f78 = 0;
    foe->f10 = 0;
    foe->fB0 = hit_points;
    foe->fB2 = hit_points;
    /* foe->f6E read again for each threshold: cached in a local, 75 differing lines (1012 -> 884 B) */
    St1a_foe_combat_thresholds[0] = foe->f6E / 10 * 9;
    St1a_foe_combat_thresholds[1] = foe->f6E / 10 * 6;
    St1a_foe_combat_thresholds[2] = foe->f6E / 10 * 4;
    St1a_foe_combat_thresholds[3] = foe->f6E / 10;
    St1a_foe_combat_thresholds[4] = -1;
    combat->threshold_cursor = PS1_A(St1a_foe_combat_thresholds);
    foe->f08 = 1;
    foe->f09 = 0;
    STG_SET_BYTE_PAIR(foe->state, foe->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)foe, 0, 0);
    Hud_row_take((u8 *)foe, 0, 0, 0x81, 0x805058);
    Stg_foe_step_combat_actor(foe);
}

/* Per-tick update of a foe record: copies fAC to fAD and pos/fix/rot to pos2/fix2/rot2, sets the pad halfwords of the 16 vectors from 0x180
 * to 0x4210, stores rand() in f02 of the block at +0x440, calls Hud_life_gauge_blink_once, calls St1a_foe_apply_hit_damage when bit 2 of the block's f00 is set and
 * runs the handler St1a_foe_combat_phases[f09]. It then sets the record's f78 from D_80132DE4[block f53] and the block's fC to Contact_move_actor when that
 * f78 is nonzero, else to 0. When bit 0 of the block's f00 is set it updates f09 according to its current value (calling St1a_choose_next_state or
 * setting 7 depending on the life f6E), zeroes the state/f0B halfword and clears the bit. It decrements the block's fA and f78 while they
 * are nonzero (f7A = -1 when f78 is 0). When bit 5 of the block's f00 is set it calls Actor_anim_select_yaw_pose(rec, fAC, 0) if fAC differs from fAD,
 * else Actor_anim_tick_b(rec); when the bit is clear it calls Actor_anim_unpack_pose and Actor_pose_build_yaw. It sets f44/f46/f48 to 16 times the change of
 * pos.x/y/z since pos2, calls Shadow_queue_actor when bit 1 of f00 is set and the first pad halfword is 0x4210, and, when bit 0 of f00 and bit 1
 * of the block's f00 are set, rotates a vector (0, +-0x200, 0) by the matrix at +0x240 and calls Nearobj_append_single with the first pad vector
 * plus the result. */
/* Update the foe once per tick. Dispatch its attack, consume hit flags
 * and advance its movement, animation and attached effects. */
void Stg_foe_step_combat_actor(StgRec *foe) {
    StgFoeSub *combat = (StgFoeSub *)((u8 *)foe + 0x440); /* PS1-layout */
    s32 entry;
    u8 anim; /* matching: u8, the type of fAC (u32 or s32 changes 2 lines) */

    foe->prev_anim_id = foe->anim_id;
    ((StgMove *)foe)->pos2 = ((StgMove *)foe)->pos;
    ((StgMove *)foe)->fix2 = ((StgMove *)foe)->fix;
    ((StgMove *)foe)->rot2 = ((StgMove *)foe)->rot;
    Foe_set_tint(foe, 0x4210);
    combat->f02 = rand();
    Hud_life_gauge_blink_once();
    foe->f0E &= 0xF8;
    foe->f0F &= 0x11;
    if (combat->flags & 4) {
        St1a_foe_apply_hit_damage(foe);
    }
    PS1_FN(StgFn, St1a_foe_combat_phases[foe->f09])(foe);
    entry = D_80132DE4[combat->f53];
    foe->f78 = entry;
    if (entry != 0) {
        combat->fC = Contact_move_actor((u8 *)foe);
    } else {
        combat->fC = 0;
    }
    if (combat->flags & 1) {
        switch (foe->f09) {
        case 5:
            /* rec->f6E read again in each test: cached in a local, 40 differing lines (996 -> 1004 B) */
            if (foe->f6E > 0 && --combat->f70 != 0) {
                break;
            }
            /* fallthrough */
        case 0:
        case 2:
        case 3:
        case 4:
        case 6:
            if (foe->f6E > 0) {
                St1a_choose_next_state(foe);
            } else {
                foe->f09 = 7;
            }
            break;
        case 1:
            foe->f09 = 2;
            break;
        default:
            foe->f09 = 0;
            break;
        }
        ((StgStateHw *)foe)->state_f0B = 0; /* PS1-layout: state and f0B */
        combat->flags &= 0xFFFE;
    }
    if (combat->flinch_damage != 0) {
        combat->flinch_damage = combat->flinch_damage - 1;
    }
    if (combat->cue_hold != 0) {
        combat->cue_hold = combat->cue_hold - 1;
    } else {
        combat->cue_priority = -1;
    }
    if (combat->flags & 0x20) {
        anim = foe->anim_id;
        if (foe->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)foe, anim, 0);
        } else {
            Actor_anim_tick_b(foe);
        }
    } else {
        Actor_anim_unpack_pose((u8 *)foe);
        Actor_pose_build_yaw((u8 *)foe);
    }
    foe->vel_x = ((u16)((StgMove *)foe)->pos.x - (u16)((StgMove *)foe)->pos2.x) * 0x10;
    foe->vel_y = ((u16)((StgMove *)foe)->pos.y - (u16)((StgMove *)foe)->pos2.y) * 0x10;
    foe->vel_z = ((u16)((StgMove *)foe)->pos.z - (u16)((StgMove *)foe)->pos2.z) * 0x10;
    if ((foe->f00 & 2) && foe->f180[0].pad == 0x4210) {
        Shadow_queue_actor((u8 *)foe, 0x80, 0x200, 0);
    }
    if ((foe->f00 & 1) && (combat->flags & 2)) {
        combat->emit_offset.vx = 0;
        if (combat->flags & 0x400) {
            combat->emit_offset.vy = -0x200;
        } else {
            combat->emit_offset.vy = 0x200;
        }
        combat->emit_offset.vz = 0;
        ApplyMatrix((MATRIX *)((u8 *)foe + 0x240), &combat->emit_offset, &combat->emit_offset_rot); /* PS1-layout */
        combat->emit_x = foe->f180[0].vx + combat->emit_offset_rot.vx;
        combat->emit_y = foe->f180[0].vy + combat->emit_offset_rot.vy;
        combat->emit_z = foe->f180[0].vz + combat->emit_offset_rot.vz;
        Nearobj_append_single((u8 *)combat + 0x10 /* PS1-layout: the 8-byte source */, 0x68, 0, 0x8000, foe->f01,
                      (u8 *)combat + 0x18 /* PS1-layout: the object's record */, D_80132DF0[combat->f52] | combat->f08, 0, 0);
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_class40_free_9AF8(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

/* The sub-record at 0x440 of the record as Stg_foe_step_idle_bob uses it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;      /* 0x00 (0x440) */
    u8 pad02[2];
    s16 wave_index; /* 0x04 (0x444) */
    u8 pad06[2];
    s16 near_entry_bits; /* 0x08 (0x448) */
    u8 pad0A[0x46];
    s16 height_offset; /* 0x50 (0x490) */
    u8 near_entry_index; /* 0x52 (0x492) */
    u8 probe_index; /* 0x53 (0x493) */
} StgBobSub;
PS1_LAYOUT(StgBobSub, 0x54);
/* The head of the effect object Pool_take_class60_actor hands out, as Stg_foe_step_idle_bob fills it (PS1-layout). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01;
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 pad04[6];
    u8 fA;          /* 0x0A */
    u8 fB;          /* 0x0B */
    u8 pad0C[8];
    s16 f14;        /* 0x14 */
    s16 f16;        /* 0x16 */
    s16 f18;        /* 0x18 */
    s16 f1A;        /* 0x1A */
    u8 pad1C[0x10];
    s16 f2C;        /* 0x2C */
    s16 f2E;        /* 0x2E */
    s16 f30;        /* 0x30 */
    s16 f32;        /* 0x32 */
} StgBobEff;
PS1_LAYOUT(StgBobEff, 0x34);
extern s16 D_800BBCF8[];

/* State switch on the sub-record at +0x440. State 0 sets up the sub-record (f50 = -0x60, f04 =
 * 0, mask 0x20 into f00, f08 from byte +0xA of the Stage_class_40_kind_table entry for f02), takes a slot from
 * Pool_take_class60_actor() and fills it when non-NULL, then falls into state 1: sets f4E from f50 +
 * Record_height_probe(rec) - pos.y, calls Actor_move_by_heading with the D_800BBCF8[f04] bob, sets mask 0x01
 * in f00 when f04 is 0x3F, then f04 = (f04 + 1) & 0x3F. */
/* Allocate the idle effect on entry and follow the height curve.
 * Set the ready flag once the bob completes a cycle. */
void Stg_foe_step_idle_bob(StgRec *foe) {
    StgBobSub *bob = (StgBobSub *)((u8 *)foe + 0x440); /* PS1-layout */
    StgBobEff *effect;
    s16 height_delta; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it adds the table entry; an s32 local changes 14 lines and shrinks the function from 392 to 384 bytes */

    switch (foe->state) {
    case 0:
        foe->state++;
        bob->height_offset = -0x60;
        foe->anim_id = 0;
        bob->wave_index = 0;
        bob->flags |= 0x20;
        bob->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + foe->f02 * 4))[0xA]; /* PS1-layout: entry of the table, byte +0xA */
        bob->probe_index = 0;
        bob->near_entry_index = 0;
        effect = (StgBobEff *)Pool_take_class60_actor();
        if (effect != NULL) {
            effect->f00 = 1;
            effect->f02 = 0x33;
            effect->f03 = 0xFD;
            effect->f2C = 0xC8;
            effect->f2E = 0xC8;
            effect->f30 = 0xC8;
            effect->f32 = 0x700;
            effect->f16 = 0x10;
            effect->f18 = 0x10;
            effect->f1A = 0x500;
            effect->f14 = 0;
            effect->fB = 0x3C;
            effect->fA = 0;
        }
        /* fallthrough */
    case 1:
        height_delta = bob->height_offset + Record_height_probe((u8 *)foe) - foe->pos.y;
        foe->accel_y = height_delta;
        Actor_move_by_heading((u8 *)foe, 0, (D_800BBCF8[bob->wave_index] * 0x100 >> 16) + height_delta, 0); /* matching form: a plain >> 8 of the table entry compiles to lhu, sll 16, sra 24; the original loads it with lh, sra 8 */
        if (bob->wave_index == 0x3F) {
            bob->flags |= 1;
        }
        bob->wave_index = ((u16)bob->wave_index + 1) & 0x3F;
        break;
    }
}

extern s16 D_800BBD38[];

/* The sub-record at 0x440 of the record as Stg_foe_step_hop_attack uses it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;      /* 0x00 (0x440) */
    u16 rand_bits;  /* 0x02 */
    s16 wave_index; /* 0x04 (0x444) */
    s16 f06;        /* 0x06 */
    s16 near_entry_bits; /* 0x08 (0x448) */
    u8 pad0A[2];
    u32 collide_result; /* 0x0C */
    u8 pad10[0x40];
    s16 height_offset; /* 0x50 (0x490) */
    u8 near_entry_index; /* 0x52 */
    u8 probe_index; /* 0x53 */
    s16 hop_wait;   /* 0x54 */
    u8 pad56[0x22];
    s16 cue_hold;   /* 0x78 */
    s16 cue_priority; /* 0x7A */
} StgHopSub;
PS1_LAYOUT(StgHopSub, 0x7C);

/* State switch on the sub-record at +0x440. 0 sets fAC = 0xD and f08 from byte +0xB of the
 * Stage_class_40_kind_table entry, and when f7A <= 0 and (f02 & 3) == 0 sets f7A and f78 and calls
 * Sound_queue_command_at(0x1E4). 1 waits for fA7 < 0, then fAC = 0xE, f04 = 0x10. 2 turns f56 toward the
 * player, bobs with D_800BBD38[f04] while f04 counts down, and on f04 < 0 sets fAC = 0xF, f54 =
 * 0x78, mask 0x400 in f00. 3 bobs with D_800BBCF8, f04 += 2 (mod 0x40) and counts f54 down while
 * (fC & 0xF00) == 0; once f54 < 0 or (fC & 0xF00) != 0 it sets fAC = 0x10, f08 from byte +0xA
 * and Sound_queue_command_at(0x1D4). 4 bobs down; on f04 < 0 sets mask 0x01 and clears mask 0x400 in f00. */
/* Turn toward the player and follow the hop curves. Start the landing
 * phase when the countdown expires or the collision flags are set. */
void Stg_foe_step_hop_attack(StgRec *foe) {
    StgHopSub *hop = (StgHopSub *)((u8 *)foe + 0x440); /* PS1-layout */
    s16 height_delta; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it uses it */

    switch (foe->state) {
    case 0:
        foe->anim_id = 0xD;
        foe->state++;
        hop->wave_index = 0;
        hop->flags |= 0x20;
        hop->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + foe->f02 * 4))[0xB]; /* PS1-layout: entry of the table, byte +0xB */
        hop->probe_index = 1;
        hop->near_entry_index = 0;
        if (hop->cue_priority <= 0 && (hop->rand_bits & 3) == 0) {
            hop->cue_priority = 1;
            hop->cue_hold = 0x3C;
            Sound_queue_command_at(0x1E4, &foe->pos);
        }
        break;
    case 1:
        if (foe->fA7 < 0) {
            foe->anim_id = 0xE;
            foe->state++;
            hop->wave_index = 0x10;
            hop->height_offset = -0x100;
            hop->near_entry_index = 1;
        }
        break;
    case 2:
        foe->f56 = (foe->f56 + Bearing_step_yaw((SVECTOR *)&foe->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, foe->f56, 0x100)) & 0xFFF;
        height_delta = foe->pos.y - (hop->height_offset + Record_height_probe((u8 *)foe));
        foe->accel_y = height_delta;
        Actor_move_by_heading((u8 *)foe, 0, D_800BBD38[hop->wave_index] * height_delta >> 12, 0);
        hop->wave_index -= 1;
        if (hop->wave_index < 0) {
            foe->anim_id = 0xF;
            foe->state++;
            hop->hop_wait = 0x78;
            hop->height_offset = 0xC0;
            hop->wave_index = 0;
            hop->f06 = 0;
            hop->near_entry_index = 1;
            Sound_queue_command_at(0x1D3, &foe->pos);
            hop->flags |= 0x400;
        }
        break;
    case 3:
        foe->f56 = (foe->f56 + Bearing_step_yaw((SVECTOR *)&foe->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, foe->f56, 8)) & 0xFFF;
        height_delta = ((PL_WORK *)Player_work)->f3AA + hop->height_offset - foe->pos.y; /* the Player_work cast is inline at each use, as in Stg_foe_step_spinning_rings (a PL_WORK *pl local grows the frame by 8 bytes) */
        foe->accel_y = height_delta;
        Actor_move_by_heading((u8 *)foe, foe->accel_x, (D_800BBCF8[hop->wave_index] * 0x400 >> 16) + height_delta, 0); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        if (foe->accel_x < 0x600) {
            foe->accel_x += 0x60;
        }
        hop->wave_index = (hop->wave_index + 2) & 0x3F;
        if (hop->f06 < 0x40) {
            hop->f06 += 4;
        }
        if ((hop->collide_result & 0xF00) == 0) {
            hop->hop_wait -= 1;
            if (hop->hop_wait >= 0) {
                break;
            }
        }
        foe->anim_id = 0x10;
        foe->state++;
        hop->wave_index = 0x10;
        hop->height_offset = -0x180;
        hop->near_entry_index = 0;
        hop->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + foe->f02 * 4))[0xA]; /* PS1-layout: entry of the table, byte +0xA */
        Sound_queue_command_at(0x1D4, &foe->pos);
        break;
    case 4:
        height_delta = foe->pos.y - (hop->height_offset + Record_height_probe((u8 *)foe));
        foe->accel_y = height_delta;
        Actor_move_by_heading((u8 *)foe, 0, D_800BBD38[hop->wave_index] * height_delta >> 12, 0);
        hop->wave_index -= 1;
        if (hop->wave_index < 0) {
            hop->flags = (hop->flags | 1) & 0xFBFF;
        }
        break;
    }
}

/* The record seen up to its fade block at 0x440 (PS1-layout: StgRec has only pad bytes there): the flags, the fade counter at 0x444, the halfword at 0x448,
 * the position/fixed-point pair at 0x478/0x480 that Math_round_fixed_to_s16 and Position_add_rotated_offset work on, and the bytes at 0x492. */
typedef struct {
    u8 pad0[0x440];
    u16 flags;      /* 0x440 */
    u8 pad442[2];
    s16 wave_index; /* 0x444 */
    u8 pad446[2];
    s16 near_entry_bits; /* 0x448 */
    u8 pad44A[0x2E];
    StgPos target_pos; /* 0x478 */
    StgPos32 target_fix; /* 0x480 */
    s16 height_offset; /* 0x490 */
    u8 near_entry_index; /* 0x492 */
    u8 probe_index; /* 0x493 */
} StgRecFade;
PS1_LAYOUT(StgRecFade, 0x494);
/* Array storage over StgRecFade's position and fixed-point coordinates. */
typedef struct {
    u8 pad0[0x478];
    StgPosArr pos;
    StgPos32Arr fix;
} StgRecFadeMotionArr;
PS1_LAYOUT(StgRecFadeMotionArr, 0x490);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgRecFadeMotionArr, pos) == 0x478, stgrecfademotionarr_pos);
STATIC_ASSERT(STG_OFF(StgRecFadeMotionArr, fix) == 0x480, stgrecfademotionarr_fix);
#endif

/* The same block addressed from 0x440, as the original's loops and its last arm do (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;      /* 0x00 (0x440) */
    u8 pad02[2];
    s16 wave_index; /* 0x04 (0x444) */
    u8 pad06[0x4A];
    s16 height_offset; /* 0x50 (0x490) */
} StgTail440B;
PS1_LAYOUT(StgTail440B, 0x52);

/* State switch with the sub-record at +0x440. 0 sets fAC = 0xD, f66 = Bearing_step_yaw(...) toward
 * the player, f64 and f66 = +-0x40 by its sign, and sub-record f490, f444, f448 and f493, then
 * Sound_queue_command_at(0x1DC). 1 spins f56 by f66, bobs, writes 16 halfword colours at +0x186 (stride
 * 8) from f04 & 0x1F, counts f04 down and on f04 < 0 goes to state 2 with f04 = 0xF. 2 counts
 * f444 down; at < 0 it sets f480 and fAC = 0, calls Math_round_fixed_to_s16 and Position_add_rotated_offset, copies
 * f478/f480 to pos/fix, aims f56 at the player, plays Sound_queue_command_at(0x20B) and falls into state
 * 3, which bobs, fades the colours by (0x10 - f04) & 0x1F, and on f04 < 0 sets mask 0x03 in the
 * sub-record f00. */
/* Spin out and fade the foe, then move it to the saved destination.
 * Turn it toward the player and restore the tint as it reappears. */
void Stg_foe_step_fade_reappear(StgRec *foe) {
    StgRecFade *fade = (StgRecFade *)foe; /* PS1-layout */
    StgTail440B *tint = (StgTail440B *)((u8 *)foe + 0x440); /* PS1-layout */
    s32 part_index;
    s16 value; /* narrow on purpose: the halfword arithmetic keeps the 0x8000 colour flag as li -0x8000 and the sign test as sll 16 */
    s16 height_delta; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it adds the table entry */
    u8 next_state; /* matching form: the state is read before the stores and written after them */

    switch (foe->state) {
    case 0:
        foe->state++;
        foe->anim_id = 0xD;
        foe->f66 = Bearing_step_yaw((SVECTOR *)&foe->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, foe->f56, 0x800);
        value = 0x40;
        if (foe->f66 < 0) {
            value = -0x40;
        }
        foe->f64 = value >> 2;
        foe->f66 = value;
        fade->height_offset = 0x60;
        fade->wave_index = 0x10;
        fade->flags |= 0x20;
        fade->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + foe->f02 * 4))[0xA]; /* stored before f493/f492/f440 on purpose: the original loads the table entry first */
        fade->probe_index = 2;
        fade->near_entry_index = 0;
        fade->flags &= 0xFFFD;
        Sound_queue_command_at(0x1DC, &foe->pos);
        break;
    case 1:
        foe->f56 = (foe->f56 + foe->f66) & 0xFFF;
        foe->f66 = foe->f66 + foe->f64;
        height_delta = fade->height_offset + Record_height_probe((u8 *)foe) - foe->pos.y;
        foe->accel_y = height_delta;
        Actor_move_by_heading((u8 *)foe, 0, (D_800BBCF8[fade->wave_index] * 0x100 >> 16) + height_delta, 0); /* matching form: a plain >> 8 of the table entry compiles to lhu, sll 16, sra 24; the original loads it with lh, sra 8 */
        for (part_index = 0; part_index < 0x10; part_index++) {
            value = tint->wave_index & 0x1F; /* 0..0x1F: the products below cannot overflow; they stand for << 5 and << 10 (a shift of the narrow s16 does not compile to the original's li -0x8000 / or) */
            *(u16 *)((u8 *)foe + 0x186 + part_index * 8) = value | (value * 0x20) | (value * 0x400) | 0x8000; /* PS1-layout */
        }
        foe->f0F |= 2;
        tint->wave_index -= 1;
        if (tint->wave_index < 0) {
            foe->state += 1;
            foe->f00 &= 0xFD;
            tint->wave_index = 0xF;
        }
        break;
    case 2:
        fade->wave_index -= 1;
        if (fade->wave_index >= 0) {
            break;
        }
        next_state = foe->state + 1;
        fade->wave_index = 0x10;
        fade->height_offset = -0x60;
        fade->target_fix.y = (s32)0xFF3F0000;
        fade->target_fix.z = 0x04000000;
        foe->anim_id = 0;
        fade->target_fix.x = 0;
        foe->f00 |= 2;
        foe->state = next_state;
        Math_round_fixed_to_s16(((StgRecFadeMotionArr *)fade)->fix.values, ((StgRecFadeMotionArr *)fade)->pos.values);
        Position_add_rotated_offset((s16 *)&fade->target_pos, (s32 *)&fade->target_fix, Bearing_between_svec((SVECTOR *)&fade->target_pos, (SVECTOR *)&((StgMove *)foe)->pos2) & 0xFFF, 0x3000, 0, 0);
        ((StgMove *)foe)->pos = fade->target_pos;
        ((StgMove *)foe)->fix = fade->target_fix;
        foe->f56 = Bearing_between_svec((SVECTOR *)&foe->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos) & 0xFFF;
        Sound_queue_command_at(0x20B, &foe->pos);
        /* fall through */
    case 3:
        height_delta = tint->height_offset + Record_height_probe((u8 *)foe) - foe->pos.y;
        foe->accel_y = height_delta;
        Actor_move_by_heading((u8 *)foe, 0, (D_800BBCF8[tint->wave_index] * 0x100 >> 16) + height_delta, 0); /* matching form, as in case 1 */
        for (part_index = 0; part_index < 0x10; part_index++) {
            value = (0x10 - tint->wave_index) & 0x1F;
            *(u16 *)((u8 *)foe + 0x186 + part_index * 8) = value | (value * 0x20) | (value * 0x400) | 0x8000; /* PS1-layout */
        }
        foe->f0F |= 2;
        tint->wave_index -= 1;
        if (tint->wave_index < 0) {
            tint->flags |= 3;
        }
        break;
    }
}

s32 Stg_foe_take_kind_30_effect(StgRec *rec, s32 index);
void Stg_draw_radial_bands(StgRec *record, s32 index);

/* The record's tail from the flags at 0x440 as this handler sees it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;      /* 0x00 (0x440) */
    u16 rand_bits;  /* 0x02 */
    s16 wave_index; /* 0x04 (0x444) */
    s16 f06;        /* 0x06 */
    s16 near_entry_bits; /* 0x08 (0x448) */
    u8 pad0A[0x2E];
    StgPos target_pos; /* 0x38 (0x478) */
    StgPos32 target_fix; /* 0x40 (0x480) */
    s16 height_offset; /* 0x50 (0x490) */
    u8 near_entry_index; /* 0x52 */
    u8 probe_index; /* 0x53 */
    u8 pad54[0x14];
    u32 f68;        /* 0x68, address of an object */
    u32 f6C;        /* 0x6C, address of an object */
    u8 pad70[2];
    u8 f72;         /* 0x72 */
    u8 f73;         /* 0x73 */
    u8 pad74[4];
    s16 cue_hold;   /* 0x78 */
    s16 cue_priority; /* 0x7A */
} StgTail440C;
PS1_LAYOUT(StgTail440C, 0x7C);
/* Array storage over StgTail440C's position and fixed-point coordinates. */
typedef struct {
    u8 pad0[0x38];
    StgPosArr pos;
    StgPos32Arr fix;
} StgTail440CMotionArr;
PS1_LAYOUT(StgTail440CMotionArr, 0x50);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgTail440CMotionArr, pos) == 0x38, stgtail440cmotionarr_pos);
STATIC_ASSERT(STG_OFF(StgTail440CMotionArr, fix) == 0x40, stgtail440cmotionarr_fix);
#endif


/* State switch with the sub-record at +0x440. 0 sets fAC = 6, f50 = 0x60, f08 from byte +0xA of
 * the Stage_class_40_kind_table entry, f72 = f73 = 0, plays Sound_queue_command_at(0x1D7), and when f7A <= 0 sets
 * f7A/f78 and plays 0x1E3. 1 aims f56 at the player and bobs (f04 += 2 mod 0x40); on fA7 < 0 it
 * sets fAC = 7, sets masks 0x80/0x100 of f00 by Stg_foe_take_kind_30_effect(rec, 0/1), f64 = +-2 by f02 & 1
 * and f0F mask 0x40; every pass of state 1 calls Stg_draw_radial_bands(rec, 0/1) and increments f72 and
 * f73. 2 spins f56, runs Stg_draw_radial_bands while the signed f72/f73 are nonzero (counting them
 * down); on fA7 < 0 sets byte +0xE of the objects at f68/f6C to 1 for the masks set, and f0F =
 * (f0F & 0xEF) | 0x80. 3 waits for f0F mask 0x10, then fAC = 8, f04 = 0x10, f50 = -0x180. 4 bobs
 * down with D_800BBD38; on f04 < 0 sets mask 0x01 in f00. */
void Stg_foe_step_spinning_rings(StgRec *record) {
    StgTail440C *work = (StgTail440C *)((u8 *)record + 0x440); /* PS1-layout */
    s16 height_delta; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it uses it */
    s32 yaw_step;

    switch (record->state) {
    case 0:
        record->anim_id = 6;
        record->state += 1;
        work->height_offset = 0x60;
        work->wave_index = 0;
        work->flags |= 0x20;
        work->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xA];
        work->probe_index = 0;
        work->near_entry_index = 0;
        work->f72 = 0;
        work->f73 = 0;
        Sound_queue_command_at(0x1D7, &record->pos);
        if (work->cue_priority <= 0) {
            work->cue_priority = 1;
            work->cue_hold = 0x3C;
            Sound_queue_command_at(0x1E3, &record->pos);
        }
        break;
    case 1:
        record->f56 = (record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, 0x80)) & 0xFFF;
        height_delta = ((PL_WORK *)Player_work)->f3AA + work->height_offset - record->pos.y;
        record->accel_y = height_delta;
        Actor_move_by_heading((u8 *)record, 0, (D_800BBCF8[work->wave_index] * 0x400 >> 16) + height_delta, 0); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        work->wave_index = (work->wave_index + 2) & 0x3F;
        if (record->fA7 < 0) {
            record->anim_id = 7;
            record->state += 1;
            work->flags &= 0xFE7F;
            if (Stg_foe_take_kind_30_effect(record, 0) != 0) {
                work->flags |= 0x80;
            }
            if (Stg_foe_take_kind_30_effect(record, 1) != 0) {
                work->flags |= 0x100;
            }
            if (work->flags & 0x180) {
                Sound_queue_command_at(0x1D8, &record->pos);
            }
            record->f66 = 0;
            yaw_step = -2;
            if (work->rand_bits & 1) {
                yaw_step = 2;
            }
            record->f64 = yaw_step;
            record->f0F |= 0x40;
        }
        Stg_draw_radial_bands(record, 0);
        Stg_draw_radial_bands(record, 1);
        work->f72 += 1;
        work->f73 += 1;
        break;
    case 2:
        record->f56 = (record->f56 + record->f66) & 0xFFF;
        record->f66 = record->f66 + record->f64;
        if ((s8)work->f72 != 0) {
            Stg_draw_radial_bands(record, 0);
            work->f72 -= 1;
        }
        if ((s8)work->f73 != 0) {
            Stg_draw_radial_bands(record, 1);
            work->f73 -= 1;
        }
        if (record->fA7 < 0) {
            if (work->flags & 0x80) {
                PS1_P(u8, work->f68)[0xE] = 1;
            }
            if (work->flags & 0x100) {
                PS1_P(u8, work->f6C)[0xE] = 1;
            }
            record->state += 1;
            record->f0F = (record->f0F & 0xEF) | 0x80;
        }
        break;
    case 3:
        /* NEEDED: Caching the two f0F reads changes 33 lines and shrinks 1056 to 1048 bytes. */
        if (record->f0F & 0x10) {
            record->f0F &= 0xEF;
            record->anim_id = 8;
            record->state += 1;
            work->wave_index = 0x10;
            work->height_offset = -0x180;
        }
        break;
    case 4:
        height_delta = record->pos.y - (work->height_offset + Record_height_probe((u8 *)record));
        record->accel_y = height_delta;
        Actor_move_by_heading((u8 *)record, 0, (D_800BBD38[work->wave_index] * height_delta) >> 12, 0);
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            work->flags |= 1;
        }
        break;
    }
}

/* State switch with the sub-record at +0x440. 0 sets fAC = 0, f04 = 0x10, f50 = -0x180, f08 from
 * byte +0xE of the Stage_class_40_kind_table entry. 1 bobs down with D_800BBD38; on f04 < 0 sets fAC = 0xD,
 * f66/f64 = +-0x40 toward the player, f53 = 2, f50 = 0x60, plays 0x1DC. 2 spins f56, bobs,
 * writes 16 halfword colours at +0x186 from f04 & 0x1F; on f04 < 0 sets f04 = 0x40, fix = (0,
 * 0xFFBF0000, 0x04000000), calls Math_round_fixed_to_s16 and plays 0x1DD. 3 calls Camera_set_shake_from_distance every
 * third f04, spawns a Pool_take_small_effect effect when f06 is even, and on f04 < 0 sets fAC = 0xB, f04
 * = 0x10, f50 = -0x100, aims f56 at the player, f66/f64 = +-0x80 and >> 3, plays 0x20A and
 * 0x1DE; state 4 is the rest of that branch (effects when (f06 & 3) == 0, spin, bob, fade
 * colours, then state++ with sound 0x1DF). 5 waits for f0F mask 0x10, then fAC = 0xC (plays
 * 0x1E8 when f7A <= 0). 6 sets mask 0x01 in f00 when fA7 < 0. */
void Stg_foe_step_spin_and_fade(StgRec *record) {
    StgTail440C *work = (StgTail440C *)((u8 *)record + 0x440); /* PS1-layout */
    StgFx *effect;
    s32 color_index;
    s16 step_value; /* matching form: halfwords for v and y; widening v shrinks the function from 1880 to 1872 bytes, widening y removes the halfword narrowing and shrinks it to 1864 */
    s16 height_delta;
    s32 next_state; /* matching form: the state is read before the stores and written after them */

    switch (record->state) {
    case 0:
        record->anim_id = 0;
        record->state += 1;
        work->wave_index = 0x10;
        work->height_offset = -0x180;
        work->flags |= 0x20;
        work->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xE];
        work->probe_index = 0;
        work->near_entry_index = 0;
        break;
    case 1:
        height_delta = record->pos.y - (work->height_offset + Record_height_probe((u8 *)record));
        record->accel_y = height_delta;
        Actor_move_by_heading((u8 *)record, 0, (D_800BBD38[work->wave_index] * height_delta) >> 12, 0);
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            record->anim_id = 0xD;
            record->state += 1;
            record->f66 = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, 0x800);
            step_value = 0x40;
            if (record->f66 < 0) {
                step_value = -0x40;
            }
            record->f64 = step_value >> 2;
            record->f66 = step_value;
            work->probe_index = 2;
            work->wave_index = 0x10;
            work->height_offset = 0x60;
            work->flags &= 0xFFFD;
            Sound_queue_command_at(0x1DC, &record->pos);
        }
        break;
    case 2:
        record->f56 = (record->f56 + record->f66) & 0xFFF;
        record->f66 = record->f66 + record->f64;
        height_delta = work->height_offset + Record_height_probe((u8 *)record) - record->pos.y;
        record->accel_y = height_delta;
        Actor_move_by_heading((u8 *)record, 0, (D_800BBCF8[work->wave_index] * 0x100 >> 16) + height_delta, 0); /* matching form, as in the commented sibling: a plain >> 8 of the table entry grows the function from 1880 to 1888 bytes */
        for (color_index = 0; color_index < 0x10; color_index++) {
            step_value = work->wave_index & 0x1F;
            *(u16 *)((u8 *)record + 0x186 + color_index * 8) = step_value | (step_value * 0x20) | (step_value * 0x400) | 0x8000; /* PS1-layout */ /* matching form: v * 0x20 and v * 0x400 in place of unsigned shifts; ((u32)v << 5) and ((u32)v << 10) change the code and shrink the function from 1880 to 1872 bytes */
        }
        record->f0F |= 2;
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            next_state = record->state + 1;
            record->f00 &= 0xFD;
            record->state = next_state;
            work->wave_index = 0x40;
            work->f06 = 0;
            ((StgMove *)record)->fix.y = (s32)0xFFBF0000;
            ((StgMove *)record)->fix.x = 0;
            ((StgMove *)record)->fix.z = 0x04000000;
            Math_round_fixed_to_s16(((StgMotionArr *)record)->fix.values, ((StgMotionArr *)record)->pos.values);
            Sound_queue_command_at(0x1DD, &record->pos);
        }
        break;
    case 3:
        if (work->wave_index % 3 == 0) {
            work->f06 += 1;
            Camera_set_shake_from_distance(work->f06, 0x800, 0xC00, (s16 *)((u8 *)record + 0x14)); /* PS1-layout: position at +0x14 */
        }
        if (!(work->f06 & 1)) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x1D;
                effect->f3 = 0x42;
                effect->f0C = 1;
                effect->f0D = 1;
                effect->f0E = 0;
                effect->pos = record->pos;
                effect->pos.x = (u16)(effect->pos.x - 0x80 + (rand() & 0xFF)); /* the u16 cast of the sum keeps -0x80 on the loaded halfword, not on the random byte */
                effect->pos.y = Record_height_probe((u8 *)record);
                effect->pos.z = (u16)(effect->pos.z - 0x80 + (rand() & 0xFF));
            }
        }
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            next_state = record->state + 1;
            record->anim_id = 0xB;
            record->f00 |= 2;
            record->state = next_state;
            work->wave_index = 0x10;
            work->height_offset = -0x100;
            record->f56 = Bearing_between_svec((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos) & 0xFFF;
            record->f0F |= 4;
            record->f66 = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, 0x800);
            step_value = 0x80;
            if (record->f66 < 0) {
                step_value = -0x80;
            }
            record->f66 = step_value;
            record->f64 = step_value >> 3;
            Sound_queue_command_at(0x20A, &record->pos);
            Sound_queue_command_at(0x1DE, &record->pos);
    case 4: /* case 3 continues into the case 4 body when its counter runs out (the label sits in the branch) */
            if (work->wave_index % 3 == 0) {
                work->f06 += 1;
                Camera_set_shake_from_distance(work->f06, 0x800, 0xC00, (s16 *)((u8 *)record + 0x14)); /* PS1-layout: position at +0x14 */
            }
            if (!(work->f06 & 3)) {
                effect = (StgFx *)Pool_take_small_effect();
                if (effect != NULL) {
                    effect->flag = 5;
                    effect->kind = 0x1D;
                    effect->f3 = 0x42;
                    effect->f0C = 1;
                    effect->f0D = 1;
                    effect->f0E = 0;
                    effect->pos = record->pos;
                    /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                    /* Retain & 0xFF: removing this mask gives 11 differing lines, size 1880 -> 1876 B. (formlint). */
                    effect->pos.x = (u16)(effect->pos.x - 0x80 + (rand() & 0xFF));
                    effect->pos.y = Record_height_probe((u8 *)record);
                    /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                    /* Retain & 0xFF: removing this mask gives 1 differing line. (formlint). */
                    effect->pos.z = (u16)(effect->pos.z - 0x80 + (rand() & 0xFF));
                }
            }
            record->f56 = (record->f56 + record->f66) & 0xFFF;
            record->f66 = record->f66 - record->f64;
            height_delta = work->height_offset + Record_height_probe((u8 *)record) - record->pos.y;
            record->accel_y = height_delta;
            Actor_move_by_heading((u8 *)record, 0, (D_800BBCF8[work->wave_index] * 0x100 >> 16) + height_delta, 0); /* matching form, as above */
            for (color_index = 0; color_index < 0x10; color_index++) {
                step_value = (0x10 - work->wave_index) & 0x1F;
                *(u16 *)((u8 *)record + 0x186 + color_index * 8) = step_value | (step_value * 0x20) | (step_value * 0x400) | 0x8000; /* PS1-layout */ /* matching form, as above */
            }
            work->wave_index -= 1;
            if (work->wave_index < 0) {
                record->state += 1;
                work->flags |= 2;
                record->f0F = (record->f0F | 8) & 0xEF;
                Sound_queue_command_at(0x1DF, &record->pos);
            }
        }
        break;
    case 5:
        if (record->f0F & 0x10) {
            record->f0F &= 0xEF;
            record->anim_id = 0xC;
            record->state += 1;
            if (work->cue_priority <= 0) {
                work->cue_priority = 1;
                work->cue_hold = 0x3C;
                Sound_queue_command_at(0x1E8, &record->pos);
            }
        }
        break;
    case 6:
        if (record->fA7 < 0) {
            work->flags |= 1;
        }
        break;
    }
}

s32 St1a_pos_in_octagon_inner(StgPos *);

/*
 * Per-frame step of a stage-1A object that drops onto the ground near a target point (`obj`, the StgRec the table handler gets;
 * `tail` is the 0x7C-byte block at +0x440 that this stage's objects keep their private state in). Steps (`obj->state`):
 *   0  set up: pick the point to fall towards (the player's record at Player_work_pos when St1a_pos_in_octagon_inner accepts it, else a point
 *      found with Math_round_fixed_to_s16/Position_add_rotated_offset), turn towards it, work out the per-frame step (obj->accel_x), play sound 0x1D5;
 *   1  move: step by Actor_move_by_heading with a growing speed (obj->accel_y) while the 0x444 counter runs down; each time obj->fA7 is
 *      negative, advance obj->anim_id up to 4; when the ground height (Record_height_probe) is less than the object's y, snap to it,
 *      spawn an effect record there (Pool_take_small_effect) and play sounds 0x1E0 and 0x1D6;
 *   2  landed: every fourth frame spawn an effect at a random offset around the object, until obj->fA7 goes negative;
 *   3  count the 0x444 counter down, then set bit 0 of tail->f00 (what the bit means is not known).
 * Not identified: what the object is; the effect kinds (5) and the sound ids are only known by number.
 */
void Stg_foe_step_drop_to_ground(StgRec *obj) {
    StgTail440C *tail = (StgTail440C *)((u8 *)obj + 0x440); /* PS1-layout */
    StgPos *obj_pos;
    StgFx *effect;
    /* Widening `ground_y`: s16 -> s32: formlint 12 differing lines, size 1204 -> 1196 B. */
    s16 ground_y;
    /* Widening `count`: s16 -> s32: formlint 8 differing lines. */
    s16 count;

    switch (obj->state) {
    case 0:
        obj->state += 1;
        obj->anim_id = 1;
        tail->height_offset = -0x60;
        tail->wave_index = 0x1E;
        tail->flags |= 0x20;
        tail->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * 4))[0xA];
        tail->probe_index = 0;
        tail->near_entry_index = 0;
        if (St1a_pos_in_octagon_inner((StgPos *)Player_work_pos) != 0) {
            tail->target_pos = *(StgPos *)Player_work_pos;
        } else {
            tail->target_fix.y = (s32)0xFF3F0000;
            tail->target_fix.x = 0;
            tail->target_fix.z = 0x04000000;
            Math_round_fixed_to_s16(((StgTail440CMotionArr *)tail)->fix.values, ((StgTail440CMotionArr *)tail)->pos.values);
            Position_add_rotated_offset((s16 *)&tail->target_pos, (s32 *)&tail->target_fix, Bearing_between_svec((SVECTOR *)&tail->target_pos, (SVECTOR *)Player_work_pos) & 0xFFF, (Math_horizontal_distance((s16 *)&tail->target_pos, Player_work_pos) - 0x100) * 0x10, 0, 0);
        }
        obj_pos = &obj->pos;
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)obj_pos, (SVECTOR *)&tail->target_pos, obj->f56, 0x800)) & 0xFFF;
        obj->accel_x = Math_horizontal_distance((s16 *)obj_pos, (s16 *)&tail->target_pos) / (tail->wave_index + 2);
        Sound_queue_command_at(0x1D5, obj_pos);
        break;
    case 1:
        /* the countdown is unsigned: both reads are lhu, and the second comes after the f4E store (different base, so no merge) */
        obj->accel_y = (0x10 - (u16)tail->wave_index) * 4;
        count = tail->wave_index - 1;
        tail->wave_index = count;
        Actor_move_by_heading((u8 *)obj, obj->accel_x * 0x10, obj->accel_y * 0x10, 0);
        if (obj->fA7 < 0) {
            /* fAC is a u8 step counter here (StgRec declares it s8): the byte is read and compared unsigned */
            if (*(u8 *)&obj->anim_id != 4) {
                *(u8 *)&obj->anim_id += 1;
                if (*(u8 *)&obj->anim_id == 4) {
                    tail->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * 4))[0xC];
                    tail->near_entry_index = 1;
                }
            }
        }
        ground_y = Record_height_probe((u8 *)obj);
        if (ground_y < obj->pos.y) {
            ((StgMove *)obj)->fix.y = (u32)(s32)ground_y << 16;
            obj->pos.y = ground_y;
            obj->anim_id = 5;
            obj->state += 1;
            tail->wave_index = 0;
            tail->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * 4))[0xA];
            tail->near_entry_index = 0;
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->kind = 0x80;
                effect->f3 = 6;
                effect->flag = 5;
                effect->f0F = 2;
                effect->pos = obj->pos;
                effect->pos.y = Record_height_probe((u8 *)obj);
                Sound_queue_command_at(0x1E0, &obj->pos);
                Sound_queue_command_at(0x1D6, &obj->pos);
            }
        }
        break;
    case 2:
        if (!(tail->wave_index & 3)) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x1D;
                effect->f3 = 0x41;
                effect->f0C = 1;
                effect->f0D = 2;
                effect->f0E = 0;
                effect->pos = obj->pos;
                /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                effect->pos.x = (u16)(effect->pos.x - 0x100 + (rand() & 0x1FF));
                effect->pos.y = Record_height_probe((u8 *)obj);
                /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                effect->pos.z = (u16)(effect->pos.z - 0x100 + (rand() & 0x1FF));
                Camera_set_shake_from_distance(0x1E, 0x800, 0xC00, (s16 *)((u8 *)effect + 0x38) /* PS1-layout: the position pair f38 */);
            }
        }
        tail->wave_index += 1;
        if (obj->fA7 < 0) {
            obj->state += 1;
            tail->wave_index = 0xA;
        }
        break;
    case 3:
        tail->wave_index -= 1;
        if (tail->wave_index < 0) {
            tail->flags |= 1;
        }
        break;
    }
}

/* State switch with the sub-record at +0x440. 0 sets fAC = 0, f50 = -0x180, f04 = 0, f06 = 0x10,
 * f08 from byte +0xD of the Stage_class_40_kind_table entry, f0C = 0, and plays 0x1E2 when f7A <= 0. 1 bobs
 * (f04 += 2 mod 0x40) and counts f06 down; at < 0 sets fAC = 9, f04 = 0x15, f06 = 7, plays
 * 0x1D9. 2 and 3 turn f56 toward the player (f66 ramps up to 0x80), run Stg_draw_radial_bands(rec, 0)
 * with f72 counters; 3 on f04 < 0 sets f0E mask 0x02 and mask 0x80 of f00 by Stg_foe_take_kind_30_effect(rec,
 * 0). 4 waits for f0C == 2. 5 to 7 repeat that for slot 1 (Stg_draw_radial_bands(rec, 1), f73, f0E mask
 * 0x01, mask 0x100 of f00, waits for f0C == 4, then fAC = 0, f0E mask 0x04). 8 counts f04 down;
 * on < 0 clears f0F mask 0x10 and sets mask 0x01 in f00. */
void Stg_foe_step_sequential_rings(StgRec *record) {
    StgTail440C *work = (StgTail440C *)((u8 *)record + 0x440); /* PS1-layout */
    s16 height_delta; /* matching form: a halfword; widening it removes the halfword narrowing and shrinks the function from 1472 to 1464 bytes */
    s16 frames_left; /* matching form: the decremented counter is tested from the register; t->f06 -= 1 reloads it */

    switch (record->state) {
    case 0:
        record->anim_id = 0;
        record->state += 1;
        work->height_offset = -0x180;
        work->wave_index = 0;
        work->f06 = 0x10;
        work->flags |= 0x20;
        work->near_entry_bits = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xD];
        work->probe_index = 0;
        work->near_entry_index = 0;
        record->f0C = 0;
        if (work->cue_priority <= 0) {
            work->cue_priority = 1;
            work->cue_hold = 0x3C;
            Sound_queue_command_at(0x1E2, &record->pos);
        }
        break;
    case 1:
        height_delta = ((PL_WORK *)Player_work)->f3AA + work->height_offset - record->pos.y;
        record->accel_y = height_delta;
        Actor_move_by_heading((u8 *)record, 0, (D_800BBCF8[work->wave_index] * 0x400 >> 16) + height_delta, 0); /* matching form: the direct >> 6 of the table entry grows the function from 1472 to 1476 bytes (see Stg_foe_step_spinning_rings) */
        work->wave_index = (work->wave_index + 2) & 0x3F;
        frames_left = work->f06 - 1;
        work->f06 = frames_left;
        if (frames_left < 0) {
            record->anim_id = 9;
            record->state += 1;
            work->wave_index = 0x15;
            work->f06 = 7;
            work->f72 = 0;
            work->f73 = 0;
            record->f66 = 0;
            Sound_queue_command_at(0x1D9, &record->pos);
        }
        break;
    case 2:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + Bearing_step_yaw(&record->f180[5], (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, record->f66)) & 0xFFF;
        if (work->f06 == 0) {
            Stg_draw_radial_bands(record, 0);
            work->f72 += 1;
            if (work->wave_index == 0) {
                record->state += 1;
                work->wave_index = 6;
                work->f72 += work->f72 & 1;
            } else {
                work->wave_index -= 1;
            }
        } else {
            work->f06 -= 1;
        }
        break;
    case 3:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + Bearing_step_yaw(&record->f180[5], (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, record->f66)) & 0xFFF;
        if ((s8)work->f72 < 0) {
            Stg_draw_radial_bands(record, 0);
            work->f72 -= 4;
        }
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            record->state += 1;
            record->f0E |= 2;
            work->flags &= 0xFF7F;
            if (Stg_foe_take_kind_30_effect(record, 0) != 0) {
                work->flags |= 0x80;
            }
            if (work->flags & 0x80) {
                Sound_queue_command_at(0x1D8, &record->pos);
            }
        }
        break;
    case 4:
        if (record->f0C == 2) {
            Sound_queue_command_at(0x1D9, &record->pos);
            record->state += 1;
            if (work->flags & 0x80) {
                PS1_P(u8, work->f68)[0xE] = 1;
            }
            work->wave_index = 0x15;
            record->f66 = 0;
        }
        break;
    case 5:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + Bearing_step_yaw(&record->f180[10], (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, record->f66)) & 0xFFF;
        Stg_draw_radial_bands(record, 1);
        work->f73 += 1;
        if (work->wave_index == 0) {
            record->anim_id = 0xA;
            record->state += 1;
            work->wave_index = 6;
            work->f73 += work->f73 & 1;
        } else {
            work->wave_index -= 1;
        }
        break;
    case 6:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + Bearing_step_yaw(&record->f180[10], (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, record->f66)) & 0xFFF;
        if ((s8)work->f73 < 0) {
            Stg_draw_radial_bands(record, 1);
            work->f73 -= 4;
        }
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            record->state += 1;
            record->f0E |= 1;
            work->flags &= 0xFEFF;
            if (Stg_foe_take_kind_30_effect(record, 1) != 0) {
                work->flags |= 0x100;
            }
            if (work->flags & 0x100) {
                Sound_queue_command_at(0x1D8, &record->pos);
            }
        }
        break;
    case 7:
        if (record->f0C == 4) {
            record->state += 1;
            if (work->flags & 0x100) {
                PS1_P(u8, work->f6C)[0xE] = 1;
            }
            record->anim_id = 0;
            record->f0E |= 4;
            work->wave_index = 8;
        }
        break;
    case 8:
        work->wave_index -= 1;
        if (work->wave_index < 0) {
            record->f0F &= 0xEF;
            work->flags |= 1;
        }
        break;
    }
}

typedef struct {
    u16 flags;       /* 0x00 (0x440) */
    u8 pad02[0x2];
    s16 wave_index;  /* 0x04 */
    u8 pad06[0x4A];
    u16 height_offset; /* 0x50 */
    u8 pad52[0x6];
    u32 effect0;     /* 0x58, address of an effect object */
    u32 effect1;     /* 0x5C, address of an effect object */
    u32 effect2;     /* 0x60, address of an effect object */
    u32 effect3;     /* 0x64, address of an effect object */
    u32 f68;         /* 0x68, address of an effect object */
    u32 f6C;         /* 0x6C, address of an effect object */
} StgHalSub;
PS1_LAYOUT(StgHalSub, 0x70);

/* The effect record Pool_take_class60_actor returns, as St1a_bob_one_cycle_then_set_flag_58 fills it (PS1-layout: offsets in the comments). */
typedef struct {
    u8 kind;         /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 f2;           /* 0x02 */
    u8 f3;           /* 0x03 */
    u8 pad4[0x6];
    u8 fA;           /* 0x0A */
    u8 fB;           /* 0x0B */
    u8 pad0C[0x8];
    StgPos pos;      /* 0x14 */
    u8 pad1C[0x10];
    s16 f2C;         /* 0x2C */
    s16 f2E;         /* 0x2E */
    s16 f30;         /* 0x30 */
    s16 f32;         /* 0x32 */
} StgHalFx;
PS1_LAYOUT(StgHalFx, 0x34);

/* State 0 sets up the sub-record at +0x440 (offset f50 = -0x60, step f04 = 0, mask 0x20, f08 from byte +0xA of the record's
 * Stage_class_40_kind_table entry), spawns one effect (Pool_take_class60_actor) and queues fade direction 0x10 (Sound_request_mix_fade: queued only when no fade
 * is pending; 0x10 lowers sequence volume). Every frame it moves to the ground height plus f50 and sine entry f04 of 64
 * (Actor_move_by_heading). At entry 0x3F it marks the f68 / f6C children (masks
 * 0x80 / 0x100), releases itself (Pool_defer_class40_free) and its four effects f58..f64 (Pool_defer_class60_free) and sets scene flag 0x58. */
void St1a_bob_one_cycle_then_set_flag_58(StgRec *record) {
    StgHalSub *actor = (StgHalSub *)((u8 *)record + 0x440); /* PS1-layout */
    StgHalFx *effect;
    s16 height; /* s16 (asm): the sum is built by addu/subu at 0x8011BB84/88, stored with sh 0x4E at 0x8011BB8C, then narrowed by the pair
                 * sll 16 (0x8011BB94) / sra 16 (0x8011BBA8) before the addu into Actor_move_by_heading's a2 (0x8011BBB4); as s32: 14 lines, 516 B */
    s32 ground;

    switch (record->state) {
    case 0:
        record->state = record->state + 1;
        *(s16 *)((u8 *)record + 0x490) = -0x60; /* PS1-layout */
        record->anim_id = 0;
        actor->wave_index = 0;
        record->f440 |= 0x20;
        *(s16 *)((u8 *)record + 0x448) = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xA]; /* PS1-layout: entry of the table, byte +0xA */
        *((u8 *)record + 0x493) = 0; /* PS1-layout */
        *((u8 *)record + 0x492) = 0; /* PS1-layout */
        effect = (StgHalFx *)Pool_take_class60_actor();
        if (effect != 0) {
            effect->kind = 1;
            effect->f2 = 0x33;
            effect->f3 = 0xFD;
            effect->pos.x = 0xC8;
            effect->pos.y = 0xC8;
            effect->pos.z = 0xC8;
            effect->pos.w = 0x700;
            effect->f2E = 0x10;
            effect->f30 = 0x10;
            effect->f32 = 0x500;
            effect->f2C = 0;
            effect->fB = 0x3C;
            effect->fA = 0;
        }
        Sound_request_mix_fade(0x10);
        /* fallthrough */
    case 1:
        ground = Record_height_probe((u8 *)record);
        height = (u32)actor->height_offset + (u32)ground - (u32)(s32)((StgMove *)record)->pos.y;
        record->accel_y = height;
        Actor_move_by_heading((u8 *)record, 0, (D_800BBCF8[actor->wave_index] * 0x100 >> 16) + height, 0); /* the sine entry scaled by 0x100 / 0x10000, as in Stg_foe_step_idle_bob */
        if (actor->wave_index == 0x3F) {
            if (actor->flags & 0x80) {
                PS1_P(u8, actor->f68)[0xE] = 1;
            }
            if (actor->flags & 0x100) {
                PS1_P(u8, actor->f6C)[0xE] = 1;
            }
            actor->flags &= 0xFE7F;
            Pool_defer_class40_free((u8 *)record);
            Pool_defer_class60_free(PS1_P(u8, actor->effect0));
            Pool_defer_class60_free(PS1_P(u8, actor->effect1));
            Pool_defer_class60_free(PS1_P(u8, actor->effect2));
            Pool_defer_class60_free(PS1_P(u8, actor->effect3));
            Sce_flag_set(0x58);
        }
        actor->wave_index = (actor->wave_index + 1) & 0x3F;
    }
}

/* Spawns one kind 0x13 actor (f02) from the Pool_take_class40_actor pool: f00 = f0F = 1, f04 = 2, the fixed-point position (0, -0xC1, 0x8FC)
 * (f1C/f20/f24; -0xC1 is up), f56 0 and bit 5 of f06, then rounds the position to pos (Math_round_fixed_to_s16). Returns 0, or 1 when the
 * pool had no free slot. Called once from st1a main_gate_scenes.c. */
s32 MainGate_spawn_kind_13_actor(void) {
    StgRec *actor;

    actor = (StgRec *)Pool_take_class40_actor();
    if (actor != NULL) {
        actor->f00 = 1;
        actor->f02 = 0x13;
        actor->f03 = 0;
        actor->f04 = 2;
        actor->f0F = 1;
        actor->f1C = 0;
        actor->f20 = 0xFF3F0000;
        actor->f24 = 0x08FC0000;
        actor->f56 = 0;
        Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
        actor->f06 |= 0x20;
        return 0;
    }
    return 1;
}

/* The effect slot Pool_take_class60_actor hands out, as this function fills it (PS1-layout: offsets in the comments). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01;
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 f04;         /* 0x04 */
    u8 pad05[7];
    u8 fC;          /* 0x0C */
    u8 fD;          /* 0x0D */
    u8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
} StgEffSlot;
/* The record seen up to its slot table (PS1-layout: StgRec has only pad bytes there): the table of 0x10C-byte entries at 0x4A0. */
typedef struct {
    u8 pad0[0x4A0];
    u32 entry_table; /* 0x4A0 */
} StgRecSlots;
PS1_LAYOUT(StgRecSlots, 0x4A4);
/* The block from 0x440 (PS1-layout: offsets from 0x440 in the comments): the effect pointers of the entries, one word each, from 0x68 (0x4A8). */
typedef struct {
    u8 pad0[0x68];
    u32 eff[14];    /* 0x68, up to the sub-record at 0x4E0 */
} StgRecEffs;

/* Stores the Pool_take_class60_actor() slot's PS1 address in the sub-record's eff[index] (even when it is
 * NULL). When non-NULL it sets byte 0 = 1, f02 = 0x30, f04 = f03 = 0, fC = byte +1 of entry index
 * (stride 0x10C) of the f4A0 table, fD = index, fE = fF = 0 and returns 1; otherwise returns 0. */
s32 Stg_foe_take_kind_30_effect(StgRec *rec, s32 index) {
    StgRecEffs *slot = (StgRecEffs *)((u8 *)rec + 0x440); /* PS1-layout */
    u8 *eff;

    eff = Pool_take_class60_actor();
    slot->eff[index] = PS1_A(eff);
    if (eff != NULL) {
        *eff = 1;
        PS1_P(StgEffSlot, slot->eff[index])->f02 = 0x30;
        PS1_P(StgEffSlot, slot->eff[index])->f04 = 0;
        PS1_P(StgEffSlot, slot->eff[index])->f03 = 0;
        PS1_P(StgEffSlot, slot->eff[index])->fC = PS1_P(u8, ((StgRecSlots *)rec)->entry_table)[index * 0x10C + 1];
        PS1_P(StgEffSlot, slot->eff[index])->fD = index;
        PS1_P(StgEffSlot, slot->eff[index])->fE = 0;
        PS1_P(StgEffSlot, slot->eff[index])->fF = 0;
        return 1;
    }
    return 0;
}

/* PS1-layout: the 24 radial-emission bands, eight bytes each. */
typedef struct { s16 start, radius, angle, height; } StgRingBand;
PS1_LAYOUT(StgRingBand, 8);
extern StgRingBand St1a_radial_band_params[];
/* The block from 0x440 as the band drawer reads it (PS1-layout: offsets from 0x440 in the comments): the address of the table of
 * 0x10C-byte entries (0x4A0, StgRecSlots.f4A0) and the two signed band ages (0x4B2, 0x4B3: StgTail440C.f72 and f73, which
 * Stg_foe_step_sequential_rings counts and reads signed). */
typedef struct {
    u8 pad00[0x60];
    u32 slots;      /* 0x60 (0x4A0), address of the entry table */
    u8 pad64[0xE];
    s8 age[2];      /* 0x72 (0x4B2), one per entry */
} StgRingTail;
PS1_LAYOUT(StgRingTail, 0x74);
/* One 0x10C-byte entry of that table as far as the band drawer reads it: its position, at the record head's own offset.
 * The entries are class-0x60 pool records: Stg_foe_init_combat_actor stores the kind-0x34 part it takes third at 0x4A0. The
 * part's own steps read the same position as StgRec.pos (Stg_step_owner_driven_part and Stg_step_part_drop_and_rise,
 * boss_and_shots.c). */
typedef struct {
    u8 pad00[0x14];
    StgPos pos;     /* 0x14 */
    u8 pad1C[0xF0];
} StgRingSlot;
PS1_LAYOUT(StgRingSlot, 0x10C);
u32 *Effect_take_sprite_primitive(void);
/* Draws the ring of one entry (`index` 0 or 1) of the record's entry table: for each of the 24 bands whose 16-frame window
 * holds the entry's age, takes a sprite packet (Effect_take_sprite_primitive, never checked for NULL) and places it around
 * the entry's position at the band's angle, with radius and height shrinking and the grey level rising (to 128) over the
 * window. Reads the age and the entry table again after each call.
 * Index contract: `index` is 0 or 1, nothing else. The function has eight call sites, all in this file, each with a constant:
 * Stg_foe_step_spinning_rings passes 0, 1, 0, 1 (`jal` at 0x8011A6B8, 0x8011A6C4, 0x8011A71C, 0x8011A744) and
 * Stg_foe_step_sequential_rings passes 0, 0, 1, 1 (0x8011B69C, 0x8011B74C, 0x8011B874, 0x8011B928); no table holds its
 * address. So `age[slot]` is always one of the two age bytes (0x4B2, 0x4B3; other fields follow from 0x4B4). */
void Stg_draw_radial_bands(StgRec *record, s32 index) {
    /* ASM 0x8011C03C/0x8011C044 masks the counter to a byte (`andi 0xFF` before the compare and the table index). */
    u8 band;
    StgRingTail *work = (StgRingTail *)((u8 *)record + 0x440); /* PS1-layout */
    u32 *packet;
    /* The slot's age for the window test, then the time since the band's start ([M14]: the original keeps one halfword). */
    s16 age;
    s16 angle;
    s16 height;
    s16 radius;
    /* Byte colours: the asm masks each with `andi 0xFF` when it builds the word (0x8011BF88, 0x8011BFD4, 0x8011BFE4).
     * Word locals (formlint): red 19, green 13, blue 3 differing lines, 676 against 680 B. */
    u8 red, green, blue;
    StgPos position;
    s32 offset;
    /* 0 or 1 (the index contract above); the asm masks the argument (`andi 0xFF`, 0x8011BDEC). Without the cast: 1 differing line. */
    u32 slot = (u8)index;

    for (band = 0; band < 24; band++) {
        age = work->age[slot];
        if (St1a_radial_band_params[band].start < age && age < St1a_radial_band_params[band].start + 16) {
            PC_HOOK(key_part, band + slot * 24);
            packet = Effect_take_sprite_primitive();
            age = work->age[slot] - St1a_radial_band_params[band].start;
            angle = (St1a_radial_band_params[band].angle + age * 24) & 0xFFF;
            height = St1a_radial_band_params[band].height - age * (St1a_radial_band_params[band].height / 16);
            radius = St1a_radial_band_params[band].radius - age * (St1a_radial_band_params[band].radius / 16);
            if (age < 16) {
                red = (age + 1) * 8;
                green = red;
                blue = red;
            } else {
                red = 128;
                green = 128;
                blue = 128;
            }
            offset = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
            position.x = PS1_P(StgRingSlot, work->slots)[slot].pos.x + offset;
            offset = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
            position.z = PS1_P(StgRingSlot, work->slots)[slot].pos.z + offset;
            position.y = PS1_P(StgRingSlot, work->slots)[slot].pos.y + height;
            packet[1] = 0x2E000000 | ((u32)blue << 16) | ((u32)green << 8) | red;
            packet[2] = ((u32)(s32)position.y << 16) + (u32)(s32)position.x;
            packet[4] = (s32)position.z;
            packet[3] = 0x3D482040;
            packet[5] = 0x002E205F;
            packet[7] = 0x3F40;
            packet[9] = 0x3F5F;
            packet[6] = age + 8;
            packet[8] = 0;
        }
    }
}

extern u8 St1a_next_state_weights_a[];
extern u8 St1a_next_state_weights_b_alt[];
extern u8 St1a_next_state_weights_b[];
extern u8 St1a_next_state_live_weights[];
extern u8 St1a_next_state_codes[];

/* Alternates weight banks by flag/life, chooses the next state, and tracks repeats.
 * The filtered weightSum bounds the roll, but selection deliberately uses the original weights. */
s32 St1a_choose_next_state(StgRec *rec) {
    St1aChoice *choice = (St1aChoice *)((u8 *)rec + 0x440); /* PS1-layout */
    u8 *weights;
    /* NEEDED: the asm sign-extends both sums with sll/sra 16 (formlint, as s32: weightSum 30 differing lines,
     * 480 -> 476 B; prefixWeight 35 lines, 480 -> 468 B). */
    s16 weightSum;
    s16 prefixWeight;
    /* NEEDED: the asm sign-extends the loop counter with sll/sra 16 at every use (as s32: 74 lines, 480 -> 424 B) */
    s16 weightIndex;

    if (!(choice->flags & 0x40)) {
        choice->flags |= 0x40;
        weights = St1a_next_state_weights_a;
    } else {
        /* the flag clear stands in each arm, as the original's code shows: cc1 forms the default bank's address
         * after the compare only when the two arms end alike (one shared clear after the choice: 27 differing lines) */
        if (rec->f6E >= (rec->fB0 >> 1)) {
            weights = St1a_next_state_weights_b_alt;
            choice->flags &= ~0x40;
        } else {
            weights = St1a_next_state_weights_b;
            choice->flags &= ~0x40;
        }
    }
    weightSum = 0;
    for (weightIndex = 0; weightIndex < 5; weightIndex++) {
        /* NEEDED: the asm loads choice->previous again in every pass (cached in a local: 38 differing lines) */
        if (choice->previous == St1a_next_state_codes[weightIndex] && choice->repeats >= 2) {
            St1a_next_state_live_weights[weightIndex] = 0;
        } else {
            weightSum += weights[weightIndex];
            St1a_next_state_live_weights[weightIndex] = weights[weightIndex];
        }
    }
    prefixWeight = 0;
    for (weightIndex = 0; weightIndex < 5; weightIndex++) {
        prefixWeight += weights[weightIndex];
        if ((s32)choice->random % weightSum < prefixWeight) { /* PS1-layout: random halfword */
            break;
        }
    }
    rec->f09 = St1a_next_state_codes[weightIndex];
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    /* NEEDED: the asm loads rec->f09 back three times (cached in a local: 8 differing lines, 480 -> 472 B) */
    if (rec->f09 == 5) {
        choice->movement = 1; /* PS1-layout: movement flag */
    }
    if (choice->previous == rec->f09) {
        choice->repeats++;
    } else {
        choice->repeats = 0;
    }
    choice->previous = rec->f09;
    return 1;
}

/* Applies the hit word at +0x458 (low 24 bits: damage) to life f6E when a hit class bit is set, with one-shot sounds when life
 * drops below 7/10, 5/10 and 2/10 of fB0, counts the damage in fA up to the Stage_class_40_kind_table entry's byte +9, sets the 16 vector pad
 * halfwords from 0x180 to 0x7FFF (the per-tick update resets them to 0x4210) and mask 0x02 of f0F. Called by the foe's
 * per-tick update when mask 0x04 of the +0x440 block is set. Returns 1. */
s32 St1a_foe_apply_hit_damage(StgRec *rec) {
    StgHitSub *hit;
    u32 hit_word;
    u32 damage;
    s32 under_threshold;
    s32 remaining;
    u32 pad_address; /* the loop's cursor is a PS1 address: it ends 8 bytes before the record */

    hit_word = *(u32 *)((u8 *)rec + 0x458); /* PS1-layout */
    damage = hit_word & 0x00FFFFFF; /* the low 24 bits are the damage; written 0x00FFFFFF so the PC lint does not take it for an OT-link mask */
    hit = (StgHitSub *)((u8 *)rec + 0x440); /* PS1-layout */
    if (damage != 0) {
        if (hit_word & 0x38000000) {
            /* f6E is read twice (once for fB2, once for the subtraction), as the original does; a shared load does not match */
            rec->fB2 = rec->f6E;
            rec->f6E = rec->f6E - damage;
            if (rec->f6E <= 0) {
                if (Player_disable_hits_if_alive() != 0) {
                    hit->flags &= 0xFFF3;
                    rec->fB2 = 0;
                    rec->f6E = 0;
                    damage = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[9]; /* PS1-layout: entry of the table, byte +9 */
                } else {
                    rec->f6E = 1;
                }
            }
            under_threshold = hit->cue_priority;
            if (hit->cue_priority < 0) {
                if (rec->f6E < *PS1_P(s32, hit->threshold_cursor)) {
                    hit->cue_priority = 0;
                    hit->cue_hold = 0x3C;
                    hit->threshold_cursor += 4;
                    Sound_queue_command_at(0x1E1, &rec->pos);
                }
                under_threshold = hit->cue_priority < 3;
            } else {
                under_threshold = under_threshold < 3;
            }
            if (under_threshold != 0) {
                if (rec->f6E < (rec->fB0 / 10) * 7 && !(hit->flags & 0x800)) {
                    hit->cue_priority = 3;
                    hit->cue_hold = 0x3C;
                    hit->flags |= 0x800;
                    Sound_queue_command_at(0x1E5, &rec->pos);
                } else if (rec->f6E < (rec->fB0 / 10) * 5 && !(hit->flags & 0x1000)) {
                    hit->cue_priority = 3;
                    hit->cue_hold = 0x3C;
                    hit->flags |= 0x1000;
                    Sound_queue_command_at(0x1E6, &rec->pos);
                } else if (rec->f6E < (rec->fB0 / 10) * 2 && !(hit->flags & 0x2000)) {
                    hit->cue_priority = 3;
                    hit->cue_hold = 0x3C;
                    hit->flags |= 0x2000;
                    Sound_queue_command_at(0x1E7, &rec->pos);
                }
            }
            /* NEEDED (formlint): caching fA changes 7 lines, 868 -> 872 B. */
            if (hit->flags & 8) {
                hit->flinch_damage = hit->flinch_damage + damage;
                /* NEEDED (formlint): signed fA comparison; dropping its cast changes 5 lines. */
                if ((hit->hit_word & 0x20000000) || (s16)hit->flinch_damage >= (s32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[9]) { /* PS1-layout */
                    Sound_queue_command_at(0xA2, &rec->pos);
                    hit->flinch_damage = 0;
                }
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
            }
            {
                /* Pad fill value: const changes 6 lines (score 95); the asm holds it ahead of the loop. */
                s32 pad_fill = 0x7FFF;
                remaining = 0xF;
                pad_address = PS1_A(rec) + 0x78;
                do {
                    *PS1_P(s16, pad_address + 0x186) = pad_fill; /* PS1-layout */
                    remaining -= 1;
                    pad_address -= 8;
                } while (remaining >= 0);
            }
            rec->f0F |= 2;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* Calls the function at St1a_kind_16_actor_states[f08] with the record, then Shadow_queue_actor(rec, 0x100, 0x200,
 * 0). */
void MainGate_step_kind_16_actor(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    PS1_FN(StgFn, St1a_kind_16_actor_states[record->f08])(record);
    Shadow_queue_actor((u8 *)record, 0x100, 0x200, 0);
}

void Memory_range_zero(void *, void *);
typedef struct ActAnimColor ActAnimColor; /* defined in src/main/actor_anim.c; only passed by pointer here */
void Actor_reset_24_joint_scales(ActAnimColor *);

/* The tail of this record from 0x440 (PS1-layout view over the record from its base, like StgMove): the 0x440 sub-record, the flag
 * word at 0x51C and the colour row word at 0x520 (both read by the boss_and_shots handlers). */
typedef struct {
    u8 pad0[0x440];
    StgSub440 sub; /* 0x440 */
    u32 flags;     /* 0x51C */
    u32 row;       /* 0x520 */
} St1aRecTail;
PS1_LAYOUT(St1aRecTail, 0x524);

/* Init of a stage record: f00 mask 0x42, Table_lookup_entry_stage, Actor_reset_24_joint_scales, zeroes 0x440..0x520 (Memory_range_zero); then scale/colour,
 * flags 0, row 1 when Game_stage_mode >= 2 (else 0), pos, fix and their copies, f08 = 1, clears f44..f4A, f54..f58, f64/f66, f78,
 * f10, f09. Last it posts an animation request (0, 0) in the sub-record and serves it at once (Actor_anim_select_yaw_pose). Mode 0 of St1a_kind_16_actor_states (MainGate_step_kind_16_actor). */
void MainGate_kind_16_mode_0_init(StgRec *record) {
    StgSub440 *sub = &((St1aRecTail *)record)->sub;

    record->f00 |= 0x42;
    Table_lookup_entry_stage((u8 *)record, NULL);
    Actor_reset_24_joint_scales((ActAnimColor *)record);
    Memory_range_zero(sub, &((St1aRecTail *)record)->row);
    record->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(record, 0x200, 0x4210);
    ((St1aRecTail *)record)->flags = 0;
    if (Game_stage_mode[0] >= 2) {
        ((St1aRecTail *)record)->row = 1;
    } else {
        ((St1aRecTail *)record)->row = 0;
    }
    ((StgMove *)record)->pos.y = -0x33;
    ((StgMove *)record)->pos.x = 0;
    ((StgMove *)record)->pos.z = 0x400;
    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix.y = 0xFFCD0000;
    ((StgMove *)record)->fix.x = 0;
    ((StgMove *)record)->fix.z = 0x04000000;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    record->f08 = 1;
    record->rot_x = 0;
    record->rot_z = 0;
    STG_SET_HALF_PAIR(record->f64, record->f66, 0, 0);
    STG_SET_HALF_PAIR(record->vel_x, record->vel_y, 0, 0);
    STG_SET_HALF_PAIR(record->vel_z, record->f4A, 0, 0);
    record->f56 = 0;
    record->f78 = 0;
    record->f10 = 0;
    record->f09 = 0;
    sub->anim_request = 1;
    sub->anim_id = 0;
    sub->anim_entry = 0;
    if (sub->anim_request > 0) {
        sub->anim_request = 0;
        Actor_anim_select_yaw_pose((u8 *)record, (s8)sub->anim_id, (s8)sub->anim_entry); /* NEEDED: lb of the u8 fields; without either cast 1 line differs */
    } else if (sub->anim_request == 0) {
        Actor_anim_tick_b(record);
    }
}

void MainGate_queue_kind_16_joint_near_objects(StgRec *, s32);
void Stg_boss_apply_hit_damage(StgRec *);
extern u32 St1a_boss_combat_phases[];

/* Per-frame step of a stage record (rec): keeps the second copies of its position and fixed-point position (pos2, fix2) current, runs the
 * mode handler St1a_boss_combat_phases[f09], then serves the animation request in the 0x440 sub-record (sub): a positive request count (f98) is cleared and
 * starts the animation whose two signed bytes (f9A, f9B) it holds (Actor_anim_select_yaw_pose); a zero count calls Actor_anim_tick_b, a negative one does nothing.
 * Last the halfword at +0x9C of the sub-record goes to MainGate_queue_kind_16_joint_near_objects. Mode 1 of St1a_kind_16_actor_states (MainGate_step_kind_16_actor). */
void MainGate_kind_16_mode_1_step(StgRec *rec) {
    StgSub440 *sub; /* the 0x440 sub-record, taken after the handler call */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    Stg_boss_apply_hit_damage(rec);
    PS1_FN(StgFn, St1a_boss_combat_phases[rec->f09])(rec);
    sub = (StgSub440 *)((u8 *)rec + 0x440); /* PS1-layout */
    if (sub->anim_request > 0) {
        sub->anim_request = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, *(s8 *)&sub->anim_id, *(s8 *)&sub->anim_entry);
    } else if (sub->anim_request == 0) {
        Actor_anim_tick_b(rec);
    }
    MainGate_queue_kind_16_joint_near_objects(rec, sub->color_index);
}
