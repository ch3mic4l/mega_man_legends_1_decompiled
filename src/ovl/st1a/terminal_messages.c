#include "common.h"
#include "nearobj.h"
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
#include "ovl/stganim.h"
#include "gte.h"
#include "ovl/st1a_decls.h"
extern u8 D_800B526D[]; /* an array here (one shared address register); title_sequence.c reads it as a byte */

/* Opens the south terminal menu. If the text sets flag 0x56,
 * runs the timed screen effect and signals the shutter to open. */
void MainGate_step_south_terminal(StgFx *terminal) {
    switch (((StgRec *)terminal)->f09) {
    case 0:
        if (Sce_flag_test(0x56) != 0) {
            ((StgRec *)terminal)->f08 = 1;
        } else {
            ((StgRec *)terminal)->f09 += 1;
        }
        return;
    case 1:
        if (D_800C1C8A[0] & 0x40) {
            ((StgRec *)terminal)->f09 += 1;
        }
        return;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 1);
            D_800C1C8A[0] &= 0xFFBF;
            D_800B526D[0] |= 0x40;
            ((StgRec *)terminal)->f09 += 1;
        }
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x56) != 0) {
                Sound_queue_command(0x208, 0, 0);
                ((StgRec *)terminal)->state = 0;
                ((StgRec *)terminal)->f1C = 0;
                ((StgRec *)terminal)->f09 += 1;
            } else {
                D_800B526D[0] &= 0xBF;
                ((StgRec *)terminal)->f09 = 1;
            }
        }
        return;
    case 4:
        if (MainGate_step_terminal_screen_effect((StgRec *)terminal) != 0) {
            Sound_queue_command(0x209, 0, 0);
            ((StgRec *)terminal)->f09 += 1;
        }
        return;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C1C8C[0] = 1;
            Moji_start_stage_message(0, 0x1D);
            ((StgRec *)terminal)->f09 += 1;
        }
        return;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)terminal)->f08 = 1;
        }
        return;
    }
}

typedef struct { u8 b[4]; } StgBlob4; /* alignment 1: the copy is a lwl/lwr/swl/swr pair */
extern StgBlob4 St1a_flag_35_trigger_box; /* the rodata word 0x0104FEFE (INCLUDE_RODATA below) */
s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect);

/* Sets trigger mask 1 after flag 0x35 or entry into the rectangle.
 * Entry before flag 0x35 also sets scene flag 0x604. */
void MainGate_step_flag_35_or_bounds_trigger(StgFx *trigger) {
    StgBlob4 player_bounds = St1a_flag_35_trigger_box;

    if (Sce_flag_test(0x35) == 0) {
        if (Stg_player_in_box((StgRec *)trigger, &player_bounds) == 0) {
            return;
        }
        Sce_flag_set(0x604);
    }
    D_800C1C8A[0] |= 1;
    ((StgRec *)trigger)->f08 = 1;
}

extern StgBlob4 St1a_message_1B_box; /* the rodata word copied to rect (INCLUDE_RODATA below) */

/* Shows message 0x1B when the player stays in its rectangle.
 * Flag 0x6D records that the message has been shown. */
void MainGate_show_message_1B_in_bounds(StgFx *trigger) {
    StgBlob4 player_bounds = St1a_message_1B_box;

    switch (((StgRec *)trigger)->f09) {
    case 0:
        if (Sce_flag_test(0x6D) != 0) {
            ((StgRec *)trigger)->f08 = 1;
        } else if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
            ((StgRec *)trigger)->f09 += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
                ((StgRec *)trigger)->f09 += 1;
            } else {
                ((StgRec *)trigger)->f09 = 0;
            }
        }
        return;
    case 2:
        Moji_start_stage_message(0, 0x1B);
        D_800B526D[0] |= 0x40;
        Sce_flag_set(0x6D);
        ((StgRec *)trigger)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)trigger)->f08 = 1;
        }
        return;
    }
}

extern StgBlob4 St1a_box_message_06_box; /* the rodata word copied to rect (INCLUDE_RODATA below) */

/* Requests stage message entry 0x06 in slot 4 when the player stays
 * inside the box and the slot is free. Ends after the message or when
 * flag 0x56 or the handled bit is set. */
void MainGate_step_box_message_06(StgFx *trigger) {
    StgBlob4 player_bounds = St1a_box_message_06_box;

    switch (((StgRec *)trigger)->f09) {
    case 0:
        if ((D_800C1C8A[0] & 8) || (Sce_flag_test(0x56) != 0)) {
            D_800C1C8A[0] |= 8;
            ((StgRec *)trigger)->f08 = 1;
        } else if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
            ((StgRec *)trigger)->f09 += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
                ((StgRec *)trigger)->f09 += 1;
            } else {
                ((StgRec *)trigger)->f09 = 0;
            }
        }
        return;
    case 2:
        Moji_start_stage_message(4, 6);
        D_800C1C8A[0] |= 8;
        ((StgRec *)trigger)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)trigger)->f08 = 1;
        }
        return;
    }
}

extern StgBlob4 St1a_box_message_08_box; /* the rodata word copied to rect (INCLUDE_RODATA below) */

/* Requests stage message entry 0x08 in slot 4 when the player stays
 * inside the box and the slot is free. Ends after the message or when
 * flag 0x56 or the handled bit is set. */
void MainGate_step_box_message_08(StgFx *trigger) {
    StgBlob4 player_bounds = St1a_box_message_08_box;

    switch (((StgRec *)trigger)->f09) {
    case 0:
        if ((D_800C1C8A[0] & 0x10) || (Sce_flag_test(0x56) != 0)) {
            D_800C1C8A[0] |= 0x10;
            ((StgRec *)trigger)->f08 = 1;
        } else if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
            ((StgRec *)trigger)->f09 += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
                ((StgRec *)trigger)->f09 += 1;
            } else {
                ((StgRec *)trigger)->f09 = 0;
            }
        }
        return;
    case 2:
        Moji_start_stage_message(4, 8);
        D_800C1C8A[0] |= 0x10;
        ((StgRec *)trigger)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)trigger)->f08 = 1;
        }
        return;
    }
}

extern StgBlob4 St1a_box_message_07_box; /* rodata word, copied to the stack like St1a_flag_35_trigger_box */

/* Requests stage message entry 0x07 in slot 4 when the player stays
 * inside the box and the slot is free. Ends after the message or when
 * flag 0x56 or the handled bit is set. Also sets handled bit 0x04 when flag 0x56 is set. */
void MainGate_step_box_message_07(StgFx *trigger) {
    StgBlob4 player_bounds = St1a_box_message_07_box;

    switch (((StgRec *)trigger)->f09) {
    case 0:
        if (!(D_800C1C8A[0] & 0x20)) {
            if (Sce_flag_test(0x56) != 0) {
                D_800C1C8A[0] |= 0x24;
                ((StgRec *)trigger)->f08 = 1;
                return;
            }
            if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
                ((StgRec *)trigger)->f09 += 1;
            }
        } else {
            ((StgRec *)trigger)->f08 = 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x00800000)) {
            if (Stg_player_in_box((StgRec *)trigger, &player_bounds) != 0) {
                ((StgRec *)trigger)->f09 += 1;
            } else {
                ((StgRec *)trigger)->f09 = 0;
            }
        }
        return;
    case 2:
        Moji_start_stage_message(4, 7);
        D_800C1C8A[0] |= 0x20;
        ((StgRec *)trigger)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x00800000)) {
            ((StgRec *)trigger)->f08 = 1;
        }
        return;
    }
}

/* Sets f08 of fx to 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgFx *fx) {
    fx->f08 = 1;
}

/* Whether the player (Player_work_pos, D_800B51C8: x and z, 512 units to the cell) is inside the box the four bytes of the blob describe, in cells: the player's cell minus the signed low corner
 * (b[0] for x, b[1] for z), taken as 16 bits, is below the extent (b[2] for x, b[3] for z). The z test runs only when the x test passes; returns 1 for inside, else 0; rec is not used. */
/* FAKEMATCH(narrow-latch, edited body): cell_x and cell_z are register-only s8 copies of a signed halfword >> 9, range -64..63 (P-Q1, 2026-11-29): the asm folds them into `sll 16; sra 25` and never loads or stores a byte for them. Functest st1a_Stg_player_in_box retained (cells -64, 0, 63 against corners -128, 0, 127). */
s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
    s8 cell_x = Player_work_pos[0] >> 9;

    if ((u16)(cell_x - (s8)rect->b[0]) < rect->b[2]) {
        s8 cell_z = D_800B51C8[0] >> 9; /* s8 as cell_x: an s32 local moves the shift pair (7 lines differ) */

        if ((u16)(cell_z - (s8)rect->b[1]) < rect->b[3]) {
            return 1;
        }
    }
    return 0;
}

/* Repeats the positional screen effect while the south terminal opens the shutter.
 * Returns 1 when the effect is idle and at least 0x5A ticks have elapsed. */
s32 MainGate_step_terminal_screen_effect(StgRec *terminal) {
    s32 result;
    u32 state;

    state = terminal->state;
    result = 0;
    switch (state) {
    case 0:
        Camera_set_shake_from_distance(4, 0x200, 0x400, (s16 *)Player_work_pos);
        terminal->state = terminal->state + 1;
        break;
    case 1:
        if (D_800A395F == 0) {
            if ((u32)terminal->f1C >= 0x5AU) {
                result = 1;
            } else {
                terminal->state = 0;
            }
        }
        break;
    }
    terminal->f1C = terminal->f1C + 1;
    return result;
}

/* Walks i from 0x1F down to 0 calling Pool_take_classE0_object_at(i); for the first non-NULL result sets its
 * flag to 1 and kind to 0 and stops. Then (always) calls Pool_defer_classC0_free(object). */
void Stg_take_top_classE0_slot_and_free(ObjHdr *object) {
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
    Pool_defer_classC0_free((u8 *)object);
}

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/terminal_messages", St1a_flag_35_trigger_box);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/terminal_messages", St1a_message_1B_box);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/terminal_messages", St1a_box_message_06_box);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/terminal_messages", St1a_box_message_08_box);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/terminal_messages", St1a_box_message_07_box);
