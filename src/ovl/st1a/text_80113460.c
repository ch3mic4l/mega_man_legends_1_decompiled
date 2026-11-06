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
/* Per-tick handler: copies pos, fix and rot to pos2, fix2 and rot2 and fAC to fAD, then switches
 * on f09 (0 to 16). Cases test byte +9 and the word at +0x10 of scene, restart message scripts
 * (func_80114478 / func_801144A0), sometimes set fAC and cursor's f02 = 0, and advance f09.
 * Afterwards, always: func_801144C8, then func_800322A8(rec, fAC, f02) if fAC != fAD, else
 * func_80032488, then func_8002C8CC(rec, 0x32, 0x200, 0) when byte +0x12 of cursor is nonzero. */
void func_80113460(StgRec *record, void *scene, void *cursor_data) {
    StgInitA *cursor = (StgInitA *)cursor_data;
    u8 anim; /* unsigned copy of fAC: the original loads it with lbu (the field is s8); widening it to u32 or s32 changes 1 line */

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    record->fAD = record->fAC;
    switch (record->f09) {
    case 0:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 9 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->f09++;
        }
        break;
    case 1:
        if (((u8 *)scene)[9] == 9) { /* PS1-layout */
            switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
            case 0xA:
                func_801144A0(record, (StgInitB *)cursor, 0x11);
                break;
            case 0x14:
                func_801144A0(record, (StgInitB *)cursor, 1);
                break;
            case 0x3C:
                func_801144A0(record, (StgInitB *)cursor, 0x11);
                break;
            case 0x64:
                func_801144A0(record, (StgInitB *)cursor, 1);
                break;
            }
        } else if (((u8 *)scene)[9] == 0xC && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            func_80114478(record, cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 0);
        } else if (((u8 *)scene)[9] == 0xE && *(s32 *)((u8 *)scene + 0x10) == 0x12C) { /* PS1-layout */
            func_80114478(record, cursor, 0xE);
            func_801144A0(record, (StgInitB *)cursor, 0x12);
            record->fAC = 0x11;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 2:
        if (((u8 *)scene)[9] == 0xF && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            func_80114478(record, cursor, 3);
            func_801144A0(record, (StgInitB *)cursor, 1);
            record->fAC = 0x12;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 3:
        if (((u8 *)scene)[9] == 0xF) { /* PS1-layout */
            switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
            case 0x28:
            case 5:
                func_801144A0(record, (StgInitB *)cursor, 0x11);
                break;
            case 0x14:
            case 0x50:
                func_801144A0(record, (StgInitB *)cursor, 1);
                break;
            }
        } else if (((u8 *)scene)[9] == 0x11 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            func_80114478(record, cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 3);
            record->f09++;
        }
        if (record->fA7 != -1) {
            func_8002FEA4((u8 *)record, 0x2A, 0, 0);
        }
        break;
    case 4:
        if (((u8 *)scene)[9] == 0x11) { /* PS1-layout */
            if (*(s32 *)((u8 *)scene + 0x10) == 0xA) { /* PS1-layout */
                func_80114478(record, cursor, 0xF);
            } else if (*(s32 *)((u8 *)scene + 0x10) == 0x1E) { /* PS1-layout */
                func_80114478(record, cursor, 4);
                func_801144A0(record, (StgInitB *)cursor, 4);
                record->fAC = 0x14;
                cursor->f02 = 0;
            }
        } else if (((u8 *)scene)[9] == 0x12 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->f56 = 0x700;
            func_80114478(record, cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 2);
            record->f09++;
        }
        break;
    case 5:
        if (((u8 *)scene)[9] == 0x13 && *(s32 *)((u8 *)scene + 0x10) == 0xA) { /* PS1-layout */
            func_80114478(record, cursor, 5);
            func_801144A0(record, (StgInitB *)cursor, 4);
            record->fAC = 0x15;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 6:
        if (((u8 *)scene)[9] == 0x13) { /* PS1-layout */
            switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
            case 0xF:
                func_801144A0(record, (StgInitB *)cursor, 0x13);
                break;
            case 0x1E:
                func_801144A0(record, (StgInitB *)cursor, 2);
                break;
            case 0x28:
                func_801144A0(record, (StgInitB *)cursor, 0x13);
                break;
            case 0x37:
                func_801144A0(record, (StgInitB *)cursor, 2);
                break;
            case 0x50:
                func_801144A0(record, (StgInitB *)cursor, 0x13);
                break;
            case 0x78:
                func_801144A0(record, (StgInitB *)cursor, 2);
                break;
            }
        } else if (((u8 *)scene)[9] == 0x15 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            func_80114478(record, cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 2);
            record->fAC = 0x16;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 7:
        if (((u8 *)scene)[9] == 0x15 && *(s32 *)((u8 *)scene + 0x10) == 0xA) { /* PS1-layout */
            func_80114478(record, cursor, 0xE);
            func_801144A0(record, (StgInitB *)cursor, 0x13);
        }
        if (record->fA4 == 0xE) {
            record->fAC = 0x16;
            record->fAD = 0xFF;
            cursor->f02 = 0xE;
            record->f09++;
        }
        break;
    case 8:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 0x15) { /* PS1-layout */
            switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
            case 0x32:
                func_80114478(record, cursor, 3);
                func_801144A0(record, (StgInitB *)cursor, 0x15);
                break;
            case 0x46:
                func_80114478(record, cursor, 0x11);
                func_801144A0(record, (StgInitB *)cursor, 0x16);
                cursor->f02 = 0xE;
                record->f09++;
                break;
            }
        }
        break;
    case 9:
        if (((u8 *)scene)[9] == 0x15 && *(s32 *)((u8 *)scene + 0x10) == 0x78) { /* PS1-layout */
            func_80114478(record, cursor, 7);
            func_801144A0(record, (StgInitB *)cursor, 5);
        } else if (((u8 *)scene)[9] == 0x16 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->fAC = 0x17;
            cursor->f02 = 0;
            func_80114478(record, cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 6);
            record->f09++;
        }
        break;
    case 10:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 0x17 && *(s32 *)((u8 *)scene + 0x10) == 0x69) { /* PS1-layout */
            func_801144A0(record, (StgInitB *)cursor, 0x11);
            record->f09++;
        }
        break;
    case 11:
        if (record->fA4 == 8) {
            record->fAC = 0x17;
            record->fAD = 0xFF;
            cursor->f02 = 8;
            func_801144A0(record, (StgInitB *)cursor, 6);
            record->f09++;
        }
        break;
    case 12:
        record->fAD = 0xFF;
        switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
        case 0x78:
            func_801144A0(record, (StgInitB *)cursor, 0x11);
            break;
        case 0xBE:
            func_801144A0(record, (StgInitB *)cursor, 6);
            break;
        case 0xD2:
            func_801144A0(record, (StgInitB *)cursor, 0x11);
            break;
        case 0x104:
            func_801144A0(record, (StgInitB *)cursor, 6);
            break;
        case 0x118:
            func_80114478(record, cursor, 8);
            func_801144A0(record, (StgInitB *)cursor, 0x17);
            record->f09++;
            break;
        }
        break;
    case 13:
        if (((u8 *)scene)[9] == 0x17 && *(s32 *)((u8 *)scene + 0x10) == 0x122) { /* PS1-layout */
            func_801144A0(record, (StgInitB *)cursor, 7);
        } else if (((u8 *)scene)[9] == 0x18 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->fAC = 0x18;
            cursor->f02 = 0;
            record->f108 = 0x14;
            record->f114 = 0x15;
            func_80114478(record, cursor, 9);
            func_801144A0(record, (StgInitB *)cursor, 9);
            record->f09++;
        }
        break;
    case 14:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 0x19 && *(s32 *)((u8 *)scene + 0x10) == 5) { /* PS1-layout */
            record->f09++;
        }
        break;
    case 15:
        if (((u8 *)scene)[9] == 0x1D && *(s32 *)((u8 *)scene + 0x10) == 5) { /* PS1-layout */
            record->fAC = 0x19;
            cursor->f02 = 0;
            func_80114478(record, cursor, 0xA);
            func_801144A0(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 16:
        if (((u8 *)scene)[9] == 0x20) { /* PS1-layout */
            switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
            case 0x1E:
                record->fAC = 0x1A;
                cursor->f02 = 0;
                func_80114478(record, cursor, 0x12);
                func_801144A0(record, (StgInitB *)cursor, 0x18);
                break;
            case 0x3C:
                func_801144A0(record, (StgInitB *)cursor, 0x18);
                break;
            case 0x28:
            case 0x55:
                func_801144A0(record, (StgInitB *)cursor, 0xB);
                break;
            }
        }
        break;
    }
    func_801144C8((u8 *)record, cursor);
    anim = record->fAC;
    if (anim != record->fAD) {
        func_800322A8((u8 *)record, (s32)anim, (s32)cursor->f02);
    } else {
        func_80032488(record);
    }
    if (((u8 *)cursor)[0x12] != 0) { /* PS1-layout */
        func_8002C8CC((u8 *)record, 0x32, 0x200, 0);
    }
}

/* The message cursor record of this handler (PS1-layout): the animation id to start at +2 and a flag byte at +0x12. */
typedef struct {
    u8 pad0[0x2];
    s16 f02;        /* 0x02 */
    u8 pad4[0xE];
    u8 f12;         /* 0x12 */
    u8 pad13;
} StgMsgCur;
PS1_LAYOUT(StgMsgCur, 0x14);

/* Init step of an st1a stage object (caller not visible in C): sets the record up (flag 2, func_8002F9C4, the f158 group, f15E = 0x4210, animation 0x1A, f108 and f114),
 * starts the message cursor (f12 = 1, f02 = 0), runs the three sub-record initialisers (func_80114478 with 0xB, func_801144A0 with 0xC, func_801144C8), clears f09, state and f0B,
 * advances f08 and starts the animation at the cursor's f02. */
#ifdef NON_MATCHING
void func_80113E04(StgRec *record, void *unused, void *cursor_data) {
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;

    record->f00 |= 2;
    func_8002F9C4((u8 *)record, 0);
    record->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)record + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    record->f15E = 0x4210;
    record->fAC = 0x1A;
    record->fAD = 0xFF;
    record->f78 = 0;
    cursor->f12 = 1;
    cursor->f02 = 0;
    record->f108 = 0x14;
    record->f114 = 0x15;
    func_80114478(record, (StgInitA *)cursor, 0xB);
    func_801144A0(record, (StgInitB *)cursor, 0xC);
    func_801144C8((u8 *)record, cursor);
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f08++;
    func_800322A8((u8 *)record, *(u8 *)&record->fAC /* lbu: fAC is s8 */, cursor->f02);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80113E04);
#endif

/* Per-tick handler like func_80113460 (same motion copy, switch on f09 for 0 to 17, same message
 * scripts). Cases 14, 15 and 16 call func_8002FEA4(rec, 0x200, 0, 0) every tick. Afterwards,
 * always func_801144C8, the animation call as in func_80113460, and func_8002C8CC(rec, 0x32,
 * 0x200, 0) when cursor's f12 is nonzero. */
void func_80113EE8(StgRec *record, void *scene, void *cursor_data) {
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;
    u8 anim; /* unsigned copy of fAC: the original loads it with lbu (the field is s8) */

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    record->fAD = record->fAC;
    switch (record->f09) {
    case 0:
        if (((u8 *)scene)[9] == 5 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->fAC = 0x1B;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 1:
        if (((u8 *)scene)[9] == 6 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->fAC = 0x1C;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 2:
        if (((u8 *)scene)[9] == 6 && *(s32 *)((u8 *)scene + 0x10) == 0xA0) { /* PS1-layout */
            record->fAC = 0x1D;
            func_80114478(record, (StgInitA *)cursor, 0x13);
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 3:
        if (record->fA7 == -1) {
            func_801144A0(record, (StgInitB *)cursor, 0xD);
            record->f09++;
        }
        break;
    case 4:
        record->fAC = 0x1E;
        cursor->f02 = 0;
        record->f09++;
        break;
    case 5:
        if (((u8 *)scene)[9] == 6) { /* PS1-layout */
            switch (*(s32 *)((u8 *)scene + 0x10)) { /* PS1-layout */
            /* the arms repeat their calls and keep this case order (0xFA before 0x113): a fall-through or shared tail changes the block layout */
            case 0xC8:
                func_80114478(record, (StgInitA *)cursor, 0x10);
                func_801144A0(record, (StgInitB *)cursor, 0x19);
                break;
            case 0xE6:
                func_80114478(record, (StgInitA *)cursor, 0xC);
                func_801144A0(record, (StgInitB *)cursor, 0xD);
                break;
            case 0xFA:
                func_801144A0(record, (StgInitB *)cursor, 0x19);
                break;
            case 0x113:
                func_801144A0(record, (StgInitB *)cursor, 0xD);
                break;
            }
        } else if (((u8 *)scene)[9] == 7 && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->fAC = 0x1F;
            cursor->f02 = 0;
            record->f108 = 4;
            record->f114 = 7;
            func_80114478(record, (StgInitA *)cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 4);
            record->f09++;
        }
        break;
    case 6:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 8 && *(s32 *)((u8 *)scene + 0x10) == 0xA) { /* PS1-layout */
            record->f09++;
        }
        break;
    case 7:
        if (*(s32 *)((u8 *)scene + 0x10) == 0x32) { /* PS1-layout */
            func_801144A0(record, (StgInitB *)cursor, 0x13);
        } else if (*(s32 *)((u8 *)scene + 0x10) == 0x41) { /* PS1-layout */
            func_801144A0(record, (StgInitB *)cursor, 4);
            record->f09++;
        }
        break;
    case 8:
        record->fAC = 0x20;
        cursor->f02 = 0;
        record->f09++;
        break;
    case 9:
        if (((u8 *)scene)[9] == 0xA && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->fAC = 0x21;
            cursor->f02 = 0;
            func_80114478(record, (StgInitA *)cursor, 0xD);
            func_801144A0(record, (StgInitB *)cursor, 0xE);
            record->f09++;
        }
        break;
    case 10:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 0xA) { /* PS1-layout */
            if (*(s32 *)((u8 *)scene + 0x10) == 0xA) { /* PS1-layout */
                func_80114478(record, (StgInitA *)cursor, 6);
                func_801144A0(record, (StgInitB *)cursor, 0x1A);
            } else if (*(s32 *)((u8 *)scene + 0x10) == 0x1E) { /* PS1-layout */
                func_801144A0(record, (StgInitB *)cursor, 0xF);
            } else if (*(s32 *)((u8 *)scene + 0x10) == 0x3C) { /* PS1-layout */
                func_801144A0(record, (StgInitB *)cursor, 0x1A);
                record->f09++;
            }
        }
        break;
    case 11:
        if (record->fA4 == 0xD) {
            record->fAC = 0x21;
            record->f114 = 0x16;
            cursor->f02 = 0xD;
            record->f09++;
        }
        break;
    case 12:
        record->fAD = 0xFF;
        if (((u8 *)scene)[9] == 0xA) { /* PS1-layout */
            if (*(s32 *)((u8 *)scene + 0x10) == 0x55) { /* PS1-layout */
                func_801144A0(record, (StgInitB *)cursor, 0xF);
                break;
            }
        }
        /* separate if (not an else of the 0xA test): the original reloads ((u8 *)scene)[9] here */
        if (((u8 *)scene)[9] == 0xB && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->f114 = 7;
            func_80114478(record, (StgInitA *)cursor, 2);
            func_801144A0(record, (StgInitB *)cursor, 0x10);
            record->f09++;
        }
        break;
    case 13:
        if (record->fA4 == 0x12) {
            record->f09++;
        }
        break;
    case 14:
        func_8002FEA4((u8 *)record, 0x200, 0, 0);
        if (record->fA7 == -1) {
            record->f09++;
        }
        break;
    case 15:
        func_8002FEA4((u8 *)record, 0x200, 0, 0);
        record->fAC = 1;
        cursor->f02 = 0;
        record->f09++;
        break;
    case 16:
        func_8002FEA4((u8 *)record, 0x200, 0, 0);
        if (record->fA4 == 3 || record->fA4 == 0xB) {
            func_8001A050(0x91, &((StgMove *)record)->pos);
        }
        if (((u8 *)scene)[9] == 0xC && *(s32 *)((u8 *)scene + 0x10) == 1) { /* PS1-layout */
            record->f09++;
        }
        break;
    case 17:
        break;
    }
    func_801144C8((u8 *)record, cursor);
    anim = record->fAC;
    if (anim != record->fAD) {
        func_800322A8((u8 *)record, (s32)anim, (s32)cursor->f02);
    } else {
        func_80032488(record);
    }
    if (cursor->f12 != 0) {
        func_8002C8CC((u8 *)record, 0x32, 0x200, 0);
    }
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = D_8013258C[script_index].
 * unused is unused. */
void func_80114478(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8013258C[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = D_801325DC[script_index].
 * unused is unused. */
void func_801144A0(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_801325DC[script_index];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);

/* Steps two script cursors of cur. For each, the script byte after the current index is read as
 * signed. When it is not 0x7E, the index becomes 0 if the byte is 0x7F, else it advances by one.
 * The byte at the new index is stored (fC / fF), and when it differs from the previous one (fD /
 * f10, compared as s8) func_8002D320(rec's f88, 0x110010 / 0x130012, func_8002D404(byte, 0x2A,
 * 0x33, 6)) is called. The previous byte is then updated. The first cursor uses f04, fE, the
 * second f08, f11. */
void func_801144C8(u8 *rec, void *cur) {
    StgRec *arg0 = (StgRec *)rec;
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx;
    s8 idx2;

    idx = arg1->fE;
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x2A, 0x33, 6));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x2A, 0x33, 6));
    }
    arg1->f10 = arg1->fF;
}

/* Steps the same two script cursors as func_801144C8 (stop at 0x7E, wrap to index 0 at 0x7F), but
 * instead of calling func_8002D320 it copies each new byte to fC and fD (first cursor) or fF and
 * f10 (second), and to the player record's f168 (first) or f169 (second), through D_800B51B0. */
void func_80114610(u8 *unused, void *cursor_data) {
    StgScriptCur *cur = (StgScriptCur *)cursor_data;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 idx; /* narrow s8 as the original's lb: an s32 index changes 11 lines and shrinks the function from 200 to 196 bytes */
    s8 idx2; /* narrow s8 as the original's lb: an s32 index changes 6 lines */
    u32 b;
    u32 b2; /* a second local for the second cursor: reusing b swaps v0/v1 in its index load (4 lines) */

    /* cur->f04 and cur->f08 are re-read at each use: caching either in a local changes 9-10 lines and shrinks the function from 200 to 196 bytes */
    idx = cur->fE;
    if (PS1_P(s8, cur->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cur->f04)[idx + 1] == 0x7F) {
            cur->fE = 0;
        } else {
            cur->fE = idx + 1;
        }
    }
    b = PS1_P(u8, cur->f04)[cur->fE];
    cur->fC = b;
    cur->fD = b;
    pl->f168 = b;
    /* cur->f08 is re-read at each use too: caching it in a local changes 9 lines and shrinks the function from 200 to 196 bytes */
    idx2 = cur->f11;
    if (PS1_P(s8, cur->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cur->f08)[idx2 + 1] == 0x7F) {
            cur->f11 = 0;
        } else {
            cur->f11 = idx2 + 1;
        }
    }
    b2 = PS1_P(u8, cur->f08)[cur->f11];
    cur->fF = b2;
    cur->f10 = b2;
    pl->f169 = b2;
}

/* Per-tick script of an actor driven by the scene record: saves pos/fix/rot and fAC, then steps state f08 (0..7), mostly on the scene
 * counter word (and in states 1 and 2 its byte +9), starting animations through func_80114B20 / func_80114B48. Ends with func_80114B70 and
 * func_800322A8 when the animation changed, else func_80032488.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit c932ec194 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801146D8(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgRec *rec = (StgRec *)h;
    u8 anim; /* matching: u8, the type of fAC (u32 or s32 changes 1 line) */
    u8 *sub_rec;
    SceneRec *scene = (SceneRec *)D_800C4C48;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->fAD = rec->fAC;
    sub_rec = rec->f4E0;
    switch (rec->f08) {
    case 0:
        func_80114A7C(rec, sub_rec);
        break;
    case 1:
        rec->fAD = 0xFF;
        if (scene->f09 == 0x1B && scene->f10 == 5) {
            func_80114B48(rec, (StgInitB *)sub_rec, 2);
            rec->f08++;
        }
        break;
    case 2:
        if (scene->f09 == 0x1B) {
            switch (scene->f10) {
            case 0x64:
                func_80114B20(rec, (StgInitA *)sub_rec, 1);
                /* fallthrough */
            case 0x1E:
                func_80114B48(rec, (StgInitB *)sub_rec, 2);
                break;
            case 0xD7:
                func_80114B20(rec, (StgInitA *)sub_rec, 0);
                /* fallthrough */
            case 0x32:
            case 0x14:
                func_80114B48(rec, (StgInitB *)sub_rec, 0);
                break;
            case 0x3C:
            case 0xFA:
                func_80114B20(rec, (StgInitA *)sub_rec, 3);
                break;
            }
        }
        if (scene->f09 == 0x1D && scene->f10 == 1) {
            func_80114B20(rec, (StgInitA *)sub_rec, 2);
            func_80114B48(rec, (StgInitB *)sub_rec, 1);
            rec->f08++;
        }
        break;
    case 3:
        if (scene->f10 == 0x19) {
            rec->fAC = 2;
            ((StgTabRec *)sub_rec)->f02 = 0;
            func_80114B48(rec, (StgInitB *)sub_rec, 3);
            rec->f08++;
        }
        break;
    case 4:
        if (rec->fA4 == 0xF) {
            ((StgTabRec *)sub_rec)->f02 = 0xF;
            rec->f08++;
        }
        break;
    case 5:
        rec->fAD = 0xFF;
        switch (scene->f10) {
        case 0x82:
            func_80114B48(rec, (StgInitB *)sub_rec, 3);
            rec->f08++;
            break;
        case 0x5F:
            func_80114B48(rec, (StgInitB *)sub_rec, 1);
            break;
        case 0x6E:
            func_80114B20(rec, (StgInitA *)sub_rec, 4);
            break;
        }
        break;
    case 6:
        switch (scene->f10) {
        case 0x91:
            func_80114B48(rec, (StgInitB *)sub_rec, 1);
            break;
        case 0xA0:
            func_80114B48(rec, (StgInitB *)sub_rec, 3);
            break;
        case 0xC6:
            func_80114B48(rec, (StgInitB *)sub_rec, 1);
            rec->f08++;
            break;
        case 0xF0:
            func_80114B20(rec, (StgInitA *)sub_rec, 4);
            break;
        }
        break;
    case 7:
        break;
    }
    func_80114B70(rec, sub_rec);
    anim = rec->fAC;
    if (anim != rec->fAD) {
        func_800322A8((u8 *)rec, (s32)anim, (s32)((StgTabRec *)sub_rec)->f02);
    } else {
        func_80032488(rec);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_801146D8);
#endif

/* Init step of a stage object, called from func_801146D8 in its f08 == 0 case: sets
 * bit 1 (mask 0x2) of f00, scale words (f158/f15C) to 0x200, fAC = 1, fAD = 0xFF, f78 = 0; clears
 * sub->f02 and primes the two message cursors in sub (the +0x4E0 sub-record) with
 * func_80114B20 / func_80114B48 entry 0; clears f09 and advances f08. */
#ifdef NON_MATCHING
void func_80114A7C(StgRec *rec, void *sub) {
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
    rec->fAC = 1;
    rec->f78 = 0;
    rec->fAD = 0xFF;
    ((StgInitA *)sub)->f02 = 0;
    func_80114B20(rec, (StgInitA *)sub, 0);
    func_80114B48(rec, (StgInitB *)sub, 0);
    rec->f09 = 0;
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114A7C);
#endif

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = D_801326B4[script_index].
 * unused is unused. */
void func_80114B20(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_801326B4[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = D_801326C8[script_index].
 * unused is unused. */
void func_80114B48(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_801326C8[script_index];
}

/* Steps the two script cursors of arg1 like func_801144C8, but the stop byte is 0x3F instead of
 * 0x7E (0x7F still wraps to 0) and func_8002D404 gets (byte, 0x33, 0x37, 5). A changed byte calls
 * func_8002D320(rec's f88, 0x110010 / 0x130012, ...). */
void func_80114B70(StgRec *arg0, void *arg1) {
    s8 idx;
    s8 next;
    u8 b;
    s8 idx2; /* second cursor in its own locals: sharing idx/next/b with the first changes the load scheduling */
    s8 next2;
    u8 b2;

    idx = (s8)((StgInitA *)arg1)->fE;
    next = (s8)PS1_P(u8, ((StgInitA *)arg1)->f04)[idx + 1];
    if (next != 0x3F) {
        if (next == 0x7F) {
            ((StgInitA *)arg1)->fE = 0;
        } else {
            ((StgInitA *)arg1)->fE = idx + 1;
        }
    }
    b = PS1_P(u8, ((StgInitA *)arg1)->f04)[(s8)((StgInitA *)arg1)->fE];
    ((StgInitA *)arg1)->fC = b;
    if ((s8)b != ((StgInitA *)arg1)->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)b, 0x33, 0x37, 5));
    }
    ((StgInitA *)arg1)->fD = (s8)((StgInitA *)arg1)->fC;
    idx2 = (s8)((StgInitB *)arg1)->f11;
    next2 = (s8)PS1_P(u8, ((StgInitB *)arg1)->f08)[idx2 + 1];
    if (next2 != 0x3F) {
        if (next2 == 0x7F) {
            ((StgInitB *)arg1)->f11 = 0;
        } else {
            ((StgInitB *)arg1)->f11 = idx2 + 1;
        }
    }
    b2 = PS1_P(u8, ((StgInitB *)arg1)->f08)[(s8)((StgInitB *)arg1)->f11];
    ((StgInitB *)arg1)->fF = b2;
    if ((s8)b2 != ((StgInitB *)arg1)->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)b2, 0x33, 0x37, 5));
    }
    ((StgInitB *)arg1)->f10 = (s8)((StgInitB *)arg1)->fF;
}

extern u32 D_801326D8[];
void func_80115828(u8 *rec, void *cur);

/* Per-tick handler: copies pos, fix and rot to pos2, fix2 and rot2 and fAC to fAD, then calls the
 * handler at D_801326D8[f08] with (rec, D_800C4C48, f4E0). Afterwards: func_80115828(rec, f4E0),
 * then func_800322A8(rec, fAC, f4E0's f02) if fAC != fAD, else func_80032488; and
 * func_8002C8CC(rec, 0x30, 0x200, 0) when byte +0x12 of f4E0 is nonzero.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit c932ec194 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80114CB8(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1; /* unsigned copy of fAC (the field is s8): widening it to u32 or s32 changes 1 listing line (the original loads it with lbu) */
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = arg0->f4E0;
    PS1_FN(StgFnArgs, D_801326D8[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_80115828((u8 *)arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) { /* PS1-layout: byte +0x12 of f4E0 through a byte pointer */
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114CB8);
#endif

/* Init step: f00 |= 2 (mask 0x02), func_8002F9C4(rec, 0), f158 = 0x02000200, the word over f15C
 * and f15E = 0x200 and then f15E = 0x4210, fAC = 1, f78 = 0, fAD = 0xFF. Clears the halfwords at
 * +0 and +2 and the byte at +0x12 of cursor, calls func_801157D8 and func_80115800 with index 0,
 * clears f09, state and f0B, and increments f08. */
#ifdef NON_MATCHING
void func_80114DD8(StgRec *record, void *unused, void *cursor) {
    record->f00 |= 2;
    func_8002F9C4((u8 *)record, NULL);
    record->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)record + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    record->f15E = 0x4210;
    record->fAC = 1;
    record->f78 = 0;
    record->fAD = 0xFF;
    *(s16 *)((u8 *)cursor + 0x0) = 0; /* PS1-layout */
    *(s16 *)((u8 *)cursor + 0x2) = 0; /* PS1-layout */
    *((u8 *)cursor + 0x12) = 0; /* PS1-layout */
    func_801157D8(record, cursor, 0);
    func_80115800(record, (StgInitB *)cursor, 0);
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f08 = (u8)(record->f08 + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114DD8);
#endif

/* The input record this handler reads (PS1-layout): a step byte at +9 and a word at +0x10. */
typedef struct {
    u8 pad0[9];
    u8 f09;         /* 0x09 */
    u8 pad0A[6];
    s32 f10;        /* 0x10 */
} StgMsgIn;
PS1_LAYOUT(StgMsgIn, 0x14);

/* Message-driven state handler: switches on f09 (0 to 21) and does nothing after the switch. Most
 * cases test byte +9 and the word at +0x10 of scene and, on a match, restart the cursor scripts of
 * cursor (func_801157D8 / func_80115800), set fAC and cursor's f02 = 0 and advance f09; some set fAD =
 * 0xFF first. Cases 7 to 9 add 0xA to pos.x (f1C = pos.x << 16); case 13 calls func_8002FEA4(rec,
 * 0xA4, 0, 0) when its test fails. */
void func_80114E90(StgRec *record, void *scene_data, void *cursor_data) {
    StgMsgIn *scene = (StgMsgIn *)scene_data;
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;

    switch (record->f09) {
    case 0:
        record->fAD = 0xFF;
        if (scene->f09 == 0 && scene->f10 == 0xA) {
            record->f09++;
        }
        break;
    case 1:
        if (scene->f09 == 1) {
            switch (scene->f10) {
            case 0x14:
                func_80115800(record, (StgInitB *)cursor, 0xB);
                record->fAC = 2;
                cursor->f02 = 0;
                break;
            case 0x2D:
                func_80115800(record, (StgInitB *)cursor, 0xB);
                break;
            case 0x41:
            case 0x28:
                func_80115800(record, (StgInitB *)cursor, 0);
                break;
            case 0x122:
                record->fAC = 3;
                cursor->f02 = 0;
                record->f09++;
                break;
            }
        }
        break;
    case 2:
        if (scene->f09 == 2 && scene->f10 == 1) {
            record->fAC = 4;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 6);
            func_80115800(record, (StgInitB *)cursor, 1);
            cursor->f12 = 1;
            record->f09++;
        }
        break;
    case 3:
        if (scene->f09 == 2) {
            switch (scene->f10) {
            case 0x28:
                func_801157D8(record, (StgInitA *)cursor, 0xB);
                func_80115800(record, (StgInitB *)cursor, 0xC);
                break;
            case 0x46:
                func_80115800(record, (StgInitB *)cursor, 0xC);
                break;
            case 0x3C:
            case 0x78:
                func_80115800(record, (StgInitB *)cursor, 1);
                break;
            case 0xDC:
                func_801157D8(record, (StgInitA *)cursor, 0xB);
                break;
            case 0x15E:
                record->fAC = 5;
                cursor->f02 = 0;
                func_801157D8(record, (StgInitA *)cursor, 6);
                func_80115800(record, (StgInitB *)cursor, 0xC);
                record->f09++;
                break;
            }
        }
        break;
    case 4:
        if (record->fA4 == 0xE) {
            record->fAC = 5;
            cursor->f02 = 0xE;
            record->f09++;
        }
        break;
    case 5:
        record->fAD = 0xFF;
        switch (scene->f10) {
        case 0x186:
            func_80115800(record, (StgInitB *)cursor, 1);
            break;
        case 0x1B3:
            func_801157D8(record, (StgInitA *)cursor, 1);
            func_80115800(record, (StgInitB *)cursor, 0xC);
            record->fAC = 5;
            cursor->f02 = 0xE;
            record->f09++;
            break;
        }
        break;
    case 6:
        if (scene->f10 == 0x1EA) {
            func_80115800(record, (StgInitB *)cursor, 1);
        } else if (scene->f10 == 0x226) {
            func_801157D8(record, (StgInitA *)cursor, 8);
        } else if (scene->f10 == 0x27B) {
            func_801157D8(record, (StgInitA *)cursor, 1);
            func_80115800(record, (StgInitB *)cursor, 2);
            record->fAC = 6;
            cursor->f02 = 0;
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
        record->fAC = 7;
        cursor->f02 = 0;
        record->f56 = 0xC00;
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        record->f09++;
        break;
    case 9:
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        if (scene->f10 == 0x2CE) {
            record->f09++;
        }
        break;
    case 10:
        if (scene->f09 == 3 && scene->f10 == 1) {
            record->fAC = 8;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 2);
            func_80115800(record, (StgInitB *)cursor, 3);
            record->f09++;
        }
        break;
    case 11:
        record->fAD = 0xFF;
        if (scene->f09 == 4) {
            if (scene->f10 == 0xA) {
                func_80115800(record, (StgInitB *)cursor, 0xD);
            } else if (scene->f10 == 0x32) {
                record->f09++;
            }
        }
        break;
    case 12:
        if (scene->f09 == 4) {
            if (scene->f10 == 0x50) {
                func_80115800(record, (StgInitB *)cursor, 3);
                break;
            }
        }
        if (scene->f09 == 5 && scene->f10 == 1) {
            record->fAC = 7;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 3);
            func_80115800(record, (StgInitB *)cursor, 6);
            record->f09++;
        }
        break;
    case 13:
        if (scene->f09 == 6 && scene->f10 == 1) {
            record->fAC = 9;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 3);
            func_80115800(record, (StgInitB *)cursor, 6);
            record->f09++;
        } else {
            func_8002FEA4((u8 *)record, 0xA4, 0, 0);
        }
        break;
    case 14:
        if (scene->f09 == 6) {
            switch (scene->f10) {
            case 0x1E:
            case 0x41:
                func_80115800(record, (StgInitB *)cursor, 0xE);
                break;
            case 0x37:
            case 0x4B:
                func_80115800(record, (StgInitB *)cursor, 6);
                break;
            case 0x11D:
                func_801157D8(record, (StgInitA *)cursor, 0xA);
                func_80115800(record, (StgInitB *)cursor, 0x10);
                break;
            }
        } else if (scene->f09 == 7 && scene->f10 == 1) {
            record->fAC = 0xA;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 4);
            func_80115800(record, (StgInitB *)cursor, 7);
            record->f09++;
        }
        break;
    case 15:
        record->fAD = 0xFF;
        if (scene->f09 == 8 && scene->f10 == 0x14) {
            record->f09++;
        }
        break;
    case 16:
        if (scene->f09 == 8) {
            if (scene->f10 == 0x46) {
                func_801157D8(record, (StgInitA *)cursor, 5);
                func_80115800(record, (StgInitB *)cursor, 8);
                break;
            }
        }
        if (scene->f09 == 9 && scene->f10 == 1) {
            record->fAC = 0xB;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 6);
            func_80115800(record, (StgInitB *)cursor, 9);
            record->f09++;
        }
        break;
    case 17:
        record->fAD = 0xFF;
        if (scene->f09 == 9) {
            switch (scene->f10) {
            case 0x28:
            case 0x80:
                func_80115800(record, (StgInitB *)cursor, 9);
                break;
            case 0x5:
                func_801157D8(record, (StgInitA *)cursor, 0xB);
                break;
            case 0x14:
            case 0x32:
                func_80115800(record, (StgInitB *)cursor, 0xF);
                break;
            case 0xA5:
                func_80115800(record, (StgInitB *)cursor, 0xF);
                record->f09++;
                break;
            }
        }
        break;
    case 18:
        if (scene->f09 == 9) {
            switch (scene->f10) {
            case 0xF3:
                func_80115800(record, (StgInitB *)cursor, 9);
                break;
            case 0xFA:
            case 0x104:
                func_801157D8(record, (StgInitA *)cursor, 0xB);
                break;
            }
        } else if (scene->f09 == 0xC && scene->f10 == 1) {
            record->fAC = 0xC;
            cursor->f02 = 0;
            func_801157D8(record, (StgInitA *)cursor, 7);
            func_80115800(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 19:
        record->fAD = 0xFF;
        if (scene->f09 == 0xC) {
            if (scene->f10 == 0x5A) {
                func_801157D8(record, (StgInitA *)cursor, 0xC);
            } else if (scene->f10 == 0xB9) {
                record->f09++;
            }
        }
        break;
    case 20:
        if (scene->f09 == 0xC && scene->f10 == 0xC8) {
            func_801157D8(record, (StgInitA *)cursor, 0xC);
            record->f09++;
        }
        break;
    case 21:
        break;
    }
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = D_801327F8[script_index].
 * unused is unused. */
void func_801157D8(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_801327F8[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = D_8013282C[script_index].
 * unused is unused. */
void func_80115800(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8013282C[script_index];
}

/* Steps the two script cursors of arg1 as func_801144C8 does (stop byte 0x7E, 0x7F wraps to index
 * 0) with func_8002D404(byte, 0x33, 0x37, 5); a changed byte calls func_8002D320(rec's f88,
 * 0x10000F / 0x120011, ...). */
void func_80115828(u8 *rec, void *cur) {
    StgRec *arg0 = (StgRec *)rec;
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx;
    s8 idx2;

    idx = arg1->fE;
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x10000F, func_8002D404((s8)arg1->fC, 0x33, 0x37, 5));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x120011, func_8002D404((s8)arg1->fF, 0x33, 0x37, 5));
    }
    arg1->f10 = arg1->fF;
}

/* Per-tick handler: copies pos, fix and rot to pos2, fix2 and rot2 and fAC to fAD, then calls the
 * handler at D_80132870[f08] with (rec, D_800C4C48, f4E0). Afterwards: func_801165FC(rec, f4E0),
 * then func_800322A8(rec, fAC, f4E0's f02) if fAC != fAD, else func_80032488; and
 * func_8002C8CC(rec, 0x40, 0x200, 0) when byte +0x12 of f4E0 is nonzero.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit c932ec194 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80115970(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1;
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = arg0->f4E0;
    PS1_FN(StgFnArgs, D_80132870[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_801165FC(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) { /* PS1-layout: byte +0x12 of f4E0 through a byte pointer */
        func_8002C8CC((u8 *)arg0, 0x40, 0x200, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80115970);
#endif

/* Init step as in func_80114DD8: f00 |= 2 (mask 0x02), func_8002F9C4(rec, 0), f158 = 0x02000200,
 * the word over f15C and f15E = 0x200 and then f15E = 0x4210, fAC = 1, f78 = 0, fAD = 0xFF; clears
 * the halfwords at +0 and +2 and the byte at +0x12 of cursor; calls func_801165AC and func_801165D4
 * with index 0; clears f09, state and f0B; f08++. */
#ifdef NON_MATCHING
void func_80115A90(StgRec *record, void *unused, void *cursor) {
    record->f00 |= 2;
    func_8002F9C4((u8 *)record, NULL);
    record->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)record + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    record->f15E = 0x4210;
    record->fAC = 1;
    record->f78 = 0;
    record->fAD = 0xFF;
    *(s16 *)((u8 *)cursor + 0x0) = 0; /* PS1-layout */
    *(s16 *)((u8 *)cursor + 0x2) = 0; /* PS1-layout */
    *((u8 *)cursor + 0x12) = 0; /* PS1-layout */
    func_801165AC(record, cursor, 0);
    func_801165D4(record, (StgInitB *)cursor, 0);
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f08 = (u8)(record->f08 + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80115A90);
#endif

/* Message-driven state handler: switches on f09 (0 to 22), nothing runs after the switch. Most
 * cases test byte +9 and the word at +0x10 of scene (or fA4 / fA7) and then restart the cursors of
 * cursor (func_801165AC / func_801165D4), set fAC and cursor's f02 = 0, and advance f09. Case 10 (fA4
 * >= 0x25) moves pos.x/z and f1C/f24 by an Offset_rotate_y(0xC00, 0xA4, 0, 0) offset. Cases 11 and
 * 12 add 0xA to pos.x; func_8002FEA4 runs in cases 13, 14, 15 and 18. */
void func_80115B48(StgRec *record, void *scene_data, void *cursor_data) {
    StgMsgIn *scene = (StgMsgIn *)scene_data;
    StgMsgCur *cursor = (StgMsgCur *)cursor_data;
    StgPos32Arr fix;
    StgPosArr pos;

    switch (record->f09) {
    case 0:
        record->fAD = 0xFF;
        if (scene->f09 == 0 && scene->f10 == 0x14) {
            record->f09++;
        }
        break;
    case 1:
        if (scene->f09 == 1) {
            switch (scene->f10) {
            case 1:
                func_801165D4(record, (StgInitB *)cursor, 1);
                break;
            case 0x5A:
                func_801165AC(record, (StgInitA *)cursor, 0xB);
                func_801165D4(record, (StgInitB *)cursor, 9);
                record->fAC = 2;
                cursor->f02 = 0;
                break;
            case 0xA:
                func_801165AC(record, (StgInitA *)cursor, 9);
                func_801165D4(record, (StgInitB *)cursor, 1);
                break;
            case 0x28:
                func_801165AC(record, (StgInitA *)cursor, 0xA);
                break;
            case 0x6E:
                func_801165AC(record, (StgInitA *)cursor, 0xB);
                func_801165D4(record, (StgInitB *)cursor, 9);
                break;
            case 0x96:
                func_801165AC(record, (StgInitA *)cursor, 9);
                func_801165D4(record, (StgInitB *)cursor, 1);
                break;
            case 0xAA:
                func_801165AC(record, (StgInitA *)cursor, 0xB);
                func_801165D4(record, (StgInitB *)cursor, 9);
                break;
            case 0x107:
                func_801165AC(record, (StgInitA *)cursor, 9);
                func_801165D4(record, (StgInitB *)cursor, 1);
                break;
            case 0x125:
                record->fAC = 3;
                cursor->f02 = 0;
                record->f09++;
                break;
            }
        }
        break;
    case 2:
        if (scene->f09 == 2 && scene->f10 == 1) {
            record->fAC = 4;
            cursor->f02 = 0;
            cursor->f12 = 1;
            record->f09++;
        }
        break;
    case 3:
        if (record->fA4 == 0x15) {
            record->fAC = 4;
            cursor->f02 = 0x15;
            record->f09++;
        }
        break;
    case 4:
        record->fAD = 0xFF;
        if (scene->f09 == 2 && scene->f10 == 0x9B) {
            func_801165AC(record, (StgInitA *)cursor, 0xC);
            func_801165D4(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 5:
        if (record->fA4 == 0x2A) {
            record->fAC = 4;
            cursor->f02 = 0x2A;
            record->f09++;
        }
        break;
    case 6:
        record->fAD = 0xFF;
        if (scene->f09 == 2) {
            switch (scene->f10) {
            case 0xB4:
                func_801165AC(record, (StgInitA *)cursor, 9);
                func_801165D4(record, (StgInitB *)cursor, 1);
                break;
            case 0xC8:
                func_801165AC(record, (StgInitA *)cursor, 0xC);
                func_801165D4(record, (StgInitB *)cursor, 0xA);
                break;
            case 0x136:
                func_801165AC(record, (StgInitA *)cursor, 9);
                func_801165D4(record, (StgInitB *)cursor, 1);
                break;
            case 0x1EA:
                func_801165AC(record, (StgInitA *)cursor, 1);
                func_801165D4(record, (StgInitB *)cursor, 2);
                break;
            case 0x1F4:
                record->f09++;
                break;
            }
        }
        break;
    case 7:
        switch (scene->f10) {
        case 0x212:
            func_801165AC(record, (StgInitA *)cursor, 0xA);
            break;
        case 0x21C:
            func_801165AC(record, (StgInitA *)cursor, 0xC);
            func_801165D4(record, (StgInitB *)cursor, 0xA);
            break;
        case 0x244:
            func_801165AC(record, (StgInitA *)cursor, 2);
            func_801165D4(record, (StgInitB *)cursor, 3);
            break;
        case 0x24E:
            func_801165AC(record, (StgInitA *)cursor, 8);
            func_801165D4(record, (StgInitB *)cursor, 0xB);
            record->fAC = 5;
            cursor->f02 = 0;
            record->f09++;
            break;
        }
        break;
    case 8:
        if (record->fA4 == 0x1F) {
            record->fAC = 5;
            cursor->f02 = 0x1F;
            func_801165AC(record, (StgInitA *)cursor, 3);
            func_801165D4(record, (StgInitB *)cursor, 3);
            record->f09++;
        }
        break;
    case 9:
        record->fAD = 0xFF;
        if (scene->f10 == 0x28F) {
            func_801165AC(record, (StgInitA *)cursor, 3);
            func_801165D4(record, (StgInitB *)cursor, 4);
            record->f09++;
        }
        break;
    case 10:
        if (record->fA4 >= 0x25) {
            Offset_rotate_y(fix.values, 0xC00, 0xA4, 0, 0);
            func_80030150(fix.values, pos.values);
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
        record->fAC = 6;
        cursor->f02 = 0;
        record->f56 = 0xC00;
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        record->f09++;
        break;
    case 12:
        record->pos.x += 0xA;
        record->f1C = (s32)((u32)record->pos.x << 16);
        if (scene->f10 == 0x2CE) {
            record->f09++;
        }
        break;
    case 13:
        if (scene->f09 == 3 && scene->f10 == 1) {
            record->fAC = 0xB;
            cursor->f02 = 0x14;
            func_8002FEA4((u8 *)record, 0x2E, 0, 0);
            record->f09++;
        }
        break;
    case 14:
        func_8002FEA4((u8 *)record, 0x2E, 0, 0);
        if (record->fA4 == 0x27) {
            record->fAC = 7;
            cursor->f02 = 0;
            func_801165AC(record, (StgInitA *)cursor, 0xC);
            func_801165D4(record, (StgInitB *)cursor, 0xA);
            record->f09++;
        }
        break;
    case 15:
        if (record->fA4 < 0x28) {
            func_8002FEA4((u8 *)record, 0x2E, 0, 0);
        }
        if (record->fA7 == -1) {
            func_801165AC(record, (StgInitA *)cursor, 4);
            func_801165D4(record, (StgInitB *)cursor, 8);
            record->f09++;
        }
        break;
    case 16:
        if (scene->f09 == 3 && scene->f10 == 0x73) {
            record->fAC = 8;
            cursor->f02 = 0;
            record->f09++;
        }
        break;
    case 17:
        if (scene->f09 == 3) {
            switch (scene->f10) {
            case 0xA5:
                func_801165AC(record, (StgInitA *)cursor, 0xD);
                func_801165D4(record, (StgInitB *)cursor, 0xC);
                break;
            case 0xB9:
                func_801165AC(record, (StgInitA *)cursor, 5);
                func_801165D4(record, (StgInitB *)cursor, 5);
                break;
            case 0xC8:
                func_801165AC(record, (StgInitA *)cursor, 0xD);
                func_801165D4(record, (StgInitB *)cursor, 0xC);
                break;
            case 0xF0:
                func_801165AC(record, (StgInitA *)cursor, 5);
                func_801165D4(record, (StgInitB *)cursor, 5);
                break;
            }
        } else if (scene->f09 == 5) {
            if (scene->f10 == 1) {
                record->fAC = 6;
                cursor->f02 = 0;
                func_801165AC(record, (StgInitA *)cursor, 2);
                func_801165D4(record, (StgInitB *)cursor, 3);
                record->f09++;
            }
        }
        break;
    case 18:
        if (scene->f09 == 6 && scene->f10 == 1) {
            record->fAC = 9;
            cursor->f02 = 0;
            func_801165AC(record, (StgInitA *)cursor, 6);
            func_801165D4(record, (StgInitB *)cursor, 6);
            record->f09++;
        } else {
            func_8002FEA4((u8 *)record, 0xA4, 0, 0);
        }
        break;
    case 19:
        record->fAD = 0xFF;
        if (scene->f09 == 7 && scene->f10 == 0x14) {
            func_801165AC(record, (StgInitA *)cursor, 0xE);
            func_801165D4(record, (StgInitB *)cursor, 0xD);
            record->f09++;
        }
        break;
    case 20:
        if (scene->f09 == 7) {
            switch (scene->f10) {
            case 0x28:
                func_801165AC(record, (StgInitA *)cursor, 6);
                func_801165D4(record, (StgInitB *)cursor, 6);
                break;
            case 0x3C:
                func_801165AC(record, (StgInitA *)cursor, 0xE);
                func_801165D4(record, (StgInitB *)cursor, 0xD);
                break;
            case 0x5F:
                func_801165AC(record, (StgInitA *)cursor, 6);
                func_801165D4(record, (StgInitB *)cursor, 6);
                break;
            }
        } else if (scene->f09 == 12) {
            if (scene->f10 == 1) {
                record->fAC = 0xA;
                cursor->f02 = 0;
                func_801165AC(record, (StgInitA *)cursor, 7);
                func_801165D4(record, (StgInitB *)cursor, 7);
                record->f09++;
            }
        }
        break;
    case 21:
        record->fAD = 0xFF;
        if (scene->f09 == 0xC && scene->f10 == 0x1E) {
            func_801165AC(record, (StgInitA *)cursor, 0xF);
            func_801165D4(record, (StgInitB *)cursor, 0xE);
            record->f09++;
        }
        break;
    case 22:
        switch (scene->f10) {
        case 0x64:
            func_801165AC(record, (StgInitA *)cursor, 0xF);
            func_801165D4(record, (StgInitB *)cursor, 0xE);
            break;
        case 0x96:
        case 0x49:
            func_801165AC(record, (StgInitA *)cursor, 7);
            func_801165D4(record, (StgInitB *)cursor, 7);
            break;
        }
        break;
    }
}

/* Restarts the first script cursor of cursor: fE = 0, fC = 0, fD = -1 and f04 = D_80132A58[script_index].
 * unused is unused. */
void func_801165AC(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_80132A58[script_index];
}

/* Restarts the second script cursor of cursor: f11 = 0, fF = 0, f10 = -1 and f08 = D_80132A98[script_index].
 * unused is unused. */
void func_801165D4(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_80132A98[script_index];
}

/* Steps the two script cursors of cur as func_801144C8 does (stop byte 0x7E, 0x7F wraps to index
 * 0) with func_8002D404(byte, 0x2A, 0x40, 6); a changed byte calls func_8002D320(rec's f88,
 * 0x110010 / 0x130012, ...). */
void func_801165FC(StgRec *arg0, void *cur) {
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx;
    s8 idx2;

    idx = arg1->fE;
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x2A, 0x40, 6));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x2A, 0x40, 6));
    }
    arg1->f10 = arg1->fF;
}

/* Runs the state handler of a stage record: calls the function that the table D_80132AD4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80116744(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80132AD4[obj->f08])(obj);
}

/* Init step: f15C = 0x200, f15E = 0x4210, f44, f46, f48, f4C, f4E, f50, f54 and f58 cleared, f00
 * |= 2 (mask 0x02), func_8002F9C4, func_80036478(f4E0, 7, -0x60), f78 = the address D_80132AE0,
 * fB0 = f6E = 0x10 * byte +8 of the f02 table record, fB2, f74 and several sub-record words
 * cleared, func_800322A8(rec, 3, 0), f08 = 1, f09, state and f0B cleared. */
void func_80116780(StgRec *arg0) {
    s16 temp_v0;

    *(u16 *)((u8 *)arg0 + 0x158) = 0x200; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x15A) = 0x200; /* PS1-layout */
    arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout: the address of f03 passed to func_8002F9C4 as a byte pointer */
    func_80036478(arg0->f4E0, 7, -0x60);
    arg0->f78 = (s32)PS1_A(&D_80132AE0);
    temp_v0 = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[8] * 0x10; /* PS1-layout: entry of the table, byte +8 */
    arg0->fB2 = 0;
    arg0->f74 = 0;
    *(u32 *)&arg0->f4E0[0x10] = 0;
    *(u32 *)((u8 *)arg0 + 0x4F4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x500) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x504) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x510) = 0; /* PS1-layout */
    arg0->fB0 = temp_v0;
    arg0->f6E = temp_v0;
    func_800322A8((u8 *)arg0, 3, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1a_func_80116874.c). The best plain form is 16 differing lines (304 B against 316 B, docs/hard-m7-sweep82.md): the target
 * forms the sub-record address +0x4E0 (kept in s1) only after the call of func_801169B0, in the delay slot of the branch on f0C, where cc1 computes it at its use.
 *
 * The per-frame step of an actor record (PS1-layout): the motion block is saved (pos2 = pos, fix2 = fix, rot2 = rot), f15E = 0x4210, the bytes +0xAC / +0x74 are copied to +0xAD / +0x75, func_801169B0 runs;
 * the word +0x4F0 of the sub-record at +0x4E0 is 1 when the signed byte f0C is 0 and else func_8003648C(sub-record, record). Then the handler D_80132AEC[f09] runs and, unless the state f08 is 2,
 * func_80116C10 and func_80116B78; with bit 1 of the first byte set the record is drawn by func_8002C8CC(record, 0x118, 0x200, 0). */
#ifdef NON_MATCHING
void func_801169B0(StgRec *arg0);
void func_80116B78(StgRec *arg0);
void func_80116C10(StgRec *r);

void func_80116874(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    u8 *sub;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    rec->fAD = rec->fAC;
    *((u8 *)rec + 0x75) /* PS1-layout */ = rec->f74;
    func_801169B0(rec);
    sub = (u8 *)rec + 0x4E0; /* PS1-layout: the sub-record at +0x4E0 */
    *(s32 *)((u8 *)rec + 0x4F0) /* PS1-layout: the word at +0x10 of the sub-record */ = (rec->f0C == 0) ? 1 : func_8003648C(sub, (u8 *)rec);
    PS1_FN(StgFn, D_80132AEC[rec->f09])(rec);
    if (rec->f08 != 2) {
        func_80116C10(rec);
        func_80116B78(rec);
        if (rec->f00 & 2) {
            func_8002C8CC((u8 *)rec, 0x118, 0x200, 0);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80116874);
#endif

/* Does nothing when f0D == 0. Otherwise fB2 counts down (if nonzero) when the scratchpad halfword
 * at +2 has none of mask 0x3 set. a2 is the low 24 bits of the word at +0x20 of f4E0. With a2 != 0
 * and f09 == 6 only func_8001A050(0xA3, pos) runs. With a2 != 0 and f09 != 6: f6E -= a2, fB2 +=
 * a2, func_8001A050(0xA0, pos), f15E = 0x7FFF; then when (s16)f6E <= 0 (f6E zeroed) or fB2 >= 0x10
 * * byte +9 of the f02 table record: func_800322A8(rec, 0xB, 0), fB2 = 0, the word at +0x30 of
 * f4E0 = 0, f56 from func_80031F84, f44 = -0x400, f46 = -0x100, f4E = 0x40, f74 = 1,
 * func_8002FEA4(rec, f44, f46, f48), f09 = 6, state = 0, f46 += f4E.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801169B0(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    s16 t;
    s32 r2;
    s32 a2;
    s32 s1;
    u8 *s2;

    s2 = (u8 *)arg0 + 0x4E0; /* PS1-layout: the sub-record at +0x4E0; the accesses via s2 continue past f4E0 (+0x20..+0x38) */
    if (arg0->f0D != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
            t = arg0->fB2;
            if (t != 0) {
                arg0->fB2 = (s16)(t - 1);
            }
        }
        a2 = *(u32 *)(s2 + 0x20) & ((1u << 24) - 1); /* PS1-layout */
        if (a2 != 0) {
            s1 = 0;
            if (arg0->f09 == 6) {
                func_8001A050(0xA3, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
                return;
            }
            arg0->f6E = (s16)(arg0->f6E - a2);
            arg0->fB2 = (s16)((u16)arg0->fB2 + a2);
            func_8001A050(0xA0, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
            arg0->f15E = 0x7FFF;
            if ((s16)arg0->f6E <= 0) {
                arg0->f6E = 0;
                s1 = 1;
            } else if (arg0->fB2 >= (PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9] * 0x10)) {
                s1 = 1;
            }
            if (s1 != 0) {
                func_800322A8((u8 *)arg0, 0xB, 0);
                arg0->fB2 = 0;
                *(u32 *)(s2 + 0x30) = 0; /* PS1-layout */
                r2 = func_80031F84((StgPos *)((u8 *)arg0 + 0x14 /* PS1-layout: the address of pos (+0x14) passed to func_80031F84 as a byte pointer */), s2 + 0x28 /* PS1-layout: +0x28 of the sub-record at +0x4E0 passed to func_80031F84 as a byte pointer */, arg0->f56, 0);
                if (r2 & 0xFFFF0000) {
                    arg0->f56 = r2;
                } else {
                    arg0->f56 = (s16)((r2 + 0x800) & 0xFFF);
                }
                arg0->f44 = -0x400;
                arg0->f46 = -0x100;
                arg0->f4E = 0x40;
                arg0->f74 = 1;
                func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
                arg0->f09 = 6;
                arg0->state = 0;
                arg0->f46 = (s16)((u16)arg0->f46 + arg0->f4E);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_801169B0);
#endif

/* When f0D != 0: clears the word at +0x500, copies pos to the StgPos at +0x4F8 with y - 0x80, and
 * calls func_800341BC(rec + 0x4F8, 0x80, 0, 0x8000, f01, rec + 0x500, (word at +0x510) |
 * 0x04080000, 0x800000, 0). */
void func_80116B78(StgRec *arg0) {
    if (arg0->f0D != 0) {
        *(u32 *)((u8 *)arg0 + 0x500) = 0; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0x4F8) = arg0->pos; /* PS1-layout */
        ((StgPos *)((u8 *)arg0 + 0x4F8))->y = (s16)(((StgPos *)((u8 *)arg0 + 0x4F8))->y - 0x80); /* PS1-layout */
        func_800341BC((u8 *)arg0 + 0x4F8 /* PS1-layout: the address of record +0x4F8 (pad4F4) passed to func_800341BC as a byte pointer */, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x500 /* PS1-layout: the address of record +0x500 (pad4F4) passed to func_800341BC as a byte pointer */, *(s32 *)((u8 *)arg0 + 0x510) /* PS1-layout: the unnamed bytes at 0x510 (pad4F4) */ | 0x04080000, 0x800000, 0);
    }
}

/* Ground-contact step: clears the flag word at +0x4F4, sets bit 0 when the hit mask (func_8004B414) has any of the 0xF00 bits, and
 * when byte +0x74 is 0 takes the ground height (func_80048E6C). A height that differs from the s16 at +0x2E (with byte +0x75 clear) restores
 * pos/fix from the saved copies pos2/fix2 and sets bit 2; an equal height becomes pos.y and, shifted left 16, fix2.y. In the +0x74 == 0
 * case it finally sets bit 1 of the flag word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80116C10(StgRec *r) {
    StgMove *m;
    u8 *sub_rec;
    s32 ground_y;

    sub_rec = (u8 *)r + 0x4E0; /* PS1-layout: the sub-record at +0x4E0; the access at +0x14 continues past f4E0 */
    *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ = 0;
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ |= 1;
    }
    if ((s8)r->f74 == 0) {
        ground_y = func_80048E6C((u8 *)r);
        if (ground_y != *(s16 *)((u8 *)r + 0x2E) /* PS1-layout */) {
            if (*(s8 *)((u8 *)r + 0x75) /* PS1-layout */ == 0) {
                m = (StgMove *)r;
                m->pos = m->pos2;
                m->fix = m->fix2;
                *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ |= 4;
            }
        } else {
            r->pos.y = (s16)ground_y;
            ((StgMove *)r)->fix2.y = (u32)ground_y << 0x10;
        }
        *(u32 *)(sub_rec + 0x14) /* PS1-layout */ |= 2;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80116C10);
#endif

/* Calls func_80116D48 when state == 0, else func_80116DD0. */
void func_80116D08(StgRec *record) {
    if (record->state == 0) {
        func_80116D48(record);
    } else {
        func_80116DD0(record);
    }
}

/* A flag starts as 0; with f0D != 0 it becomes (word at +0x10 of f4E0 != 0); it also becomes 1
 * when f6E != fB0 (s16), regardless of f0D. With the flag: func_800322A8(rec, 4, 0) and state++;
 * otherwise func_80032488. */
void func_80116D48(StgRec *r) {
    s32 flag;

    flag = 0;
    if (r->f0D != 0) {
        flag = *(u32 *)&r->f4E0[0x10] != 0;
    }
    if (r->f6E != r->fB0) {
        flag = 1;
    }
    if (flag != 0) {
        func_800322A8((u8 *)r, 4, 0);
        r->state += 1;
    } else {
        func_80032488(r);
    }
}

/* When fA7 != 0: func_801177AC(rec). Otherwise func_80032488(rec). */
void func_80116DD0(StgRec *record) {
    if (record->fA7 != 0) {
        func_801177AC((u8 *)record);
        return;
    }
    func_80032488(record);
}

/* Calls func_80116E50 when state == 0, else func_80116EBC. */
void func_80116E10(StgRec *record) {
    if (record->state == 0) {
        func_80116E50(record);
    } else {
        func_80116EBC(record);
    }
}

/* When fA7 != 0: func_800322A8(rec, 2, 0) and state++, then return. Otherwise func_80032488(rec),
 * then func_8002FEA4(rec, f44, f46, f48). */
void func_80116E50(StgRec *record) {
    if (record->fA7 != 0) {
        func_800322A8((u8 *)record, 2, 0);
        record->state += 1;
        return;
    }
    func_80032488(record);
    func_8002FEA4((u8 *)record, (s32) record->f44, (s32) record->f46, (s32) record->f48);
}

/* f56 = (f56 + func_80031BEC(pos, the player's pos, f56, 0x20)) & 0xFFF and func_80031DCC gives a
 * test value t. The halfword at +0x38 of f4E0 counts up to 0x1E while f06 has mask 0x80, else it
 * is cleared. A nonzero halfword +0x36 counts down; else with +0x38 >= 0x1E, f80 <= 0x9C400
 * (unsigned) and t != 0, func_80117820 (when (rand() & 0xF) < 7) or func_80117868 runs and the
 * function returns. Then +0x34 counts down; at 0 with a zero word at +0x10 it calls func_801177CC,
 * func_8002FEA4 and returns, else +0x34 = 0x3C. Finally func_801176FC(rec, 2) when (s16)(f56 -
 * f5E) is within 0x10 of 0, else 7 when f56 > f5E (signed), else 8; then func_8002FEA4, and
 * func_8001A050(0x1B8, pos) when fA4 == 2.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116EBC(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *e = (u8 *)arg0 + 0x4E0; /* PS1-layout: the sub-record at +0x4E0; the accesses via e continue past f4E0 (+0x34..+0x38) */
    s16 temp_a1;
    s32 temp_a0;
    u16 temp_v0;
    u16 temp_v1;
    u16 temp_v0_2;
    u16 temp_v1_2;
    u16 temp_a2;
    s16 temp_a0_2;
    s16 var_a1;

    temp_a1 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x20)) & 0xFFF;
    arg0->f56 = temp_a1;
    temp_a0 = func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), (s32)temp_a1, 0x400, (VECTOR *)&pl->fix, (s32)D_800B5206[0], 0x800);
    if (arg0->f06 & 0x80) {
        temp_v1 = *(u16 *)(e + 0x38); /* PS1-layout: record +0x518: the unnamed bytes at 0x518 (pad4F4) */
        if (temp_v1 < 0x1EU) {
            *(u16 *)(e + 0x38) = (u16)(temp_v1 + 1); /* PS1-layout: record +0x518: the unnamed bytes at 0x518 (pad4F4) */
        }
    } else {
        *(u16 *)(e + 0x38) = 0U; /* PS1-layout: record +0x518: the unnamed bytes at 0x518 (pad4F4) */
    }
    temp_v0 = *(u16 *)(e + 0x36); /* PS1-layout: record +0x516: the unnamed bytes at 0x516 (pad4F4) */
    if (temp_v0 != 0) {
        *(u16 *)(e + 0x36) = (u16)(temp_v0 - 1); /* PS1-layout: record +0x516: the unnamed bytes at 0x516 (pad4F4) */
    } else if ((*(u16 *)(e + 0x38) >= 0x1EU) && ((u32)arg0->f80 <= 0x9C400U) && (temp_a0 != 0)) { /* PS1-layout: record +0x518: the unnamed bytes at 0x518 (pad4F4) */
        if ((rand() & 0xF) < 7) {
            func_80117820(arg0);
            return;
        }
        func_80117868(arg0);
        return;
    }
    temp_v0_2 = *(u16 *)(e + 0x34) - 1; /* PS1-layout: record +0x514: the unnamed bytes at 0x514 (pad4F4) */
    *(u16 *)(e + 0x34) = temp_v0_2; /* PS1-layout: record +0x514: the unnamed bytes at 0x514 (pad4F4) */
    if (!(temp_v0_2 & 0xFFFF)) {
        if (*(u32 *)(e + 0x10) == 0) { /* PS1-layout: the word at +0x10 of f4E0 (record +0x4F0), kept as a byte pointer for the matching codegen */
            func_801177CC(arg0);
            func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
            return;
        }
        *(u16 *)(e + 0x34) = 0x3CU; /* PS1-layout: record +0x514: the unnamed bytes at 0x514 (pad4F4) */
    }
    temp_v1_2 = (u16)arg0->f56;
    temp_a2 = (u16)arg0->f5E;
    temp_a0_2 = temp_v1_2 - temp_a2;
    var_a1 = temp_a0_2;
    if (temp_a0_2 < 0) {
        var_a1 = -temp_a0_2;
    }
    if (var_a1 < 0x11) {
        func_801176FC(arg0, 2);
    } else if ((s16)temp_v1_2 > (s16)temp_a2) {
        func_801176FC(arg0, 7);
    } else {
        func_801176FC(arg0, 8);
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if (arg0->fA4 == 2) {
        func_8001A050(0x1B8, &arg0->pos);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80116EBC);
#endif

/* f56 = (f56 + func_80031BEC(pos, D_800B51C4, f56, 0x40)) & 0xFFF. When the word at +0x10 of f4E0
 * is nonzero and f06 has mask 0x80: func_80117820 and return if rand() & 1, else func_801177AC,
 * func_8002FEA4(rec, f44, f46, f48) and return. Otherwise: func_80032488, func_8002FEA4(...), and
 * func_8001A050(0x1B7, pos) when fA4 is 5 or 0x13. */
void func_801170E0(StgRec *arg0) {
    s32 var_a0;
    u8 temp_v0;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)((u8 *)arg0 + 0x14), (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF); /* PS1-layout */
    if ((*(u32 *)&arg0->f4E0[0x10] != 0) && (arg0->f06 & 0x80)) {
        if (rand() & 1) {
            func_80117820(arg0);
            return;
        }
        func_801177AC((u8 *)arg0);
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        return;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    temp_v0 = arg0->fA4;
    var_a0 = temp_v0 == 5;
    if (temp_v0 == 0x13) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x1B7, &arg0->pos);
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_801171E0(StgRec *unused) {} /* a table handler (D_80132AEC) that has nothing to do: arg0 unused */

void func_801172D8(StgRec *arg0);
void func_801173B0(StgRec *arg0);
/* Switch on state. Case 0 calls func_801172D8. Case 1 takes func_80031518()'s record; when it is
 * not NULL, sets its bytes 0 = 1, 2 = 5, 3 = 0, 0xF = f01 and its pos from the StgPos at +0x188
 * with fix = pos << 16 per axis. Regardless of that, func_8001A050(0x1BA, pos) and state++. Case 2
 * and any other value call func_801173B0. */
void func_801171E8(StgRec *record) {
    u8 *spawned;
    StgMove *m;

    switch (record->state) {
    case 0:
        func_801172D8(record);
        return;
    case 1:
        spawned = func_80031518();
        if (spawned != NULL) {
            m = (StgMove *)spawned;
            spawned[0] = 1; /* PS1-layout */
            spawned[2] = 5; /* PS1-layout */
            spawned[3] = 0; /* PS1-layout */
            spawned[0xF] = record->f01; /* PS1-layout */
            m->pos = *(StgPos *)((u8 *)record + 0x188); /* PS1-layout */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
        }
        func_8001A050(0x1BA, &record->pos);
        record->state += 1;
        return;
    case 2: /* kept next to default: without it the switch compiles to a different compare order */
    default:
        func_801173B0(record);
        return;
    }
}

/* f56 = (f56 + func_80031BEC(pos, D_800B51C4, f56, 0x80)) & 0xFFF. When fA7 != 0:
 * func_800322A8(rec, 5, 0), state++ and return. Otherwise three independent tests set f44 = -0x600
 * (fA4 == 3), -0x400 (fA4 == 9) and 0 (fA4 == 0xB); then func_80032488 and func_8002FEA4(rec, f44,
 * f46, f48). */
void func_801172D8(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80)) & 0xFFF);
    if (arg0->fA7 != 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state = (u8)(arg0->state + 1);
        return;
    }
    if (arg0->fA4 == 3) {
        arg0->f44 = -0x600;
    }
    if (arg0->fA4 == 9) {
        arg0->f44 = -0x400;
    }
    if (arg0->fA4 == 0xB) {
        arg0->f44 = 0;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
}

/* When fA7 != 0: func_801177AC(rec). Otherwise func_80032488(rec). */
void func_801173B0(StgRec *record) {
    if (record->fA7 != 0) {
        func_801177AC((u8 *)record);
        return;
    }
    func_80032488(record);
}

/* Calls func_80117430 when state == 0, else func_801174B8. */
void func_801173F0(StgRec *record) {
    if (record->state == 0) {
        func_80117430(record);
    } else {
        func_801174B8(record);
    }
}

/* When fA7 != 0: func_800322A8(rec, 0xA, 0), the word at +0x510 = 0, the halfword at +0x51A = 0x20
 * if rand() & 1 else -0x20, state++, and return. Otherwise func_80032488, then func_8002FEA4(rec,
 * f44, f46, f48). */
void func_80117430(StgRec *record) {
    if (record->fA7 != 0) {
        func_800322A8((u8 *)record, 0xA, 0);
        *(u32 *)((u8 *)record + 0x510) = 0; /* PS1-layout */
        /* matching form: the store is written in each arm (a ?: or a local for the value moves the registers) */
        if (rand() & 1) {
            *(s16 *)((u8 *)record + 0x51A) = 0x20; /* PS1-layout */
        } else {
            *(s16 *)((u8 *)record + 0x51A) = -0x20; /* PS1-layout */
        }
        record->state += 1;
        return;
    }
    func_80032488(record);
    func_8002FEA4((u8 *)record, (s32)record->f44, (s32)record->f46, (s32)record->f48);
}

/* When fA7 != 0: func_80117758(rec). Otherwise f56 = (f56 + the halfword at +0x51A) & 0xFFF and
 * func_80032488(rec). */
void func_801174B8(StgRec *r) {
    if (r->fA7 != 0) {
        func_80117758(r);
        return;
    }
    r->f56 = (u16)((u16)r->f56 + *(u16 *)((u8 *)r + 0x51A) /* PS1-layout */) & 0xFFF;
    func_80032488(r);
}

/* Runs the state handler of a stage record: calls the function that the table D_80132B08 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8011750C(StgRec *obj) {
    PS1_FN(StgFn, D_80132B08[obj->state])(obj);
}

/* When (s8)f74 == 0: func_8001A050(0x1BC, pos). If f6E == 0, func_80031618()'s record, when not
 * NULL, gets kind = 5, f2 = 0x80, f3 = 0 and f38 = pos; then func_80047148(rec, pos), f08 = 2, f09
 * = 0, state = 0 and return. If f6E != 0, func_800322A8(rec, 0xC, 0), state++ and return. When f74
 * is nonzero, f74 = 1, func_8002FEA4(rec, f44, f46, f48), f46 += f4E and func_80032488(rec). */
void func_80117548(StgRec *r) {
    StgFx *fx;

    if ((s8)r->f74 == 0) {
        func_8001A050(0x1BC, &r->pos);
        if (r->f6E == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0;
                fx->f38 = r->pos;
            }
            func_80047148(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        func_800322A8((u8 *)r, 0xC, 0);
        r->state++;
        return;
    }
    r->f74 = 1;
    func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
    r->f46 = (u16)r->f46 + r->f4E;
    func_80032488((u8 *)r);
}

/* If fA7 is nonzero, calls func_800322A8(rec, 0xD, 0) and adds 1 to the byte at +0x0A; otherwise calls func_80032488(rec). */
void func_80117658(StgRec *rec) {
    if (rec->fA7 != 0) {
        func_800322A8((u8 *)rec, 0xD, 0);
        *((u8 *)rec + 0x0A) /* PS1-layout */ = *((u8 *)rec + 0x0A) /* PS1-layout */ + 1;
        return;
    }
    func_80032488(rec);
}

/* When fA7 != 0: f56 -= 0x400 (s16), func_801177AC(rec), return. Otherwise func_80032488(rec). */
void func_801176B0(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        arg0->f56 = (s16) (arg0->f56 - 0x400);
        func_801177AC((u8 *) arg0);
        return;
    }
    func_80032488(arg0);
}

/* When fAD != arg1: func_800322A8(rec, arg1, fA4) and state++. Otherwise func_80032488(rec). */
void func_801176FC(StgRec *arg0, s32 arg1) {
    if (arg0->fAD != arg1) {
        func_800322A8((u8 *)arg0, arg1, arg0->fA4);
        arg0->state = (u8) (arg0->state + 1);
        return;
    }
    func_80032488(arg0);
}

/* func_800322A8(rec, 0xF, 0); the halfword at +0x514 = 0x3C; f44 = 0x200; f46 = 0; f4E = 0; f09 =
 * 1; state = 0. */
void func_80117758(void *record) {
    StgRec *r = (StgRec *)record;

    func_800322A8((u8 *)r, 0xF, 0);
    *(s16 *)((u8 *)r + 0x514) /* PS1-layout */ = 0x3C;
    r->f44 = 0x200;
    r->f46 = 0;
    r->f4E = 0;
    r->f09 = 1;
    r->state = 0;
}

/* Clears the halfword at +0x516, then calls func_80117758. */
void func_801177AC(u8 *record_bytes) {
    /* PS1-layout: halfword at +0x516 of an unidentified record */
    *(s16 *)(record_bytes + 0x516) = 0;
    func_80117758(record_bytes);
}

/* func_800322A8(rec, 1, 0); the halfword at +0x514 = 0x78; f44 = 0x100; f46 = 0; f4E = 0; f09 = 2;
 * state = 0. */
void func_801177CC(StgRec *record) {
    func_800322A8((u8 *)record, 1, 0);
    *(s16 *)((u8 *)record + 0x514) /* PS1-layout */ = 0x78;
    record->f44 = 0x100;
    record->f46 = 0;
    record->f4E = 0;
    record->f09 = 2;
    record->state = 0;
}

/* func_800322A8(rec, 6, 0); f44 = 0; f46 = 0; f4E = 0; f09 = 4; state = 0. */
void func_80117820(StgRec *record) {
    func_800322A8((u8 *)record, 6, 0);
    record->f44 = 0;
    record->f46 = 0;
    record->f4E = 0;
    record->f09 = 4;
    record->state = 0;
}

/* func_800322A8(rec, 9, 0); the halfword at +0x516 = 0x3C; f44 = 0x400; f46 = 0; f4E = 0; the word
 * at +0x510 = byte +0xA of the f02 table record (D_8009884C) | 0x01000000; func_8001A050(0x1B9,
 * pos); f09 = 5; state = 0. */
void func_80117868(StgRec *r) {
    s32 flags;

    func_800322A8((u8 *)r, 9, 0);
    flags = PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[0xA];
    *(s16 *)((u8 *)r + 0x516) = 0x3C; /* PS1-layout */
    r->f44 = 0x400;
    r->f46 = 0;
    r->f4E = 0;
    *(s32 *)((u8 *)r + 0x510) = flags | 0x01000000; /* PS1-layout */
    func_8001A050(0x1B9, &r->pos);
    r->f09 = 5;
    r->state = 0;
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801178F0(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

/* f08 = 0, f09 = 0 and the word at +0 = D_80132B2C[arg1]. */
void func_80117910(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->f08 = 0;
    v = D_80132B2C[arg1];
    arg0->f09 = 0;
    *(u32 *)((u8 *)arg0 + 0x0) = v; /* PS1-layout: a word over f00 and the bytes after it */
}

extern u32 D_80132BAC[];

/* state = 0, f0B = 0 and the word at +4 = D_80132BAC[arg1]. */
void func_80117930(void *arg0, s32 arg1) {
    StgRec *r = (StgRec *)arg0;

    u32 v;

    r->state = 0;
    v = D_80132BAC[arg1]; /* load kept before the f0B store: the original stores f0B between the load and the f04 store */
    r->f0B = 0;
    *(u32 *)((u8 *)r + 0x4) /* PS1-layout */ = v;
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

/* Runs two script tracks of tracks (script pointer, position, wait count). For each track, when its
 * wait is 0 and the script byte at its position is not 0x7E: if the byte is 0x7F the position is
 * reset to 0 first (the byte at the new position is not rechecked); then func_8002D320(rec's f88,
 * 0xE000D for track 0 / 0x10000F for track 1, func_8002D404(byte, 0x3E, 0x3A, 4)) is called, the
 * wait becomes the next script byte and the position advances by 2. When the wait is nonzero it is
 * decremented instead. */
void func_80117950(StgRec *record, s32 cur) {
    StgScriptPair *tracks = PS1_P(StgScriptPair, cur);

    if (tracks->wait0 == 0) {
        if (PS1_P(s8, tracks->tab0)[tracks->pos0] != 0x7E) {
            if (PS1_P(s8, tracks->tab0)[tracks->pos0] == 0x7F) {
                tracks->pos0 = 0;
            }
            func_8002D320(record->f88, 0xE000D, func_8002D404(PS1_P(s8, tracks->tab0)[tracks->pos0], 0x3E, 0x3A, 4));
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
            func_8002D320(record->f88, 0x10000F, func_8002D404(PS1_P(s8, tracks->tab1)[tracks->pos1], 0x3E, 0x3A, 4));
            tracks->wait1 = PS1_P(u8, tracks->tab1)[tracks->pos1 + 1];
            tracks->pos1 = tracks->pos1 + 2;
        }
    } else {
        tracks->wait1 = tracks->wait1 - 1;
    }
}

/* f00 |= 2 (mask 0x02), func_8002F9C4(rec, 0), f158 = 0x02000200, the word over f15C and f15E =
 * 0x200 and then f15E = 0x4210, f78 = 0. */
#ifdef NON_MATCHING
void func_80117AB4(StgRec *record) {
    record->f00 = (u8) (record->f00 | 2);
    func_8002F9C4((u8 *)record, 0);
    record->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)record + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    record->f15E = 0x4210;
    record->f78 = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80117AB4);
#endif

/* Initializes a record through func_80117AB4, advances its phase byte f08,
 * then passes the record and owner to func_80118138. Used as a two-argument
 * stage handler; the initializer may change f08 before the increment. */
#ifdef NON_MATCHING
void func_80117B0C(void *record, void *owner) {
    StgRec *rec = (StgRec *)record;

    func_80117AB4(rec);
    rec->f08++;
    func_80118138(rec, owner);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80117B0C);
#endif

/* When record's f09 == 0: func_80117910(owner, 0), func_80117930(owner, 0), func_800322A8(record, 0x11,
 * 0) and record's f09++. */
void func_80117B58(StgRec *record, StgRec *owner) {
    if (record->f09 == 0) {
        func_80117910(owner, 0);
        func_80117930(owner, 0);
        func_800322A8((u8 *)record, 0x11, 0);
        record->f09++;
    }
}
