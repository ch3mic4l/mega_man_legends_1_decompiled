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
#include "stgqueue.h"
#include "bearing.h"
#include "ovl/st1a_decls.h"

/* The scene input record the scene-cue handlers read (PS1-layout): a step byte at +9 and a word at +0x10. */
typedef struct {
    u8 pad0[9];
    u8 selector2;   /* 0x09 */
    u8 pad0A[6];
    s32 record_frames; /* 0x10 */
} StgMsgIn;
PS1_LAYOUT(StgMsgIn, 0x14);

/* Step 1 of script variant 0 (St1a_script_actor_variant_0_cues, run by MainGate_dispatch_script_actor_variant after
 * MainGate_step_actor_intro_cues): snapshots pos, fix and rot, then steps f09 (0 to 16) on the scene's
 * f09/f10 cues, restarting the cursor scripts (Stg_start_first_script_cursor_b / Stg_start_second_script_cursor_b). Afterwards Stg_step_model_row_script_pair_7E,
 * the animation call (Actor_anim_select_yaw_pose when fAC changed, else Actor_anim_tick_b) and Shadow_queue_actor
 * when cursor f12 is set. */
void MainGate_step_actor_variant_0_scene_cues(StgRec *record, void *scene, void *cursor_data) {
    StgInitA *cursor = (StgInitA *)cursor_data;
    u8 anim; /* unsigned copy of fAC: the original loads it with lbu (the field is s8); widening it to u32 or s32 changes 1 line */

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    record->prev_anim_id = record->anim_id;
    switch (record->f09) {
    case 0:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 9 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->f09++;
        }
        break;
    case 1:
        if (((StgMsgIn *)scene)->selector2 == 9) {
            switch (((StgMsgIn *)scene)->record_frames) {
            case 0xA:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x11);
                break;
            case 0x14:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 1);
                break;
            case 0x3C:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x11);
                break;
            case 0x64:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 1);
                break;
            }
        } else if (((StgMsgIn *)scene)->selector2 == 0xC && ((StgMsgIn *)scene)->record_frames == 1) {
            Stg_start_first_script_cursor_b(record, cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0);
        } else if (((StgMsgIn *)scene)->selector2 == 0xE && ((StgMsgIn *)scene)->record_frames == 0x12C) {
            Stg_start_first_script_cursor_b(record, cursor, 0xE);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x12);
            record->anim_id = 0x11;
            cursor->anim_entry = 0;
            record->f09++;
        }
        break;
    case 2:
        if (((StgMsgIn *)scene)->selector2 == 0xF && ((StgMsgIn *)scene)->record_frames == 1) {
            Stg_start_first_script_cursor_b(record, cursor, 3);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 1);
            record->anim_id = 0x12;
            cursor->anim_entry = 0;
            record->f09++;
        }
        break;
    case 3:
        if (((StgMsgIn *)scene)->selector2 == 0xF) {
            switch (((StgMsgIn *)scene)->record_frames) {
            case 0x28:
            case 5:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x11);
                break;
            case 0x14:
            case 0x50:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 1);
                break;
            }
        } else if (((StgMsgIn *)scene)->selector2 == 0x11 && ((StgMsgIn *)scene)->record_frames == 1) {
            Stg_start_first_script_cursor_b(record, cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 3);
            record->f09++;
        }
        if (record->fA7 != -1) {
            Actor_move_by_heading((u8 *)record, 0x2A, 0, 0);
        }
        break;
    case 4:
        if (((StgMsgIn *)scene)->selector2 == 0x11) {
            if (((StgMsgIn *)scene)->record_frames == 0xA) {
                Stg_start_first_script_cursor_b(record, cursor, 0xF);
            } else if (((StgMsgIn *)scene)->record_frames == 0x1E) {
                Stg_start_first_script_cursor_b(record, cursor, 4);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 4);
                record->anim_id = 0x14;
                cursor->anim_entry = 0;
            }
        } else if (((StgMsgIn *)scene)->selector2 == 0x12 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->f56 = 0x700;
            Stg_start_first_script_cursor_b(record, cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 2);
            record->f09++;
        }
        break;
    case 5:
        if (((StgMsgIn *)scene)->selector2 == 0x13 && ((StgMsgIn *)scene)->record_frames == 0xA) {
            Stg_start_first_script_cursor_b(record, cursor, 5);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 4);
            record->anim_id = 0x15;
            cursor->anim_entry = 0;
            record->f09++;
        }
        break;
    case 6:
        if (((StgMsgIn *)scene)->selector2 == 0x13) {
            switch (((StgMsgIn *)scene)->record_frames) {
            case 0xF:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x13);
                break;
            case 0x1E:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 2);
                break;
            case 0x28:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x13);
                break;
            case 0x37:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 2);
                break;
            case 0x50:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x13);
                break;
            case 0x78:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 2);
                break;
            }
        } else if (((StgMsgIn *)scene)->selector2 == 0x15 && ((StgMsgIn *)scene)->record_frames == 1) {
            Stg_start_first_script_cursor_b(record, cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 2);
            record->anim_id = 0x16;
            cursor->anim_entry = 0;
            record->f09++;
        }
        break;
    case 7:
        if (((StgMsgIn *)scene)->selector2 == 0x15 && ((StgMsgIn *)scene)->record_frames == 0xA) {
            Stg_start_first_script_cursor_b(record, cursor, 0xE);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x13);
        }
        if (record->fA4 == 0xE) {
            record->anim_id = 0x16;
            record->prev_anim_id = 0xFF;
            cursor->anim_entry = 0xE;
            record->f09++;
        }
        break;
    case 8:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 0x15) {
            switch (((StgMsgIn *)scene)->record_frames) {
            case 0x32:
                Stg_start_first_script_cursor_b(record, cursor, 3);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x15);
                break;
            case 0x46:
                Stg_start_first_script_cursor_b(record, cursor, 0x11);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x16);
                cursor->anim_entry = 0xE;
                record->f09++;
                break;
            }
        }
        break;
    case 9:
        if (((StgMsgIn *)scene)->selector2 == 0x15 && ((StgMsgIn *)scene)->record_frames == 0x78) {
            Stg_start_first_script_cursor_b(record, cursor, 7);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 5);
        } else if (((StgMsgIn *)scene)->selector2 == 0x16 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->anim_id = 0x17;
            cursor->anim_entry = 0;
            Stg_start_first_script_cursor_b(record, cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 6);
            record->f09++;
        }
        break;
    case 10:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 0x17 && ((StgMsgIn *)scene)->record_frames == 0x69) {
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x11);
            record->f09++;
        }
        break;
    case 11:
        if (record->fA4 == 8) {
            record->anim_id = 0x17;
            record->prev_anim_id = 0xFF;
            cursor->anim_entry = 8;
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 6);
            record->f09++;
        }
        break;
    case 12:
        record->prev_anim_id = 0xFF;
        switch (((StgMsgIn *)scene)->record_frames) {
        case 0x78:
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x11);
            break;
        case 0xBE:
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 6);
            break;
        case 0xD2:
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x11);
            break;
        case 0x104:
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 6);
            break;
        case 0x118:
            Stg_start_first_script_cursor_b(record, cursor, 8);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x17);
            record->f09++;
            break;
        }
        break;
    case 13:
        if (((StgMsgIn *)scene)->selector2 == 0x17 && ((StgMsgIn *)scene)->record_frames == 0x122) {
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 7);
        } else if (((StgMsgIn *)scene)->selector2 == 0x18 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->anim_id = 0x18;
            cursor->anim_entry = 0;
            record->f108 = 0x14;
            record->f114 = 0x15;
            Stg_start_first_script_cursor_b(record, cursor, 9);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 9);
            record->f09++;
        }
        break;
    case 14:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 0x19 && ((StgMsgIn *)scene)->record_frames == 5) {
            record->f09++;
        }
        break;
    case 15:
        if (((StgMsgIn *)scene)->selector2 == 0x1D && ((StgMsgIn *)scene)->record_frames == 5) {
            record->anim_id = 0x19;
            cursor->anim_entry = 0;
            Stg_start_first_script_cursor_b(record, cursor, 0xA);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 16:
        if (((StgMsgIn *)scene)->selector2 == 0x20) {
            switch (((StgMsgIn *)scene)->record_frames) {
            case 0x1E:
                record->anim_id = 0x1A;
                cursor->anim_entry = 0;
                Stg_start_first_script_cursor_b(record, cursor, 0x12);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x18);
                break;
            case 0x3C:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x18);
                break;
            case 0x28:
            case 0x55:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xB);
                break;
            }
        }
        break;
    }
    Stg_step_model_row_script_pair_7E((u8 *)record, cursor);
    anim = record->anim_id;
    if (anim != record->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)record, (s32)anim, (s32)cursor->anim_entry);
    } else {
        Actor_anim_tick_b(record);
    }
    if (cursor->shadow_on != 0) {
        Shadow_queue_actor((u8 *)record, 0x32, 0x200, 0);
    }
}

/* The message cursor record of this handler (PS1-layout): a halfword at +0, the animation id to start at +2 and a flag byte at +0x12. */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 anim_change_arg;        /* 0x02 */
    u8 pad4[0xE];
    u8 shadow_enabled;         /* 0x12 */
    u8 pad13;
} StgMsgCur;
PS1_LAYOUT(StgMsgCur, 0x14);

/* Init step of an st1a stage object (caller not visible in C): sets the record up (flag 2, Table_lookup_entry_stage, the f158 group, f15E = 0x4210, animation 0x1A, f108 and f114),
 * starts the message cursor (f12 = 1, f02 = 0), runs the three sub-record initialisers (Stg_start_first_script_cursor_b with 0xB, Stg_start_second_script_cursor_b with 0xC, Stg_step_model_row_script_pair_7E), clears f09, state and f0B,
 * advances f08 and starts the animation at the cursor's f02. */
void MainGate_begin_actor_anim_1A_tracks(StgRec *record, void *unused, void *cursor_data) {
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;

    record->f00 |= 2;
    Table_lookup_entry_stage((u8 *)record, 0);
    record->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(record, 0x200, 0);
    record->f15E = 0x4210;
    record->anim_id = 0x1A;
    record->prev_anim_id = 0xFF;
    record->f78 = 0;
    cursor->shadow_enabled = 1;
    cursor->anim_change_arg = 0;
    record->f108 = 0x14;
    record->f114 = 0x15;
    Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 0xB);
    Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xC);
    Stg_step_model_row_script_pair_7E((u8 *)record, cursor);
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f08++;
    Actor_anim_select_yaw_pose((u8 *)record, (u8)record->anim_id /* NEEDED: lbu of the s8 fAC; without the cast 1 line differs */, cursor->anim_change_arg);
}

/* Step 1 of script variant 1 (St1a_script_actor_variant_1_cues, after MainGate_begin_actor_anim_1A_tracks): the same transform
 * snapshot and f09 steps (0 to 17) on the scene's cues as MainGate_step_actor_variant_0_scene_cues; cases
 * 14 to 16 also call Actor_move_by_heading(rec, 0x200, 0, 0) each tick. Then the same model and effect calls. */
void MainGate_step_actor_variant_1_scene_cues(StgRec *record, void *scene, void *cursor_data) {
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;
    u8 anim; /* unsigned copy of fAC: the original loads it with lbu (the field is s8) */

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    record->prev_anim_id = record->anim_id;
    switch (record->f09) {
    case 0:
        if (((StgMsgIn *)scene)->selector2 == 5 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->anim_id = 0x1B;
            cursor->anim_change_arg = 0;
            record->f09++;
        }
        break;
    case 1:
        if (((StgMsgIn *)scene)->selector2 == 6 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->anim_id = 0x1C;
            cursor->anim_change_arg = 0;
            record->f09++;
        }
        break;
    case 2:
        if (((StgMsgIn *)scene)->selector2 == 6 && ((StgMsgIn *)scene)->record_frames == 0xA0) {
            record->anim_id = 0x1D;
            Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 0x13);
            cursor->anim_change_arg = 0;
            record->f09++;
        }
        break;
    case 3:
        if (record->fA7 == -1) {
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xD);
            record->f09++;
        }
        break;
    case 4:
        record->anim_id = 0x1E;
        cursor->anim_change_arg = 0;
        record->f09++;
        break;
    case 5:
        if (((StgMsgIn *)scene)->selector2 == 6) {
            switch (((StgMsgIn *)scene)->record_frames) {
            /* the arms repeat their calls and keep this case order (0xFA before 0x113): a fall-through or shared tail changes the block layout */
            case 0xC8:
                Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 0x10);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x19);
                break;
            case 0xE6:
                Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 0xC);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xD);
                break;
            case 0xFA:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x19);
                break;
            case 0x113:
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xD);
                break;
            }
        } else if (((StgMsgIn *)scene)->selector2 == 7 && ((StgMsgIn *)scene)->record_frames == 1) {
            record->anim_id = 0x1F;
            cursor->anim_change_arg = 0;
            record->f108 = 4;
            record->f114 = 7;
            Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 4);
            record->f09++;
        }
        break;
    case 6:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 8 && ((StgMsgIn *)scene)->record_frames == 0xA) {
            record->f09++;
        }
        break;
    case 7:
        if (((StgMsgIn *)scene)->record_frames == 0x32) {
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x13);
        } else if (((StgMsgIn *)scene)->record_frames == 0x41) {
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 4);
            record->f09++;
        }
        break;
    case 8:
        record->anim_id = 0x20;
        cursor->anim_change_arg = 0;
        record->f09++;
        break;
    case 9:
        if (((StgMsgIn *)scene)->selector2 == 0xA && ((StgMsgIn *)scene)->record_frames == 1) {
            record->anim_id = 0x21;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 0xD);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xE);
            record->f09++;
        }
        break;
    case 10:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 0xA) {
            if (((StgMsgIn *)scene)->record_frames == 0xA) {
                Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 6);
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x1A);
            } else if (((StgMsgIn *)scene)->record_frames == 0x1E) {
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xF);
            } else if (((StgMsgIn *)scene)->record_frames == 0x3C) {
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x1A);
                record->f09++;
            }
        }
        break;
    case 11:
        if (record->fA4 == 0xD) {
            record->anim_id = 0x21;
            record->f114 = 0x16;
            cursor->anim_change_arg = 0xD;
            record->f09++;
        }
        break;
    case 12:
        record->prev_anim_id = 0xFF;
        if (((StgMsgIn *)scene)->selector2 == 0xA) {
            if (((StgMsgIn *)scene)->record_frames == 0x55) {
                Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0xF);
                break;
            }
        }
        /* separate if (not an else of the 0xA test): the original reloads ((StgMsgIn *)scene)->f09 here */
        if (((StgMsgIn *)scene)->selector2 == 0xB && ((StgMsgIn *)scene)->record_frames == 1) {
            record->f114 = 7;
            Stg_start_first_script_cursor_b(record, (StgInitA *)cursor, 2);
            Stg_start_second_script_cursor_b(record, (StgInitB *)cursor, 0x10);
            record->f09++;
        }
        break;
    case 13:
        if (record->fA4 == 0x12) {
            record->f09++;
        }
        break;
    case 14:
        Actor_move_by_heading((u8 *)record, 0x200, 0, 0);
        if (record->fA7 == -1) {
            record->f09++;
        }
        break;
    case 15:
        Actor_move_by_heading((u8 *)record, 0x200, 0, 0);
        record->anim_id = 1;
        cursor->anim_change_arg = 0;
        record->f09++;
        break;
    case 16:
        Actor_move_by_heading((u8 *)record, 0x200, 0, 0);
        if (record->fA4 == 3 || record->fA4 == 0xB) {
            Sound_queue_command_at(0x91, &((StgMove *)record)->pos);
        }
        if (((StgMsgIn *)scene)->selector2 == 0xC && ((StgMsgIn *)scene)->record_frames == 1) {
            record->f09++;
        }
        break;
    case 17:
        break;
    }
    Stg_step_model_row_script_pair_7E((u8 *)record, cursor);
    anim = record->anim_id;
    if (anim != record->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)record, (s32)anim, (s32)cursor->anim_change_arg);
    } else {
        Actor_anim_tick_b(record);
    }
    if (cursor->shadow_enabled != 0) {
        Shadow_queue_actor((u8 *)record, 0x32, 0x200, 0);
    }
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = St1a_first_script_cursor_scripts_b[script_index].
 * unused is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_b(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St1a_first_script_cursor_scripts_b[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = St1a_second_script_cursor_scripts_b[script_index].
 * unused is unused. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_b(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St1a_second_script_cursor_scripts_b[script_index];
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

/* Steps two script cursors of cur. For each, the script byte after the current index is read as
 * signed. When it is not 0x7E, the index becomes 0 if the byte is 0x7F, else it advances by one.
 * The byte at the new index is stored (fC / fF), and when it differs from the previous one (fD /
 * f10, compared as s8) Model_rows_copy_with_delta(rec's f88, 0x110010 / 0x130012, Math_pack_divmod_scaled(byte, 0x2A,
 * 0x33, 6)) is called. The previous byte is then updated. The first cursor uses f04, fE, the
 * second f08, f11. */
void Stg_step_model_row_script_pair_7E(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* NEEDED: s32 gives 16 differing lines (formlint) */
    s8 idx2; /* NEEDED: s32 gives 18 differing lines, 328 -> 320 B (formlint) */

    idx = sc->first_index;
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) { /* NEEDED: the sc->f04 rereads (one cached local: 8 differing lines, 328 -> 324 B) */
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled((s8)sc->first_value, 0x2A, 0x33, 6));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) { /* NEEDED: the sc->f08 rereads (one cached local: 7 differing lines, 328 -> 324 B) */
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled((s8)sc->second_value, 0x2A, 0x33, 6));
    }
    sc->second_previous = sc->second_value;
}

/* Steps the same two script cursors as Stg_step_model_row_script_pair_7E (stop at 0x7E, wrap to index 0 at 0x7F), but
 * instead of calling Model_rows_copy_with_delta it copies each new byte to fC and fD (first cursor) or fF and
 * f10 (second), and to the player record's f168 (first) or f169 (second), through Player_work. */
void MainGate_step_player_script_cursors(u8 *unused, void *cursor_data) {
    StgScriptCur *cursors = (StgScriptCur *)cursor_data;
    PL_WORK *player = (PL_WORK *)Player_work;
    s8 first_index; /* narrow s8 as the original's lb: an s32 index changes 11 lines and shrinks the function from 200 to 196 bytes */
    s8 second_index; /* narrow s8 as the original's lb: an s32 index changes 6 lines */
    u32 first_byte;
    u32 second_byte; /* a second local for the second cursor: reusing first_byte swaps v0/v1 in its index load (4 lines) */

    /* cursors->f04 and cursors->f08 are re-read at each use: caching either in a local changes 9-10 lines and shrinks the function from 200 to 196 bytes */
    first_index = cursors->first_index;
    if (PS1_P(s8, cursors->first_script)[first_index + 1] != 0x7E) {
        if (PS1_P(s8, cursors->first_script)[first_index + 1] == 0x7F) {
            cursors->first_index = 0;
        } else {
            cursors->first_index = first_index + 1;
        }
    }
    first_byte = PS1_P(u8, cursors->first_script)[cursors->first_index];
    cursors->first_value = first_byte;
    cursors->first_previous = first_byte;
    player->f168 = first_byte;
    /* cursors->f08 is re-read at each use too: caching it in a local changes 9 lines and shrinks the function from 200 to 196 bytes */
    second_index = cursors->second_index;
    if (PS1_P(s8, cursors->second_script)[second_index + 1] != 0x7E) {
        if (PS1_P(s8, cursors->second_script)[second_index + 1] == 0x7F) {
            cursors->second_index = 0;
        } else {
            cursors->second_index = second_index + 1;
        }
    }
    second_byte = PS1_P(u8, cursors->second_script)[cursors->second_index];
    cursors->second_value = second_byte;
    cursors->second_previous = second_byte;
    player->f169 = second_byte;
}

/* Saves the actor's previous pose, then uses the scene number and frame
 * to select its movement script and animation. Restarts the animation
 * when its cue byte changes and advances the current animation otherwise. */
void MainGate_step_scene_timed_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    u8 animation; /* NEEDED: unsigned animation byte; u32 and s32 each differ by 1 line. */
    /* D7 (2026-11-02): f02 access plus typed passes to Stg_start_first_script_cursor_c. */
    StgInitA *script;
    SceneRec *scene = (SceneRec *)D_800C4C48;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    script = (StgInitA *)actor->f4E0;
    switch (actor->f08) {
    case 0:
        MainGate_init_timed_actor(actor, script);
        break;
    case 1:
        actor->prev_anim_id = 0xFF;
        if (scene->second_selector == 0x1B && scene->record_frames == 5) {
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 2);
            actor->f08++;
        }
        break;
    case 2:
        if (scene->second_selector == 0x1B) {
            switch (scene->record_frames) {
            case 0x64:
                Stg_start_first_script_cursor_c(actor, script, 1);
                /* fallthrough */
            case 0x1E:
                Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 2);
                break;
            case 0xD7:
                Stg_start_first_script_cursor_c(actor, script, 0);
                /* fallthrough */
            case 0x32:
            case 0x14:
                Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 0);
                break;
            case 0x3C:
            case 0xFA:
                Stg_start_first_script_cursor_c(actor, script, 3);
                break;
            }
        }
        if (scene->second_selector == 0x1D && scene->record_frames == 1) {
            Stg_start_first_script_cursor_c(actor, script, 2);
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 1);
            actor->f08++;
        }
        break;
    case 3:
        if (scene->record_frames == 0x19) {
            actor->anim_id = 2;
            script->anim_entry = 0;
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 3);
            actor->f08++;
        }
        break;
    case 4:
        if (actor->fA4 == 0xF) {
            script->anim_entry = 0xF;
            actor->f08++;
        }
        break;
    case 5:
        actor->prev_anim_id = 0xFF;
        switch (scene->record_frames) {
        case 0x82:
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 3);
            actor->f08++;
            break;
        case 0x5F:
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 1);
            break;
        case 0x6E:
            Stg_start_first_script_cursor_c(actor, script, 4);
            break;
        }
        break;
    case 6:
        switch (scene->record_frames) {
        case 0x91:
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 1);
            break;
        case 0xA0:
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 3);
            break;
        case 0xC6:
            Stg_start_second_script_cursor_c(actor, (StgInitB *)script, 1);
            actor->f08++;
            break;
        case 0xF0:
            Stg_start_first_script_cursor_c(actor, script, 4);
            break;
        }
        break;
    case 7:
        break;
    }
    Stg_step_model_row_script_pair_3F(actor, script);
    animation = actor->anim_id;
    if (animation != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, (s32)animation, (s32)script->anim_entry);
    } else {
        Actor_anim_tick_b(actor);
    }
}

/* Sets the actor model, scale, colour and initial animation. Starts
 * both tracks at script 0 before advancing the actor's state. */
void MainGate_init_timed_actor(StgRec *actor, void *cursor_data) {
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->anim_id = 1;
    actor->f78 = 0;
    actor->prev_anim_id = 0xFF;
    ((StgInitA *)cursor_data)->anim_entry = 0;
    Stg_start_first_script_cursor_c(actor, (StgInitA *)cursor_data, 0);
    Stg_start_second_script_cursor_c(actor, (StgInitB *)cursor_data, 0);
    actor->f09 = 0;
    actor->f08++;
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = St1a_first_script_cursor_scripts_c[script_index].
 * unused is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_c(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St1a_first_script_cursor_scripts_c[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = St1a_second_script_cursor_scripts_c[script_index].
 * unused is unused. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_c(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St1a_second_script_cursor_scripts_c[script_index];
}

/* Steps the two script cursors of cur like Stg_step_model_row_script_pair_7E, but the stop byte is 0x3F instead of
 * 0x7E (0x7F still wraps to 0) and Math_pack_divmod_scaled gets (byte, 0x33, 0x37, 5). A changed byte calls
 * Model_rows_copy_with_delta(rec's f88, 0x110010 / 0x130012, ...). */
void Stg_step_model_row_script_pair_3F(StgRec *rec, void *cur) {
    s8 idx;
    s32 next;
    u32 b;
    s8 idx2; /* second cursor in its own locals: sharing idx/next/b with the first changes the load scheduling */
    s32 next2;
    u32 b2;

    idx = ((StgInitA *)cur)->first_index;
    next = (s8)PS1_P(u8, ((StgInitA *)cur)->first_script)[idx + 1]; /* matching form: the `(s8)` cast (without it: 1 differing line) */
    if (next != 0x3F) {
        if (next == 0x7F) {
            ((StgInitA *)cur)->first_index = 0;
        } else {
            ((StgInitA *)cur)->first_index = idx + 1;
        }
    }
    b = PS1_P(u8, ((StgInitA *)cur)->first_script)[(s8)((StgInitA *)cur)->first_index];
    ((StgInitA *)cur)->first_value = b;
    if ((s8)b != ((StgInitA *)cur)->first_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled((s8)b, 0x33, 0x37, 5));
    }
    ((StgInitA *)cur)->first_previous = ((StgInitA *)cur)->first_value;
    idx2 = ((StgInitB *)cur)->second_index;
    next2 = (s8)PS1_P(u8, ((StgInitB *)cur)->second_script)[idx2 + 1]; /* matching form: the `(s8)` cast (without it: 1 differing line) */
    if (next2 != 0x3F) {
        if (next2 == 0x7F) {
            ((StgInitB *)cur)->second_index = 0;
        } else {
            ((StgInitB *)cur)->second_index = idx2 + 1;
        }
    }
    b2 = PS1_P(u8, ((StgInitB *)cur)->second_script)[(s8)((StgInitB *)cur)->second_index];
    ((StgInitB *)cur)->second_value = b2;
    if ((s8)b2 != ((StgInitB *)cur)->second_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled((s8)b2, 0x33, 0x37, 5));
    }
    ((StgInitB *)cur)->second_previous = ((StgInitB *)cur)->second_value;
}

extern u32 St1a_kind_09_actor_states[];
void Stg_step_model_row_script_pair_rows_10_12(u8 *rec, void *cur);

/* Per-tick handler: copies pos, fix and rot to pos2, fix2 and rot2 and fAC to fAD, then calls the
 * handler at St1a_kind_09_actor_states[f08] with (rec, D_800C4C48, f4E0). Afterwards: Stg_step_model_row_script_pair_rows_10_12(rec, f4E0),
 * then Actor_anim_select_yaw_pose(rec, fAC, f4E0's f02) if fAC != fAD, else Actor_anim_tick_b; and
 * Shadow_queue_actor(rec, 0x30, 0x200, 0) when byte +0x12 of f4E0 is nonzero.
 */
void MainGate_step_kind_09_actor(ObjHdr *header) {
    StgRec *rec = (StgRec *)header;

    u8 anim; /* NEEDED: unsigned copy of fAC (s8 field, loaded with lbu); u32 and s32 each differ by 1 line. */
    /* D7 (2026-10-26): the cursor supplies f02 and f12 across the calls. */
    StgMsgCur *cursor;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->prev_anim_id = rec->anim_id;
    cursor = (StgMsgCur *)rec->f4E0;
    PS1_FN(StgFnArgs, St1a_kind_09_actor_states[rec->f08])(rec, D_800C4C48, cursor);
    Stg_step_model_row_script_pair_rows_10_12((u8 *)rec, cursor);
    anim = rec->anim_id;
    if (anim != rec->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, (s32)anim, (s32)cursor->anim_change_arg);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (cursor->shadow_enabled != 0) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
}

/* State 0 (St1a_kind_09_actor_states[0]) of the kind-09 actor that MainGate_step_kind_09_actor runs: f00 mask 0x02,
 * Table_lookup_entry_stage, scale 0x200, colour 0x4210, animation 1 (fAC, fAD = 0xFF), f78 = 0; clears the cursor's
 * f00, f02 and f12, starts its two scripts at index 0 (Stg_start_first_script_cursor_d, Stg_start_second_script_cursor_d), clears f09, state
 * and f0B and advances f08. MainGate_init_kind_0B_actor is the same code for kind 0B. */
void MainGate_init_kind_09_actor(StgRec *record, void *unused, void *cursor_data) {
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;

    record->f00 |= 2;
    Table_lookup_entry_stage((u8 *)record, NULL);
    record->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(record, 0x200, 0);
    record->f15E = 0x4210;
    record->anim_id = 1;
    record->f78 = 0;
    record->prev_anim_id = 0xFF;
    cursor->f00 = 0;
    cursor->anim_change_arg = 0;
    cursor->shadow_enabled = 0;
    Stg_start_first_script_cursor_d(record, cursor_data, 0);
    Stg_start_second_script_cursor_d(record, (StgInitB *)cursor_data, 0);
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f08 = record->f08 + 1;
}

/* Step 1 of the kind 09 actor (St1a_kind_09_actor_states, run by MainGate_step_kind_09_actor): steps f09 (0 to 21) on the
 * scene's f09/f10 cues, restarting the cursor scripts (Stg_start_first_script_cursor_d / Stg_start_second_script_cursor_d) and setting fAC; cases
 * 7 to 9 slide pos.x by 0xA, case 13 calls Actor_move_by_heading(rec, 0xA4, 0, 0) when its test fails. */
void MainGate_step_kind_09_actor_scene_cues(StgRec *record, void *scene_data, void *cursor_data) {
    StgMsgIn *scene = (StgMsgIn *)scene_data;
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;

    switch (record->f09) {
    case 0:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 0 && scene->record_frames == 0xA) {
            record->f09++;
        }
        break;
    case 1:
        if (scene->selector2 == 1) {
            switch (scene->record_frames) {
            case 0x14:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xB);
                record->anim_id = 2;
                cursor->anim_change_arg = 0;
                break;
            case 0x2D:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xB);
                break;
            case 0x41:
            case 0x28:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0);
                break;
            case 0x122:
                record->anim_id = 3;
                cursor->anim_change_arg = 0;
                record->f09++;
                break;
            }
        }
        break;
    case 2:
        if (scene->selector2 == 2 && scene->record_frames == 1) {
            record->anim_id = 4;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 6);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 1);
            cursor->shadow_enabled = 1;
            record->f09++;
        }
        break;
    case 3:
        if (scene->selector2 == 2) {
            switch (scene->record_frames) {
            case 0x28:
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xB);
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xC);
                break;
            case 0x46:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xC);
                break;
            case 0x3C:
            case 0x78:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 1);
                break;
            case 0xDC:
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xB);
                break;
            case 0x15E:
                record->anim_id = 5;
                cursor->anim_change_arg = 0;
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 6);
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xC);
                record->f09++;
                break;
            }
        }
        break;
    case 4:
        if (record->fA4 == 0xE) {
            record->anim_id = 5;
            cursor->anim_change_arg = 0xE;
            record->f09++;
        }
        break;
    case 5:
        record->prev_anim_id = 0xFF;
        switch (scene->record_frames) {
        case 0x186:
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 1);
            break;
        case 0x1B3:
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 1);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xC);
            record->anim_id = 5;
            cursor->anim_change_arg = 0xE;
            record->f09++;
            break;
        }
        break;
    case 6:
        if (scene->record_frames == 0x1EA) {
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 1);
        } else if (scene->record_frames == 0x226) {
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 8);
        } else if (scene->record_frames == 0x27B) {
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 1);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 2);
            record->anim_id = 6;
            cursor->anim_change_arg = 0;
            record->f09++;
        }
        break;
    case 7:
        if (record->fA4 >= 7) {
            record->pos.x += 0xA;
            record->f1C = (s32)((u32)record->pos.x << 16);
            if (record->fA7 == -1) {
                record->f09++;
            }
        }
        break;
    case 8:
        record->anim_id = 7;
        cursor->anim_change_arg = 0;
        record->f56 = 0xC00;
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        record->f09++;
        break;
    case 9:
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        if (scene->record_frames == 0x2CE) {
            record->f09++;
        }
        break;
    case 10:
        if (scene->selector2 == 3 && scene->record_frames == 1) {
            record->anim_id = 8;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 2);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 3);
            record->f09++;
        }
        break;
    case 11:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 4) {
            if (scene->record_frames == 0xA) {
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xD);
            } else if (scene->record_frames == 0x32) {
                record->f09++;
            }
        }
        break;
    case 12:
        if (scene->selector2 == 4) {
            if (scene->record_frames == 0x50) {
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 3);
                break;
            }
        }
        if (scene->selector2 == 5 && scene->record_frames == 1) {
            record->anim_id = 7;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 3);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 6);
            record->f09++;
        }
        break;
    case 13:
        if (scene->selector2 == 6 && scene->record_frames == 1) {
            record->anim_id = 9;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 3);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 6);
            record->f09++;
        } else {
            Actor_move_by_heading((u8 *)record, 0xA4, 0, 0);
        }
        break;
    case 14:
        if (scene->selector2 == 6) {
            switch (scene->record_frames) {
            case 0x1E:
            case 0x41:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xE);
                break;
            case 0x37:
            case 0x4B:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 6);
                break;
            case 0x11D:
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xA);
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0x10);
                break;
            }
        } else if (scene->selector2 == 7 && scene->record_frames == 1) {
            record->anim_id = 0xA;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 4);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 7);
            record->f09++;
        }
        break;
    case 15:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 8 && scene->record_frames == 0x14) {
            record->f09++;
        }
        break;
    case 16:
        if (scene->selector2 == 8) {
            if (scene->record_frames == 0x46) {
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 5);
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 8);
                break;
            }
        }
        if (scene->selector2 == 9 && scene->record_frames == 1) {
            record->anim_id = 0xB;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 6);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 9);
            record->f09++;
        }
        break;
    case 17:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 9) {
            switch (scene->record_frames) {
            case 0x28:
            case 0x80:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 9);
                break;
            case 0x5:
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xB);
                break;
            case 0x14:
            case 0x32:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xF);
                break;
            case 0xA5:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xF);
                record->f09++;
                break;
            }
        }
        break;
    case 18:
        if (scene->selector2 == 9) {
            switch (scene->record_frames) {
            case 0xF3:
                Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 9);
                break;
            case 0xFA:
            case 0x104:
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xB);
                break;
            }
        } else if (scene->selector2 == 0xC && scene->record_frames == 1) {
            record->anim_id = 0xC;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 7);
            Stg_start_second_script_cursor_d(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 19:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 0xC) {
            if (scene->record_frames == 0x5A) {
                Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xC);
            } else if (scene->record_frames == 0xB9) {
                record->f09++;
            }
        }
        break;
    case 20:
        if (scene->selector2 == 0xC && scene->record_frames == 0xC8) {
            Stg_start_first_script_cursor_d(record, (StgInitA *)cursor, 0xC);
            record->f09++;
        }
        break;
    case 21:
        break;
    }
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = St1a_first_script_cursor_scripts_d[script_index].
 * unused is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_d(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St1a_first_script_cursor_scripts_d[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = St1a_second_script_cursor_scripts_d[script_index].
 * unused is unused. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_d(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St1a_second_script_cursor_scripts_d[script_index];
}

/* Steps the two script cursors of cur as Stg_step_model_row_script_pair_7E does (stop byte 0x7E, 0x7F wraps to index
 * 0) with Math_pack_divmod_scaled(byte, 0x33, 0x37, 5); a changed byte calls Model_rows_copy_with_delta(rec's f88,
 * 0x10000F / 0x120011, ...). */
void Stg_step_model_row_script_pair_rows_10_12(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* matching: an s32 idx changes sixteen listing lines (formlint) */
    s8 idx2; /* matching: an s32 idx2 changes eighteen listing lines and shrinks the function from 328 to 320 bytes (formlint) */

    idx = sc->first_index;
    /* `sc->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x10000F, Math_pack_divmod_scaled((s8)sc->first_value, 0x33, 0x37, 5));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    /* `sc->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x120011, Math_pack_divmod_scaled((s8)sc->second_value, 0x33, 0x37, 5));
    }
    sc->second_previous = sc->second_value;
}

/* Per-tick handler: copies pos, fix and rot to pos2, fix2 and rot2 and fAC to fAD, then calls the
 * handler at St1a_kind_0B_actor_states[f08] with (rec, D_800C4C48, f4E0). Afterwards: Stg_step_model_row_script_pair_2A_40(rec, f4E0),
 * then Actor_anim_select_yaw_pose(rec, fAC, f4E0's f02) if fAC != fAD, else Actor_anim_tick_b; and
 * Shadow_queue_actor(rec, 0x40, 0x200, 0) when byte +0x12 of f4E0 is nonzero.
 */
void MainGate_step_kind_0B_actor(ObjHdr *header) {
    StgRec *rec = (StgRec *)header;

    u8 anim; /* NEEDED: unsigned copy of fAC (s8 field, loaded with lbu); u32 and s32 each differ by 1 line. */
    /* D7 (2026-10-26): the cursor supplies f02 and f12 across the calls. */
    StgMsgCur *cursor;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->prev_anim_id = rec->anim_id;
    cursor = (StgMsgCur *)rec->f4E0;
    PS1_FN(StgFnArgs, St1a_kind_0B_actor_states[rec->f08])(rec, D_800C4C48, cursor);
    Stg_step_model_row_script_pair_2A_40(rec, cursor);
    anim = rec->anim_id;
    if (anim != rec->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, (s32)anim, (s32)cursor->anim_change_arg);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (cursor->shadow_enabled != 0) {
        Shadow_queue_actor((u8 *)rec, 0x40, 0x200, 0);
    }
}

/* State 0 (St1a_kind_0B_actor_states[0]) of the kind-0B actor (MainGate_step_kind_0B_actor): MainGate_init_kind_09_actor's
 * code, with the kind-0B script starters Stg_start_first_script_cursor_e and Stg_start_second_script_cursor_e. */
void MainGate_init_kind_0B_actor(StgRec *record, void *unused, void *cursor_data) {
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;

    record->f00 |= 2;
    Table_lookup_entry_stage((u8 *)record, NULL);
    record->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(record, 0x200, 0);
    record->f15E = 0x4210;
    record->anim_id = 1;
    record->f78 = 0;
    record->prev_anim_id = 0xFF;
    cursor->f00 = 0;
    cursor->anim_change_arg = 0;
    cursor->shadow_enabled = 0;
    Stg_start_first_script_cursor_e(record, cursor_data, 0);
    Stg_start_second_script_cursor_e(record, (StgInitB *)cursor_data, 0);
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f08 = record->f08 + 1;
}

/* Step 1 of the kind 0B actor (St1a_kind_0B_actor_states, run by MainGate_step_kind_0B_actor): steps f09 (0 to 22) on the
 * scene's cues (or fA4 / fA7), restarting the cursor scripts (Stg_start_first_script_cursor_e / Stg_start_second_script_cursor_e) and setting fAC;
 * case 10 moves pos.x/z by an Offset_rotate_y offset, cases 11 and 12 slide pos.x by 0xA. */
void MainGate_step_kind_0B_actor_scene_cues(StgRec *record, void *scene_data, void *cursor_data) {
    StgMsgIn *scene = (StgMsgIn *)scene_data;
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;
    StgPos32Arr fix;
    StgPosArr pos;

    switch (record->f09) {
    case 0:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 0 && scene->record_frames == 0x14) {
            record->f09++;
        }
        break;
    case 1:
        if (scene->selector2 == 1) {
            switch (scene->record_frames) {
            case 1:
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 1);
                break;
            case 0x5A:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xB);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 9);
                record->anim_id = 2;
                cursor->anim_change_arg = 0;
                break;
            case 0xA:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 9);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 1);
                break;
            case 0x28:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xA);
                break;
            case 0x6E:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xB);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 9);
                break;
            case 0x96:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 9);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 1);
                break;
            case 0xAA:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xB);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 9);
                break;
            case 0x107:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 9);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 1);
                break;
            case 0x125:
                record->anim_id = 3;
                cursor->anim_change_arg = 0;
                record->f09++;
                break;
            }
        }
        break;
    case 2:
        if (scene->selector2 == 2 && scene->record_frames == 1) {
            record->anim_id = 4;
            cursor->anim_change_arg = 0;
            cursor->shadow_enabled = 1;
            record->f09++;
        }
        break;
    case 3:
        if (record->fA4 == 0x15) {
            record->anim_id = 4;
            cursor->anim_change_arg = 0x15;
            record->f09++;
        }
        break;
    case 4:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 2 && scene->record_frames == 0x9B) {
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xC);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 5:
        if (record->fA4 == 0x2A) {
            record->anim_id = 4;
            cursor->anim_change_arg = 0x2A;
            record->f09++;
        }
        break;
    case 6:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 2) {
            switch (scene->record_frames) {
            case 0xB4:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 9);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 1);
                break;
            case 0xC8:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xC);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xA);
                break;
            case 0x136:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 9);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 1);
                break;
            case 0x1EA:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 1);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 2);
                break;
            case 0x1F4:
                record->f09++;
                break;
            }
        }
        break;
    case 7:
        switch (scene->record_frames) {
        case 0x212:
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xA);
            break;
        case 0x21C:
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xC);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xA);
            break;
        case 0x244:
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 2);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 3);
            break;
        case 0x24E:
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 8);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xB);
            record->anim_id = 5;
            cursor->anim_change_arg = 0;
            record->f09++;
            break;
        }
        break;
    case 8:
        if (record->fA4 == 0x1F) {
            record->anim_id = 5;
            cursor->anim_change_arg = 0x1F;
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 3);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 3);
            record->f09++;
        }
        break;
    case 9:
        record->prev_anim_id = 0xFF;
        if (scene->record_frames == 0x28F) {
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 3);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 4);
            record->f09++;
        }
        break;
    case 10:
        if (record->fA4 >= 0x25) {
            Offset_rotate_y(fix.values, 0xC00, 0xA4, 0, 0);
            Math_round_fixed_to_s16(fix.values, pos.values);
            record->pos.x += pos.point.x;
            record->pos.z += pos.point.z;
            record->f1C += fix.point.x;
            record->f24 += fix.point.z;
            if (record->fA7 == -1) {
                record->f09++;
            }
        }
        break;
    case 11:
        record->anim_id = 6;
        cursor->anim_change_arg = 0;
        record->f56 = 0xC00;
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        record->f09++;
        break;
    case 12:
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        if (scene->record_frames == 0x2CE) {
            record->f09++;
        }
        break;
    case 13:
        if (scene->selector2 == 3 && scene->record_frames == 1) {
            record->anim_id = 0xB;
            cursor->anim_change_arg = 0x14;
            Actor_move_by_heading((u8 *)record, 0x2E, 0, 0);
            record->f09++;
        }
        break;
    case 14:
        Actor_move_by_heading((u8 *)record, 0x2E, 0, 0);
        if (record->fA4 == 0x27) {
            record->anim_id = 7;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xC);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 15:
        if (record->fA4 < 0x28) {
            Actor_move_by_heading((u8 *)record, 0x2E, 0, 0);
        }
        if (record->fA7 == -1) {
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 4);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 8);
            record->f09++;
        }
        break;
    case 16:
        if (scene->selector2 == 3 && scene->record_frames == 0x73) {
            record->anim_id = 8;
            cursor->anim_change_arg = 0;
            record->f09++;
        }
        break;
    case 17:
        if (scene->selector2 == 3) {
            switch (scene->record_frames) {
            case 0xA5:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xD);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xC);
                break;
            case 0xB9:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 5);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 5);
                break;
            case 0xC8:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xD);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xC);
                break;
            case 0xF0:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 5);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 5);
                break;
            }
        } else if (scene->selector2 == 5) {
            if (scene->record_frames == 1) {
                record->anim_id = 6;
                cursor->anim_change_arg = 0;
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 2);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 3);
                record->f09++;
            }
        }
        break;
    case 18:
        if (scene->selector2 == 6 && scene->record_frames == 1) {
            record->anim_id = 9;
            cursor->anim_change_arg = 0;
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 6);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 6);
            record->f09++;
        } else {
            Actor_move_by_heading((u8 *)record, 0xA4, 0, 0);
        }
        break;
    case 19:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 7 && scene->record_frames == 0x14) {
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xE);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xD);
            record->f09++;
        }
        break;
    case 20:
        if (scene->selector2 == 7) {
            switch (scene->record_frames) {
            case 0x28:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 6);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 6);
                break;
            case 0x3C:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xE);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xD);
                break;
            case 0x5F:
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 6);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 6);
                break;
            }
        } else if (scene->selector2 == 12) {
            if (scene->record_frames == 1) {
                record->anim_id = 0xA;
                cursor->anim_change_arg = 0;
                Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 7);
                Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 7);
                record->f09++;
            }
        }
        break;
    case 21:
        record->prev_anim_id = 0xFF;
        if (scene->selector2 == 0xC && scene->record_frames == 0x1E) {
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xF);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xE);
            record->f09++;
        }
        break;
    case 22:
        switch (scene->record_frames) {
        case 0x64:
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 0xF);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 0xE);
            break;
        case 0x96:
        case 0x49:
            Stg_start_first_script_cursor_e(record, (StgInitA *)cursor, 7);
            Stg_start_second_script_cursor_e(record, (StgInitB *)cursor, 7);
            break;
        }
        break;
    }
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = St1a_first_script_cursor_scripts_e[script_index].
 * unused is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_e(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St1a_first_script_cursor_scripts_e[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = St1a_second_script_cursor_scripts_e[script_index].
 * unused is unused. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_e(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St1a_second_script_cursor_scripts_e[script_index];
}

/* Steps the two script cursors of cur as Stg_step_model_row_script_pair_7E does (stop byte 0x7E, 0x7F wraps to index
 * 0) with Math_pack_divmod_scaled(byte, 0x2A, 0x40, 6); a changed byte calls Model_rows_copy_with_delta(rec's f88,
 * 0x110010 / 0x130012, ...). */
void Stg_step_model_row_script_pair_2A_40(StgRec *rec, void *cur) {
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines; formlint) */
    s8 idx2; /* matching: an s32 idx2 changes eighteen listing lines and shrinks the function from 328 to 320 bytes (formlint) */

    idx = sc->first_index;
    /* `sc->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled((s8)sc->first_value, 0x2A, 0x40, 6));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    /* `sc->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled((s8)sc->second_value, 0x2A, 0x40, 6));
    }
    sc->second_previous = sc->second_value;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_actor_chaser_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_actor_chaser(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_actor_chaser_states[obj->f08])(obj);
}

typedef struct {
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
    StgPos32 ang;
    StgPos rot;
    StgPos rot2;
} St1aActorMotion;
PS1_LAYOUT(St1aActorMotion, 0x50);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;
    St1aActorMotion motion;
} St1aActorMotionRec;
PS1_LAYOUT(St1aActorMotionRec, 0x64);
STATIC_ASSERT(STG_OFF(St1aActorMotionRec, motion) == 0x14, st1a_actor_motion_off);
STATIC_ASSERT(STG_OFF(St1aActorMotion, fix2) == 0x20, st1a_actor_fix2_off);
STATIC_ASSERT(STG_OFF(St1aActorMotion, rot2) == 0x48, st1a_actor_rot2_off);

/* Actor sub-record at +0x4E0 (PS1-layout), through the pursuit counters at +0x518.
 * The hit response reads f20, clears f30 and passes the position at +0x28 to the bearing helper. */
typedef struct {
    u8 pursuit[0x10]; /* passed to Chase_step_toward_player */
    u32 touch_result; /* 0x10 */
    u32 ground_flags; /* 0x14, contact and position-restore flags */
    u8 pad18[8];
    u32 hit_word;   /* 0x20 */
    u8 pad24[4];
    SVECTOR bearing_pos; /* 0x28 */
    u32 f30;        /* 0x30 */
    u16 step_wait;  /* 0x34 */
    u16 action_wait; /* 0x36 */
    u16 flagged_frames; /* 0x38 */
    u8 pad3A[2];
} Stg1aActorTail;
PS1_LAYOUT(Stg1aActorTail, 0x3C);

/* Kind 0x11 uses the 0x5A4-byte actor pool selected through scratchpad +0x5C. */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    Stg1aActorTail work;
} St1aActorRec;
PS1_LAYOUT(St1aActorRec, 0x51C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St1aActorRec, work) == 0x4E0, st1a_actor_off_work);
STATIC_ASSERT(STG_OFF(Stg1aActorTail, ground_flags) == 0x14, st1a_actor_off_ground_flags);
#endif

/* Init step: f15C = 0x200, f15E = 0x4210, f44, f46, f48, f4C, f4E, f50, f54 and f58 cleared, f00
 * |= 2 (mask 0x02), Table_lookup_entry_stage, Chase_init(f4E0, 7, -0x60), f78 = the address St1a_actor_chaser_ground_probe_vector,
 * fB0 = f6E = 0x10 * byte +8 of the f02 table record, fB2, f74 and several sub-record words
 * cleared, Actor_anim_select_yaw_pose(rec, 3, 0), f08 = 1, f09, state and f0B cleared. */
void Stg_actor_chaser_init(StgRec *rec) {
    s32 f6E_init;

    *(u16 *)((u8 *)rec + 0x158) = 0x200; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    rec->f15E = 0x4210;
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: the address of f03 passed to Table_lookup_entry_stage as a byte pointer */
    Chase_init(rec->f4E0, 7, -0x60);
    rec->f78 = (s32)PS1_A(&St1a_actor_chaser_ground_probe_vector);
    f6E_init = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[8] * 0x10; /* PS1-layout: entry of the table, byte +8 */
    rec->fB2 = 0;
    rec->f74 = 0;
    *(u32 *)&rec->f4E0[0x10] = 0;
    ((St1aActorRec *)rec)->work.ground_flags = 0;
    ((St1aActorRec *)rec)->work.hit_word = 0;
    *(u32 *)((u8 *)rec + 0x504) = 0; /* PS1-layout */
    ((St1aActorRec *)rec)->work.f30 = 0;
    rec->fB0 = f6E_init;
    rec->f6E = f6E_init;
    Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

void Stg_take_hit_knock_back(StgRec *arg0);
void Stg_actor_queue_hit_test(StgRec *arg0);
void Stg_actor_chaser_check_wall_and_ground(StgRec *r);

/* The chaser's frame update: f08 slot 1 of St1a_actor_chaser_states (slot 0 Stg_actor_chaser_init). Saves pos/fix/rot to the *2 copies,
 * calls Stg_take_hit_knock_back, stores 1 (f0C == 0) or Chase_step_toward_player(sub-record at +0x4E0) in the word at +0x4F0, then runs the state handler St1a_actor_chaser_phases[f09];
 * unless f08 == 2 it also calls Stg_actor_chaser_check_wall_and_ground and Stg_actor_queue_hit_test, and Shadow_queue_actor(0x118, 0x200) when f00 & 2.
 * Kind 0x11 is initialized with f09 = 0. Its handlers and the pre-dispatch hit check keep f09 in 0..6,
 * within the seven entries of St1a_actor_chaser_phases. The same function as st13 Stg_actor_chaser_frame_update (identical asm, F789). */
/* FAKEMATCH(D7, edited body): the typed pursuit work address is held across Stg_take_hit_knock_back. The original forms it after that call (D7, refused 2026-11-02, R2 scope 2026-11-11). */
void Stg_actor_chaser_frame_update(StgRec *rec) {
    St1aActorMotion *m = &((St1aActorMotionRec *)rec)->motion;
    Stg1aActorTail *sub;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    sub = &((St1aActorRec *)rec)->work;
    rec->f15E = 0x4210;
    rec->prev_anim_id = rec->anim_id;
    rec->f75 = rec->f74;
    Stg_take_hit_knock_back(rec);
    if (rec->f0C == 0) {
        sub->touch_result = 1;
    } else {
        sub->touch_result = Chase_step_toward_player(sub->pursuit, (u8 *)rec);
    }
    PS1_FN(StgFn, St1a_actor_chaser_phases[rec->f09])(rec);
    if (rec->f08 != 2) {
        Stg_actor_chaser_check_wall_and_ground(rec);
        Stg_actor_queue_hit_test(rec);
        if (rec->f00 & 2) {
            Shadow_queue_actor((u8 *)rec, 0x118, 0x200, 0);
        }
    }
}

/* Hit response of a stage actor, called each frame by its update; with f0D set, fB2 cools down while the scratchpad halfword +2 has no mask 3; the
 * damage in the low 24 bits of tail +0x500 lowers f6E and raises fB2 (sound 0xA0, f15E = 0x7FFF; in f09 6 only sound 0xA3).
 * At zero health or fB2 >= 16 * byte 9 of the kind's record: animation 0xB, a heading away from tail's point (Bearing_turn_quadrant),
 * a knock-back (f44 = -0x400, f46 = -0x100, up since negative Y is up; f4E = 0x40 falls), f09 = 6, state 0. */
void Stg_take_hit_knock_back(StgRec *rec) {
    s16 hit_meter; /* NEEDED: halfword hit meter; s32 differs by 19 lines, 452 vs 456 B. */
    s32 bearing;
    s32 damage;
    s32 start_recoil;
    /* D7 (2026-10-26): distinct f20 and f30 fields of the same actor tail. */
    Stg1aActorTail *tail;

    tail = (Stg1aActorTail *)((u8 *)rec + 0x4E0); /* PS1-layout: view from the enclosing actor. */
    if (rec->f0D != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
            hit_meter = rec->fB2;
            if (hit_meter != 0) {
                rec->fB2 = (hit_meter - 1);
            }
        }
        damage = tail->hit_word & ((1u << 24) - 1);
        if (damage != 0) {
            start_recoil = 0;
            if (rec->f09 == 6) {
                Sound_queue_command_at(0xA3, &rec->pos);
                return;
            }
            rec->f6E = (rec->f6E - damage);
            rec->fB2 = (rec->fB2 + damage);
            Sound_queue_command_at(0xA0, &rec->pos);
            rec->f15E = 0x7FFF;
            if (rec->f6E <= 0) {
                rec->f6E = 0;
                start_recoil = 1;
            } else if (rec->fB2 >= (PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[9] * 0x10)) {
                start_recoil = 1;
            }
            if (start_recoil != 0) {
                Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
                rec->fB2 = 0;
                tail->f30 = 0;
                bearing = Bearing_turn_quadrant(&rec->pos, (u8 *)&tail->bearing_pos, rec->f56, 0);
                if (bearing & 0xFFFF0000) {
                    rec->f56 = bearing;
                } else {
                    rec->f56 = ((bearing + 0x800) & 0xFFF);
                }
                rec->vel_x = -0x400;
                rec->vel_y = -0x100;
                rec->accel_y = 0x40;
                rec->f74 = 1;
                Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
                rec->f09 = 6;
                rec->state = 0;
                rec->vel_y = (rec->vel_y + rec->accel_y);
            }
        }
    }
}

/* When f0D != 0: clears the word at +0x500, copies pos to the StgPos at +0x4F8 with y - 0x80, and
 * calls Nearobj_append_single(rec + 0x4F8, 0x80, 0, 0x8000, f01, rec + 0x500, (word at +0x510) |
 * 0x04080000, 0x800000, 0). */
void Stg_actor_queue_hit_test(StgRec *rec) {
    if (rec->f0D != 0) {
        ((St1aActorRec *)rec)->work.hit_word = 0;
        *(StgPos *)((u8 *)rec + 0x4F8) = rec->pos; /* PS1-layout */
        ((StgPos *)((u8 *)rec + 0x4F8))->y = ((StgPos *)((u8 *)rec + 0x4F8))->y - 0x80; /* PS1-layout */
        Nearobj_append_single((u8 *)rec + 0x4F8 /* PS1-layout: the address of record +0x4F8 (pad4F4) passed to Nearobj_append_single as a byte pointer */, 0x80, 0, 0x8000, rec->f01, (u8 *)rec + 0x500 /* PS1-layout: the address of record +0x500 (f500) passed to Nearobj_append_single as a byte pointer */, *(s32 *)((u8 *)rec + 0x510) /* PS1-layout: the unnamed bytes at 0x510 (pad502) */ | 0x04080000, 0x800000, 0);
    }
}

/* The chaser's wall and ground check, called each frame by Stg_actor_chaser_frame_update (the same work as
 * Stg_leaper_check_wall_and_ground). Updates ground_flags from the collision mask and ground height.
 * When ground checking is enabled, copies the measured height or
 * restores the saved position if the height differs and restoration is enabled. */
/* FAKEMATCH(D7, edited body): the typed actor-tail address &((St1aActorRec *)rec)->work is formed before Contact_move_actor and used once (ground_flags |= 2) after Contact_move_actor and Record_height_probe; D7 R2 covers exactly one call (D7, refused 2026-11-02; R2 scope 2026-11-11 11:25) */
void Stg_actor_chaser_check_wall_and_ground(StgRec *rec) {
    StgMove *motion;
    Stg1aActorTail *tail;
    s32 ground_y;

    tail = &((St1aActorRec *)rec)->work;
    ((St1aActorRec *)rec)->work.ground_flags = 0;
    if (Contact_move_actor((u8 *)rec) & 0xF00) {
        ((St1aActorRec *)rec)->work.ground_flags |= 1;
    }
    if ((s8)rec->f74 == 0) {
        ground_y = Record_height_probe((u8 *)rec);
        if (ground_y != ((StgMove *)rec)->pos2.y) {
            if ((s8)rec->f75 == 0) { /* (s8): the asm tests f75 with lb; without the cast lbu, 1 differing line (formlint) */
                motion = (StgMove *)rec;
                motion->pos = motion->pos2;
                motion->fix = motion->fix2;
                ((St1aActorRec *)rec)->work.ground_flags |= 4;
            }
        } else {
            rec->pos.y = ground_y;
            ((StgMove *)rec)->fix2.y = (u32)ground_y << 0x10;
        }
        tail->ground_flags |= 2;
    }
}

/* Calls Stg_actor_idle_until_hit when state == 0, else Stg_actor_anim_then_return_to_chase. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_b(StgRec *record) {
    if (record->state == 0) {
        Stg_actor_idle_until_hit(record);
    } else {
        Stg_actor_anim_then_return_to_chase(record);
    }
}

/* A flag starts as 0; with f0D != 0 it becomes (word at +0x10 of f4E0 != 0); it also becomes 1
 * when f6E != fB0 (s16), regardless of f0D. With the flag: Actor_anim_select_yaw_pose(rec, 4, 0) and state++;
 * otherwise Actor_anim_tick_b. */
void Stg_actor_idle_until_hit(StgRec *r) {
    s32 flag;

    flag = 0;
    if (r->f0D != 0) {
        flag = *(u32 *)&r->f4E0[0x10] != 0;
    }
    if (r->f6E != r->fB0) {
        flag = 1;
    }
    if (flag != 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state += 1;
    } else {
        Actor_anim_tick_b(r);
    }
}

/* The hit reaction's second state (after Stg_actor_idle_until_hit, mode 0): ticks the animation (Actor_anim_tick_b) until the
 * tick it ends (fA7 set), then goes back to the chase (Stg_actor_return_to_chase). The plain copy of a
 * family of four, two per unit in st13 and st1a (tools/families.py --extent); the _b copy ends the spark attack. */
void Stg_actor_anim_then_return_to_chase(StgRec *record) {
    if (record->fA7 != 0) {
        Stg_actor_return_to_chase((u8 *)record);
        return;
    }
    Actor_anim_tick_b(record);
}

/* Calls Stg_actor_chase_lead_in when state == 0, else Stg_actor_chase_player. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_c(StgRec *record) {
    if (record->state == 0) {
        Stg_actor_chase_lead_in(record);
    } else {
        Stg_actor_chase_player(record);
    }
}

/* When fA7 != 0: Actor_anim_select_yaw_pose(rec, 2, 0) and state++, then return. Otherwise Actor_anim_tick_b(rec),
 * then Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_chase_lead_in(StgRec *record) {
    if (record->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)record, 2, 0);
        record->state += 1;
        return;
    }
    Actor_anim_tick_b(record);
    Actor_move_by_heading((u8 *)record, (s32) record->vel_x, (s32) record->vel_y, (s32) record->vel_z);
}

/* State 1 of a stage actor (state 0 Stg_actor_chase_lead_in waits for fA7): turns toward the player and tests it against
 * a bearing window (Bearing_in_opposed_windows_vec). The attack cooldown tail f36 counts down while non-zero; only at tail->f36 == 0,
 * after 0x1E frames with f06 mask 0x80, within 0x9C400 and in the window, it attacks at random (Stg_actor_start_spark_attack or Stg_actor_start_charge);
 * else counts the +0x4E0 tail's timers, picks turn animation 2, 7 or 8 (Stg_actor_set_anim_keep_frame) by f56 against
 * f5E and moves (Actor_move_by_heading), sound 0x1B8 when fA4 is 2. */
void Stg_actor_chase_player(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* D7 (2026-10-26): f10 and the three counter fields share this real tail. */
    Stg1aActorTail *tail = (Stg1aActorTail *)((u8 *)rec + 0x4E0); /* PS1-layout: view from the enclosing actor. */
    s32 new_heading;
    s32 in_window;
    u32 action_wait;
    u32 flagged_frames;
    u32 step_wait;
    u32 heading_bits;
    u32 reference_bits;
    s16 heading_delta; /* NEEDED: wrapped halfword angle delta; s32 differs by 16 lines, 544 vs 548 B. */
    s16 delta_magnitude; /* NEEDED: halfword absolute delta; s32 differs by 21 lines, 544 vs 548 B. */

    new_heading = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, 0x20)) & 0xFFF; /* NEEDED: unsigned heading sum; removing u16 differs by 1 line. */
    rec->f56 = new_heading;
    in_window = Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), (s32)new_heading, 0x400, (VECTOR *)&player->fix, (s32)D_800B5206[0], 0x800);
    if (rec->f06 & 0x80) {
        flagged_frames = tail->flagged_frames;
        if (flagged_frames < 0x1EU) {
            tail->flagged_frames = flagged_frames + 1;
        }
    } else {
        tail->flagged_frames = 0U;
    }
    action_wait = tail->action_wait;
    if (action_wait != 0) {
        tail->action_wait = action_wait - 1;
    } else if ((tail->flagged_frames >= 0x1EU) && ((u32)rec->f80 <= 0x9C400U) && (in_window != 0)) {
        if ((rand() & 0xF) < 7) {
            Stg_actor_start_spark_attack(rec);
            return;
        }
        Stg_actor_start_charge(rec);
        return;
    }
    step_wait = tail->step_wait - 1;
    tail->step_wait = step_wait;
    if (!(step_wait & 0xFFFF)) { /* NEEDED: low-halfword timer wrap; no mask differs by 12 lines, 540 vs 548 B. */
        if (tail->touch_result == 0) {
            Stg_actor_enter_phase2_clip_01(rec);
            Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
            return;
        }
        tail->step_wait = 0x3CU;
    }
    heading_bits = (u16)rec->f56; /* NEEDED: unsigned heading bits; no cast differs by 21 lines, 540 vs 548 B. */
    reference_bits = (u16)rec->prev_rot_y; /* NEEDED: unsigned reference bits; no cast differs by 21 lines, 540 vs 548 B. */
    heading_delta = heading_bits - reference_bits;
    delta_magnitude = heading_delta;
    if (heading_delta < 0) {
        delta_magnitude = -heading_delta;
    }
    if (delta_magnitude < 0x11) {
        Stg_actor_set_anim_keep_frame(rec, 2);
    } else if ((s16)heading_bits > (s16)reference_bits) { /* NEEDED: signed headings; no left/right cast differs by 21/20 lines, 540 vs 548 B. */
        Stg_actor_set_anim_keep_frame(rec, 7);
    } else {
        Stg_actor_set_anim_keep_frame(rec, 8);
    }
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    if (rec->fA4 == 2) {
        Sound_queue_command_at(0x1B8, &rec->pos);
    }
}

/* f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, 0x40)) & 0xFFF. When the word at +0x10 of f4E0
 * is nonzero and f06 has mask 0x80: Stg_actor_start_spark_attack and return if rand() & 1, else Stg_actor_return_to_chase,
 * Actor_move_by_heading(rec, f44, f46, f48) and return. Otherwise: Actor_anim_tick_b, Actor_move_by_heading(...), and
 * Sound_queue_command_at(0x1B7, pos) when fA4 is 5 or 0x13. */
void Stg_actor_walk_toward_player(StgRec *rec) {
    s32 is_match;
    u32 kind;

    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)((u8 *)rec + 0x14), (SVECTOR *)Player_work_pos, rec->f56, 0x40)) & 0xFFF; /* PS1-layout */
    if ((*(u32 *)&rec->f4E0[0x10] != 0) && (rec->f06 & 0x80)) {
        if (rand() & 1) {
            Stg_actor_start_spark_attack(rec);
            return;
        }
        Stg_actor_return_to_chase((u8 *)rec);
        Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
        return;
    }
    Actor_anim_tick_b(rec);
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    kind = rec->fA4;
    is_match = kind == 5;
    if (kind == 0x13) {
        is_match = 1;
    }
    if (is_match != 0) {
        Sound_queue_command_at(0x1B7, &rec->pos);
    }
}

/* The chaser mode table selects this empty callback.
 * St1a_actor_chaser_phases word 3. */
void Stg_step_actor_chaser_mode_03_idle(StgRec *unused) {}

void Stg_actor_spark_attack_backstep(StgRec *arg0);
void Stg_actor_anim_then_return_to_chase_b(StgRec *arg0);
/* Switch on state. Case 0 calls Stg_actor_spark_attack_backstep. Case 1 takes Pool_take_class60_actor()'s record; when it is
 * not NULL, sets its bytes 0 = 1, 2 = 5, 3 = 0, 0xF = f01 and its pos from the StgPos at +0x188
 * with fix = pos << 16 per axis. Regardless of that, Sound_queue_command_at(0x1BA, pos) and state++. Case 2
 * and any other value call Stg_actor_anim_then_return_to_chase_b. */
void Stg_actor_spark_attack_run(StgRec *record) {
    u8 *spawned;
    StgMove *m;

    switch (record->state) {
    case 0:
        Stg_actor_spark_attack_backstep(record);
        return;
    case 1:
        spawned = Pool_take_class60_actor();
        if (spawned != NULL) {
            m = (StgMove *)spawned;
            ((StgRec *)spawned)->f00 = 1;
            ((StgRec *)spawned)->f02 = 5;
            ((StgRec *)spawned)->f03 = 0;
            ((StgRec *)spawned)->f0F = record->f01;
            m->pos = *(StgPos *)&record->f180[1]; /* the pos half of the 8-byte vector f180[1] (+0x188) */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
        }
        Sound_queue_command_at(0x1BA, &record->pos);
        record->state += 1;
        return;
    case 2: /* kept next to default: without it the switch compiles to a different compare order */
    default:
        Stg_actor_anim_then_return_to_chase_b(record);
        return;
    }
}

/* f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, 0x80)) & 0xFFF. When fA7 != 0:
 * Actor_anim_select_yaw_pose(rec, 5, 0), state++ and return. Otherwise three independent tests set f44 = -0x600
 * (fA4 == 3), -0x400 (fA4 == 9) and 0 (fA4 == 0xB); then Actor_anim_tick_b and Actor_move_by_heading(rec, f44,
 * f46, f48). */
void Stg_actor_spark_attack_backstep(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80)) & 0xFFF;
    if (rec->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        rec->state++;
        return;
    }
    /* matching form: `rec->fA4` read 3 times (cached in a local: 6 differing lines, 216 -> 212 B) */
    if (rec->fA4 == 3) {
        rec->vel_x = -0x600;
    }
    if (rec->fA4 == 9) {
        rec->vel_x = -0x400;
    }
    if (rec->fA4 == 0xB) {
        rec->vel_x = 0;
    }
    Actor_anim_tick_b(rec);
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
}

/* State 2 of Stg_actor_spark_attack_run: ticks the animation (Actor_anim_tick_b) until the tick it ends (fA7 set), then goes
 * back to the chase (Stg_actor_return_to_chase). The _b copy (suffix rule) of
 * Stg_actor_anim_then_return_to_chase, the same body; two copies per unit in st13 and st1a. */
void Stg_actor_anim_then_return_to_chase_b(StgRec *record) {
    if (record->fA7 != 0) {
        Stg_actor_return_to_chase((u8 *)record);
        return;
    }
    Actor_anim_tick_b(record);
}

/* Calls Stg_actor_charge_until_anim_end when state == 0, else Stg_actor_turn_until_anim_end. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_d(StgRec *record) {
    if (record->state == 0) {
        Stg_actor_charge_until_anim_end(record);
    } else {
        Stg_actor_turn_until_anim_end(record);
    }
}

/* When fA7 != 0: Actor_anim_select_yaw_pose(rec, 0xA, 0), the word at +0x510 = 0, the halfword at +0x51A = 0x20
 * if rand() & 1 else -0x20, state++, and return. Otherwise Actor_anim_tick_b, then Actor_move_by_heading(rec,
 * f44, f46, f48). */
void Stg_actor_charge_until_anim_end(StgRec *record) {
    if (record->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)record, 0xA, 0);
        ((St1aActorRec *)record)->work.f30 = 0;
        /* matching form: the store is written in each arm (a ?: or a local for the value moves the registers) */
        if (rand() & 1) {
            *(s16 *)((u8 *)record + 0x51A) = 0x20; /* PS1-layout */
        } else {
            *(s16 *)((u8 *)record + 0x51A) = -0x20; /* PS1-layout */
        }
        record->state += 1;
        return;
    }
    Actor_anim_tick_b(record);
    Actor_move_by_heading((u8 *)record, (s32)record->vel_x, (s32)record->vel_y, (s32)record->vel_z);
}

/* When fA7 != 0: Stg_actor_enter_phase1_clip_0F(rec). Otherwise f56 = (f56 + the halfword at +0x51A) & 0xFFF and
 * Actor_anim_tick_b(rec). */
void Stg_actor_turn_until_anim_end(StgRec *r) {
    if (r->fA7 != 0) {
        Stg_actor_enter_phase1_clip_0F(r);
        return;
    }
    r->f56 = ((u16)r->f56 + *(u16 *)((u8 *)r + 0x51A) /* PS1-layout */) & 0xFFF;
    Actor_anim_tick_b(r);
}

/* Runs the state handler of a stage record: calls the function that the table St1a_fall_and_recover_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, St1a_fall_and_recover_states[obj->state])(obj);
}

/* When (s8)f74 == 0: Sound_queue_command_at(0x1BC, pos). If f6E == 0, Pool_take_small_effect()'s record, when not
 * NULL, gets kind = 5, f2 = 0x80, f3 = 0 and f38 = pos; then Stage_pickup_drop_first(rec, pos), f08 = 2, f09
 * = 0, state = 0 and return. If f6E != 0, Actor_anim_select_yaw_pose(rec, 0xC, 0), state++ and return. When f74
 * is nonzero, f74 = 1, Actor_move_by_heading(rec, f44, f46, f48), f46 += f4E and Actor_anim_tick_b(rec). */
void Stg_fall_arc_then_check_life(StgRec *r) {
    StgFx *fx;

    if ((s8)r->f74 == 0) {
        Sound_queue_command_at(0x1BC, &r->pos);
        if (r->f6E == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0;
                fx->pos = r->pos;
            }
            Stage_pickup_drop_first(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        Actor_anim_select_yaw_pose((u8 *)r, 0xC, 0);
        r->state++;
        return;
    }
    r->f74 = 1;
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16)r->vel_y + r->accel_y;
    Actor_anim_tick_b((u8 *)r);
}

/* Sub-state 1 of the chaser's knocked-down phase (St1a_fall_and_recover_states[1]; 0 Stg_fall_arc_then_check_life, 2 Stg_actor_get_up_turn_then_chase).
 * If fA7 is nonzero, calls Actor_anim_select_yaw_pose(rec, 0xD, 0) and adds 1 to its state byte; otherwise calls Actor_anim_tick_b(rec). */
void Stg_actor_wait_anim_end_start_clip_0D(StgRec *rec) {
    if (rec->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0xD, 0);
        rec->state = rec->state + 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* Sub-state 2 of the chaser's knocked-down phase (St1a_fall_and_recover_states[2]), after Stg_actor_wait_anim_end_start_clip_0D: when the
 * get-up clip ends (fA7 set) turns the heading f56 a quarter turn (-0x400) and goes back to the chase
 * (Stg_actor_return_to_chase); until then it only ticks the animation (Actor_anim_tick_b). */
void Stg_actor_get_up_turn_then_chase(StgRec *rec) {
    if (rec->fA7 != 0) {
        rec->f56 -= 0x400;
        Stg_actor_return_to_chase((u8 *) rec);
        return;
    }
    Actor_anim_tick_b(rec);
}

/* When fAD != anim_id: Actor_anim_select_yaw_pose(rec, anim_id, fA4) and state++. Otherwise Actor_anim_tick_b(rec). */
void Stg_actor_set_anim_keep_frame(StgRec *rec, s32 anim_id) {
    if (rec->prev_anim_id != anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, anim_id, rec->fA4);
        rec->state = rec->state + 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* Actor_anim_select_yaw_pose(rec, 0xF, 0); the halfword at +0x514 = 0x3C; f44 = 0x200; f46 = 0; f4E = 0; f09 =
 * 1; state = 0. */
void Stg_actor_enter_phase1_clip_0F(void *record) {
    StgRec *r = (StgRec *)record;

    Actor_anim_select_yaw_pose((u8 *)r, 0xF, 0);
    ((St1aActorRec *)r)->work.step_wait = 0x3C;
    r->vel_x = 0x200;
    r->vel_y = 0;
    r->accel_y = 0;
    r->f09 = 1;
    r->state = 0;
}

/* Clears the chaser tail halfword work.f36 (+0x516), then calls Stg_actor_enter_phase1_clip_0F on the same chaser record. */
void Stg_actor_return_to_chase(u8 *record_bytes) {
    ((St1aActorRec *)record_bytes)->work.action_wait = 0;
    Stg_actor_enter_phase1_clip_0F(record_bytes);
}

/* Enters phase 2 (f09 = 2; the twin of Stg_actor_enter_phase1_clip_0F, which enters phase 1): Actor_anim_select_yaw_pose(rec, 1, 0) (clip 1); the halfword at
 * +0x514 = 0x78; f44 = 0x100; f46 = 0; f4E = 0; f09 = 2;
 * state = 0. */
void Stg_actor_enter_phase2_clip_01(StgRec *record) {
    Actor_anim_select_yaw_pose((u8 *)record, 1, 0);
    ((St1aActorRec *)record)->work.step_wait = 0x78;
    record->vel_x = 0x100;
    record->vel_y = 0;
    record->accel_y = 0;
    record->f09 = 2;
    record->state = 0;
}

/* Actor_anim_select_yaw_pose(rec, 6, 0); f44 = 0; f46 = 0; f4E = 0; f09 = 4; state = 0. */
void Stg_actor_start_spark_attack(StgRec *record) {
    Actor_anim_select_yaw_pose((u8 *)record, 6, 0);
    record->vel_x = 0;
    record->vel_y = 0;
    record->accel_y = 0;
    record->f09 = 4;
    record->state = 0;
}

/* Actor_anim_select_yaw_pose(rec, 9, 0); the halfword at +0x516 = 0x3C; f44 = 0x400; f46 = 0; f4E = 0; the word
 * at +0x510 = byte +0xA of the f02 table record (Stage_class_40_kind_table) | 0x01000000; Sound_queue_command_at(0x1B9,
 * pos); f09 = 5; state = 0. */
void Stg_actor_start_charge(StgRec *r) {
    s32 flags;

    Actor_anim_select_yaw_pose((u8 *)r, 9, 0);
    flags = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[0xA];
    ((St1aActorRec *)r)->work.action_wait = 0x3C;
    r->vel_x = 0x400;
    r->vel_y = 0;
    r->accel_y = 0;
    ((St1aActorRec *)r)->work.f30 = flags | 0x01000000;
    Sound_queue_command_at(0x1B9, &r->pos);
    r->f09 = 5;
    r->state = 0;
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_class40_free_78F0(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

/* Two message-script tracks of one record (PS1-layout): script pointer, position, frames left. */
typedef struct {
    u32 tab0;       /* 0x00 */
    u32 tab1;       /* 0x04 */
    s8 pos0;        /* 0x08 */
    s8 wait0;       /* 0x09 */
    s8 pos1;        /* 0x0A */
    s8 wait1;       /* 0x0B */
} StgScriptPair;
PS1_LAYOUT(StgScriptPair, 0xC);

/* Starts script track 0 of the owner's track pair (MainGate_step_kind_13_script_pair runs it): position and wait 0, script =
 * St1a_script_track_0_scripts_b[script]. Called by the owner's stage handlers. */
void St1a_start_script_track_0_b(StgRec *owner, s32 script) {
    StgScriptPair *tracks = (StgScriptPair *)owner;

    tracks->pos0 = 0;
    tracks->tab0 = St1a_script_track_0_scripts_b[script];
    tracks->wait0 = 0;
}

extern u32 St1a_script_track_1_scripts_b[];

/* Starts script track 1 of the owner's track pair, as St1a_start_script_track_0_b does track 0: position and wait 0,
 * script = St1a_script_track_1_scripts_b[script]. */
void St1a_start_script_track_1_b(void *owner, s32 script) {
    StgScriptPair *tracks = (StgScriptPair *)owner;

    tracks->pos1 = 0;
    tracks->tab1 = St1a_script_track_1_scripts_b[script];
    tracks->wait1 = 0;
}

/* Runs two script tracks of tracks (script pointer, position, wait count). For each track, when its
 * wait is 0 and the script byte at its position is not 0x7E: if the byte is 0x7F the position is
 * reset to 0 first (the byte at the new position is not rechecked); then Model_rows_copy_with_delta(rec's f88,
 * 0xE000D for track 0 / 0x10000F for track 1, Math_pack_divmod_scaled(byte, 0x3E, 0x3A, 4)) is called, the
 * wait becomes the next script byte and the position advances by 2. When the wait is nonzero it is
 * decremented instead. */
void MainGate_step_kind_13_script_pair(StgRec *record, s32 cur) {
    StgScriptPair *tracks = PS1_P(StgScriptPair, cur);

    if (tracks->wait0 == 0) {
        if (PS1_P(s8, tracks->tab0)[tracks->pos0] != 0x7E) {
            if (PS1_P(s8, tracks->tab0)[tracks->pos0] == 0x7F) {
                tracks->pos0 = 0;
            }
            Model_rows_copy_with_delta(record->f88, 0xE000D, Math_pack_divmod_scaled(PS1_P(s8, tracks->tab0)[tracks->pos0], 0x3E, 0x3A, 4));
            tracks->wait0 = PS1_P(u8, tracks->tab0)[tracks->pos0 + 1];
            tracks->pos0 = tracks->pos0 + 2;
        }
    } else {
        tracks->wait0 = tracks->wait0 - 1;
    }
    if (tracks->wait1 == 0) {
        if (PS1_P(s8, tracks->tab1)[tracks->pos1] != 0x7E) {
            if (PS1_P(s8, tracks->tab1)[tracks->pos1] == 0x7F) {
                tracks->pos1 = 0;
            }
            Model_rows_copy_with_delta(record->f88, 0x10000F, Math_pack_divmod_scaled(PS1_P(s8, tracks->tab1)[tracks->pos1], 0x3E, 0x3A, 4));
            tracks->wait1 = PS1_P(u8, tracks->tab1)[tracks->pos1 + 1];
            tracks->pos1 = tracks->pos1 + 2;
        }
    } else {
        tracks->wait1 = tracks->wait1 - 1;
    }
}

/* Shared set-up of a stage record: f00 mask 0x02, Table_lookup_entry_stage(record, 0), scale 0x200 (an eighth of
 * 0x1000) on all three axes, colour 0x4210, f78 = 0. Called by St1a_actor_init_with_owner and
 * St1a_init_actor_owner_states. [M43] `owner` is never read: this asm sets a1 to 0 for Table_lookup_entry_stage
 * before any read of it, and both callers' asm still holds their own incoming owner in a1 at the jal. */
void St1a_init_record_eighth_scale(StgRec *record, void *owner) {
    record->f00 |= 2;
    Table_lookup_entry_stage((u8 *)record, 0);
    record->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(record, 0x200, 0); /* the original writes the word with colour 0, then the colour */
    record->f15E = 0x4210;
    record->f78 = 0;
}

/* Initializes a record through St1a_init_record_eighth_scale, advances its phase byte f08,
 * then passes the record and owner to MainGate_step_kind_13_scene_indexed_mode. Used as a two-argument
 * stage handler; the initializer may change f08 before the increment. */
void St1a_actor_init_with_owner(void *record, void *owner) {
    StgRec *rec = (StgRec *)record;

    St1a_init_record_eighth_scale(rec, owner);
    rec->f08++;
    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
}

/* Starts both script tracks and animation 0x11 on entry.
 * Advances the actor to its next cue. */
void MainGate_begin_actor_anim_11_tracks(StgRec *actor, StgRec *tracks) {
    if (actor->f09 == 0) {
        St1a_start_script_track_0_b(tracks, 0);
        St1a_start_script_track_1_b(tracks, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, 0x11, 0);
        actor->f09++;
    }
}
