#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "ovl/st1d_decls.h"

/* Shows the introductory message once at the street's Z threshold.
 * Waits on the street's clear flag and the message engine before
 * showing message 3 and finishing. */
void Subcity_step_street_messages(StgFx *ctl) {
    switch (((StgRec *)ctl)->f09) {
    case 0:
        if (Sce_flag_test(0x64U) == 0) {
            ((StgRec *)ctl)->f09 = 1U;
            return;
        }
        if (Sce_flag_test(Subcity_street_message_flags[D_800C1B61[0]]) == 0) {
            ((StgRec *)ctl)->f09 = 3U;
            return;
        }
        ((StgRec *)ctl)->f08 = 1;
        return;
    case 1:
        if (D_800B51C8[0] < St1d_street_message_entry_z_thresholds[D_800C1B61[0]]) {
            Moji_start_stage_message(4, 1);
            Sce_flag_set(0x64U);
            ((StgRec *)ctl)->f09 = (((StgRec *)ctl)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (D_80098A58 & 0x800000) {
            return;
        }
        ((StgRec *)ctl)->f09 = (((StgRec *)ctl)->f09 + 1);
        return;
    case 3:
        if (Sce_flag_test(Subcity_street_message_flags[D_800C1B61[0]]) != 0) {
            ((StgRec *)ctl)->f09 = (((StgRec *)ctl)->f09 + 1);
            return;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            Moji_start_stage_message(4, 3);
            ((StgRec *)ctl)->f09 = (((StgRec *)ctl)->f09 + 1);
            return;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)ctl)->f08 = 1;
            return;
        }
        break;
    }
}

/* Step handler (a state machine on the byte f09 of the record, f08 = 1 ends it) of a stage object that waits on scene flags
 * and the pad/button word D_80098A58, with the table Subcity_street_message_flags picking a flag by the byte D_800C1B61[0]. State 0: while that
 * flag (Sce_flag_test) is clear go to state 1, else finish. State 1: wait for the flag to be set. State 2: wait until bit
 * 0x08000000 of D_80098A58 clears. State 3: count how many of the three flags in Subcity_key_count_flags are set, call Moji_start_stage_message with
 * 4 and that count + 3, and when all three are set set scene flag 0x2B (Sce_flag_set) and call Game_advance_pending_chapter; then state 4:
 * wait until bit 0x800000 of D_80098A58 clears and finish. What the flags and the object stand for has not been read, so the
 * function keeps its func_ name. */
void Subcity_step_key_count(StgFx *fx) {
    s8 i; /* the scene flag being tested in state 3; stays a signed byte: the asm truncates the incremented counter with sll 24 / sra 24 (0x80112E44-48), and widening it to s32 changes 33 differing lines and the size, 404 -> 384 B (formlint) */
    s32 found; /* how many of the three flags are set */

    switch (((StgRec *)fx)->f09) {
    case 0:
        if (Sce_flag_test(Subcity_street_message_flags[D_800C1B61[0]]) == 0) {
            ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
            return;
        }
        ((StgRec *)fx)->f08 = 1;
        return;
    case 1:
        if (Sce_flag_test(Subcity_street_message_flags[D_800C1B61[0]]) != 0) {
            ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
            return;
        }
        break;
    case 3:
        i = 0;
        found = 0;
        for (; i < 3; i++) {
            if (Sce_flag_test(Subcity_key_count_flags[i]) != 0) {
                found++;
            }
        }
        Moji_start_stage_message(4, found + 3);
        if (found == 3) {
            Sce_flag_set(0x2B);
            Game_advance_pending_chapter();
        }
        ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
        return;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)fx)->f08 = 1;
            return;
        }
        break;
    }
}

/* Fades the sequence tracks once the entry's street-clear flag sets.
 * Finishes after the fade request word clears. */
void Subcity_step_street_sequence_fade(StgFx *ctl) {
    if (((StgRec *)ctl)->f09 == 0) {
        if (Sce_flag_test(Subcity_fade_trigger_flags[*(s8 *)&D_800C1B61]) != 0) {
            Sound_request_mix_fade(0x10);
            ((StgRec *)ctl)->f09 = (((StgRec *)ctl)->f09 + 1);
        }
    } else if (D_80098788 == 0) {
        ((StgRec *)ctl)->f08 = 1;
    }
}

/* Walks i from 0x1F down to 0 calling Pool_take_classE0_object_at(i) until it returns a record; sets that record's flag = 1 and kind = 0 and stops. Then calls Pool_defer_classC0_free(rec). */
void Stg_take_top_classE0_slot_and_free(ObjHdr *rec) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = Pool_take_classE0_object_at(i);
        if (p != NULL) {
            ((ObjHdr *)p)->flag = 1;
            ((ObjHdr *)p)->kind = 0;
            break;
        }
    } while (--i >= 0);
    Pool_defer_classC0_free((u8 *)rec);
}

extern u32 St1d_actor_slot_handlers[];

/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler St1d_actor_slot_handlers[f03] and calls
 * Shadow_queue_actor with 0xC and 0x200 when f00 bit 1 is set.
 * Entry of the kind table Subcity_pool_20_kind_35_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St1d_actor_slot_handlers[obj->f03])(obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
}

/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from Record_height_probe, the animation rows, group flags 0 and word
 * 0x08880000, the box (-0x30, -0x48, 0, 0x48) and Chase_init on +0x328. The position copy at +0x310 is the box turned by the heading f56
 * plus the record's position; f6E, fB0 and fB2 = descriptor byte 8 of D_80098844 (by f02). The same function as st00's Stg_interactive_object_setup.
 * Called by the object's slot 0 state (Stg_interactive_object_state in st00) and Stg_interactive_object_talk (f09 0): sets the interactive object's flags, box and animation rows. */
void Stg_interactive_object_setup(StgRec *obj) {
    StgBox318 *box = (StgBox318 *)((u8 *)obj + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    StgPos *sum = (StgPos *)((u8 *)obj + 0x310); /* PS1-layout: the three halfwords of the position copy */
    StgPos turned;
    s32 descriptor_value;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->pos.y = Record_height_probe((u8 *)obj);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f78 = PS1_A(St1d_interactive_object_ground_probe_vector);
    obj->f10 = PS1_A(St1d_interactive_object_reach_box);
    obj->vel_x = 0xA;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f74 = 0;
    obj->f308 = 0;
    *sum = obj->pos;
    box->f0 = -0x30;
    box->f2 = -0x48;
    box->f6 = 0x48;
    obj->f31C = 0;
    STG_SET_HALF_PAIR(obj->f30C, obj->f30E, 0, 0x888);
    obj->f30A = 0;
    Chase_init((u8 *)obj + 0x328, 0, -0x60); /* PS1-layout: the group at +0x328 */
    Stg_turn_offset_by_heading(&turned, obj->f56, box->f0, box->f2, obj->f31C);
    *sum = turned;
    sum->x += obj->pos.x;
    sum->y += obj->pos.y;
    sum->z += obj->pos.z;
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8];
    obj->f09 = 0;
    obj->f6E = descriptor_value;
    obj->fB0 = descriptor_value;
    obj->fB2 = descriptor_value;
}
