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
/* Switch on the byte at +9 (f09). Case 0: func_800322A8(rec, 0x11, 0) and f09++. Case 1:
 * func_80032488(rec) and f09++. Case 3: func_80117930(owner, 9), func_80117910(owner, 5), f09++,
 * then falls into case 4, which calls func_80032488(rec). Cases 2 and 5 do nothing. */
void func_80117BCC(StgRec *h, StgRec *owner) {
    u8 *record_bytes = (u8 *)h;
    switch (record_bytes[9]) { /* PS1-layout: record_bytes is a u8 * view of the record */
    case 0:
        func_800322A8(record_bytes, 0x11, 0);
        goto next;
    case 1:
        func_80032488(record_bytes);
    next:
        record_bytes[9]++; /* PS1-layout: record_bytes is a u8 * view of the record */
        break;
    case 3:
        func_80117930(owner, 9);
        func_80117910(owner, 5);
        record_bytes[9]++; /* PS1-layout: record_bytes is a u8 * view of the record */
        /* fallthrough */
    case 4:
        func_80032488(record_bytes);
        break;
    case 2:
    case 5:
        break;
    }
}

/* Switch on f09. Case 0: func_80117930(owner, 1), func_80117910(owner, 1), func_800322A8(rec,
 * 0x12, 0), f09++. Cases 1 and 3: func_80032488(rec). Case 2: f56 = 0, func_800322A8(rec, 0x13,
 * 0), f09++. Then, whatever f09 was, switches on D_800C4C58: 0x32 calls func_80117930(owner, 4),
 * 0x78 calls func_80117930(owner, 1). */
void func_80117C8C(StgRec *record, StgRec *owner) {
    switch (record->f09) {
    case 0:
        func_80117930(owner, 1);
        func_80117910(owner, 1);
        func_800322A8((u8 *)record, 0x12, 0);
        record->f09++;
        break;
    case 1:
    case 3:
        func_80032488(record);
        break;
    case 2:
        record->f56 = 0;
        func_800322A8((u8 *)record, 0x13, 0);
        record->f09++;
        break;
    }
    switch (D_800C4C58) {
    case 0x32:
        func_80117930(owner, 4);
        break;
    case 0x78:
        func_80117930(owner, 1);
        break;
    }
}

/* Switch on f09. Case 0: func_800322A8(rec, 0x14, 0), f09++. Cases 1 and 3: func_80032488(rec).
 * Case 2: func_800322A8(rec, 0, 0), f09++. Then switches on D_800C4C58: 0 calls
 * func_80117910(arg1, 2) and func_80117930(arg1, 5); 0x96 calls func_80117930(arg1, 2). */
void func_80117D98(StgRec *arg0, StgRec *arg1) {
    switch (arg0->f09) {
    case 0:
        func_800322A8((u8 *) arg0, 0x14, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        break;
    case 1:
    case 3:
        func_80032488((u8 *) arg0);
        break;
    case 2:
        func_800322A8((u8 *) arg0, 0, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        break;
    }
    switch (D_800C4C58) {
    case 0x0:
        func_80117910(arg1, 2);
        func_80117930(arg1, 5);
        break;
    case 0x96:
        func_80117930(arg1, 2);
        break;
    }
}

/* Calls func_80032488(rec), then switches on D_800C4C58: 0 calls func_80117910(owner, 1) and
 * func_80117930(owner, 4); 0x82 calls func_80117930(owner, 4); 0x78 and 0xBE call
 * func_80117930(owner, 1). */
void func_80117E8C(StgRec *record, StgRec *owner) {
    func_80032488(record);
    /* matching form: func_80117930 is called in each arm; one call after the switch (the argument chosen per arm) changes 15 lines and shrinks the function from 160 to 140 bytes */
    switch (D_800C4C58) {
    case 0x0:
        func_80117910(owner, 1);
        func_80117930(owner, 4);
        break;
    case 0x82:
        func_80117930(owner, 4);
        break;
    case 0x78:
    case 0xBE:
        func_80117930(owner, 1);
        break;
    }
}

/* Calls func_80032488(rec), then switches on D_800C4C58: 0 calls func_80117910(owner, 1) and
 * func_80117930(owner, 1); 0x28, 0x78 and 0x104 call func_80117930(owner, 4); 0x6E, 0xE6 and 0x17C
 * call func_80117930(owner, 1). */
void func_80117F2C(StgRec *record, StgRec *owner) {
    func_80032488(record);
    /* matching form: func_80117930 is called in each arm and the three identical arguments-4 arms stay apart; merged into one arm they change 20 lines and shrink the function from 240 to 212 bytes */
    switch (D_800C4C58) {
    case 0x0:
        func_80117910(owner, 1);
        func_80117930(owner, 1);
        break;
    case 0x28:
        func_80117930(owner, 4);
        break;
    case 0x78:
        func_80117930(owner, 4);
        break;
    case 0x104:
        func_80117930(owner, 4);
        break;
    case 0x17C:
    case 0xE6:
    case 0x6E:
        func_80117930(owner, 1);
        break;
    }
}

/* Calls func_80032488(record); unused is unused. */
void func_8011801C(StgRec *record, StgRec *unused) {
    func_80032488(record);
}

/* Byte f09: 0 calls func_800322A8(rec, 0x15, 0) and increments f09; 1 calls func_80032488(rec);
 * other values do nothing. Then, whatever f09 was, switches on D_800C4C58: 0 calls
 * func_80117910(owner, 3) and func_80117930(owner, 3); 0x14 and 0x3C call func_80117930(owner, 6);
 * 0x28 and 0x91 call func_80117930(owner, 3). */
void func_8011803C(StgRec *h, StgRec *owner) {
    u8 *record_bytes = (u8 *)h;
    s32 s = record_bytes[9]; /* PS1-layout: record_bytes is a u8 * view of the record */

    if (s != 1) {
        if (s < 2) {
            if (s == 0) {
                func_800322A8(record_bytes, 0x15, 0);
                record_bytes[9]++; /* PS1-layout: record_bytes is a u8 * view of the record */
            }
        }
    } else {
        func_80032488(record_bytes);
    }
    /* matching form: func_80117930 is called in each arm and the arms for 0x14 and 0x3C stay apart; merged they change 8 lines and shrink the function from 252 to 244 bytes */
    switch (D_800C4C58) {
    case 0x0:
        func_80117910(owner, 3);
        func_80117930(owner, 3);
        break;
    case 0x14:
        func_80117930(owner, 6);
        break;
    case 0x3C:
        func_80117930(owner, 6);
        break;
    case 0x28:
    case 0x91:
        func_80117930(owner, 3);
        break;
    }
}

extern u32 D_80132BD4[];
typedef void StgFnRecRec(StgRec *, StgRec *);

/* Handler of the table D_80132C18 (StgFnSub shape: record and sub-record): when D_80132BD4 has an entry for the stage
 * D_800C4C51, saves the previous position, fixed-point position and rotation, runs that entry with the sub-record,
 * then func_80117950, and calls func_8002C8CC with 0x64 and 0x200. */
void func_80118138(void *h, void *owner) {
    StgRec *record = (StgRec *)h;
    StgMove *m = (StgMove *)record;
    u8 *stage_idx = &D_800C4C51;

    if (D_80132BD4[*stage_idx] != 0) {
        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        PS1_FN(StgFnRecRec, D_80132BD4[*stage_idx])(record, (StgRec *)owner);
        func_80117950(record, PS1_A(owner));
        func_8002C8CC((u8 *)record, 0x64, 0x200, 0);
    }
}

/* Calls the function at D_80132C18[f08] with (rec, &rec->f4E0); unused is unused. */
void func_80118234(void *record, void *unused) {
    StgRec *r = (StgRec *)record;

    PS1_FN(StgFnSub, D_80132C18[r->f08])(record, &r->f4E0);
}

#ifdef NON_MATCHING
/* Initializes the actor and owner states (4 and 7), starts animation 0x16,
 * then advances the actor phase after all callees have returned. */
void func_80118270(void *record, void *owner) {
    StgRec *rec = (StgRec *)record;

    func_80117AB4(rec);
    func_80117910(owner, 4);
    func_80117930(owner, 7);
    func_800322A8((u8 *)rec, 0x16, 0);
    rec->f08++;
}
#else
void func_80118270(void *rec, void *owner);
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118270);
#endif

/* With SCENE_STATE_BYTE == 1, switches on D_800C4C58: 0x73 and 0x46 call func_80117930(owner, 8);
 * 0xAF and 0x64 call func_80117930(owner, 7); 0xE6 increments D_800C4C4E. Always then calls
 * func_80032488(record). */
void func_801182DC(void *record, void *owner) {
    if (SCENE_STATE_BYTE == 1) {
        switch (D_800C4C58) {
        case 0x73:
        case 0x46:
            func_80117930(owner, 8);
            break;
        case 0xAF:
        case 0x64:
            func_80117930(owner, 7);
            break;
        case 0xE6:
            D_800C4C4E += 1;
            break;
        }
    }
    func_80032488(record);
}

/* Calls the function at D_80132C20[f08] with (rec, &rec->f4E0), then func_80117950(rec, the PS1
 * address of owner). */
void func_801183A4(void *h, void *owner) {
    StgRec *record = (StgRec *)h;

    PS1_FN(StgFnSub, D_80132C20[record->f08])(record, &record->f4E0);
    func_80117950(record, PS1_A(owner));
}

/* Calls the function at D_80132C28[f03] with (rec, &rec->f4E0). */
void func_80118404(ObjHdr *h) {
    StgRec *record = (StgRec *)h;

    PS1_FN(StgFnSub, D_80132C28[record->f03])(record, &record->f4E0);
}

/* Copies pos, fix and rot to pos2, fix2 and rot2 and fAD = fAC. Calls the function at
 * D_80132C30[f08] with (rec, D_800C4C48, f4E0), then func_80119114(rec, f4E0). When fAC != fAD
 * it calls func_800322A8(rec, fAC, the halfword f02 of the sub-record), else func_80032488(rec).
 * When the byte at +0x12 of the sub-record is nonzero, calls func_8002C8CC(rec, 0x80, 0x200, 0).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit c932ec194 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80118440(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1;
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = arg0->f4E0;
    PS1_FN(StgFnArgs, D_80132C30[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_80119114(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) { /* PS1-layout: byte +0x12 of f4E0 through a byte pointer */
        func_8002C8CC((u8 *)arg0, 0x80, 0x200, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118440);
#endif

/* An init step of a stage object (st1a): sets the record's flags, pose and the two colour words (f158, f15C/f15E), clears f78, sets
 * fAD to 0xFF and the first two halfwords of the init block to 0, runs the two init calls func_801190C4 / func_801190EC on the
 * block, then splits on f03: 0 gives colour 0x421, fAC 1, init byte 0x12 = 0 and state f08 = 1; otherwise colour 0x4210, fAC 0,
 * byte 0x12 = 1 and f08 = 2. Ends with f09, state and f0B cleared. rec: the object; scene: unused (the scene record); init: its
 * 0x14-byte init block. What the init block holds is not known, so the name stays. */
#ifdef NON_MATCHING
void func_80118560(StgRec *rec, void *scene, void *block) {
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    rec->f78 = 0;
    rec->fAD = 0xFF;
    *(s16 *)((u8 *)block + 0x0) = 0; /* PS1-layout */
    *(s16 *)((u8 *)block + 0x2) = 0; /* PS1-layout */
    func_801190C4(rec, block, 0);
    func_801190EC(rec, block, 0);
    if (rec->f03 == 0) {
        rec->f15E = 0x421;
        rec->fAC = 1;
        *((u8 *)block + 0x12) = 0; /* PS1-layout */
        rec->f08 = 1;
    } else {
        rec->f15E = 0x4210;
        rec->fAC = 0;
        *((u8 *)block + 0x12) = 1; /* PS1-layout */
        rec->f08 = 2;
    }
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118560);
#endif

typedef struct {
    u16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    u8 pad04[0xE];
    u8 f12;         /* 0x12 */
    u8 pad13;
} StgTab118;
PS1_LAYOUT(StgTab118, 0x14);

/* Table handler: switch on f09 (0 to 17), keyed on the other record scene's f09 and f10. Most
 * states wait for particular (scene->f09, scene->f10) values, then call func_801190C4 /
 * func_801190EC on the 0x4E0 sub-record with a table index, and/or set fAC, sub f02 = 0 and
 * f09++; states 0, 1, 2, 12, 14, 16 and 17 first set fAD = 0xFF. State 1 steps sub f00 and sets
 * f15E = ((f00 >> 3) + 1) * 0x421 (as s16) until it equals 0x4210, then clears f00 and f09++.
 * State 4 (scene f09 0xC, f10 1) sets sub f12 = 1 and subtracts 0x100 from pos.z and fix.z. State
 * 15 waits for fA4 == 0x27; state 16 clears sub f12 on scene f09 0x21, f10 1; state 17 does
 * nothing more. */
void func_80118638(StgRec *record, void *scene_data, void *sub_data) {
    StgRec *scene = (StgRec *)scene_data; /* the table's type passes void *: the scene record and the 0x4E0 sub-record */
    StgTab118 *sub = (StgTab118 *)sub_data; /* PS1-layout: the 0x14-byte sub-record at 0x4E0 */
    s32 x;
    s16 c; /* narrow on purpose: the original compares the sign-extended product with 0x4210 */
    u16 z; /* narrow on purpose: the original shifts the halfword it has just stored */

    switch (record->f09) {
    case 0:
        record->fAD = 0xFF;
        if (scene->f09 == 6 && scene->f10 == 0x3C) {
            record->f09 += 1;
        }
        break;
    case 1:
        record->fAD = 0xFF;
        sub->f00 += 1;
        x = ((s16)sub->f00 >> 3) + 1;
        c = x * 0x421;
        record->f15E = c;
        if (c == 0x4210) {
            sub->f00 = 0;
            record->f09 += 1;
        }
        break;
    case 2:
        record->fAD = 0xFF;
        if (scene->f09 == 8) {
            if (scene->f10 == 0x1E) {
                func_801190C4(record, (StgInitA *)sub, 8);
                break;
            }
        }
        if (scene->f09 == 0xA && scene->f10 == 0xA) {
            func_801190C4(record, (StgInitA *)sub, 9);
            func_801190EC(record, (StgInitB *)sub, 9);
            record->f09 += 1;
        }
        break;
    case 3:
        if (scene->f09 == 0xB && scene->f10 == 0x1E) {
            record->fAC = 2;
            sub->f02 = 0;
            record->f09 += 1;
        }
        break;
    case 4:
        if (scene->f09 == 0xC && scene->f10 == 1) {
            sub->f12 = 1;
            z = record->pos.z - 0x100;
            record->pos.z = z;
            ((StgMove *)record)->fix.z = (u32)z << 16;
        }
        if (record->fA7 == -1) {
            record->fAC = 3;
            sub->f02 = 0;
            record->f09 += 1;
        }
        break;
    case 5:
        if (scene->f09 == 0xD && scene->f10 == 1) {
            record->fAC = 4;
            sub->f02 = 0;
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
                func_801190C4(record, (StgInitA *)sub, 10);
                func_801190EC(record, (StgInitB *)sub, 10);
                break;
            case 0x69:
            case 0xC0:
            case 0xEB:
            case 0x14D:
                func_801190C4(record, (StgInitA *)sub, 1);
                func_801190EC(record, (StgInitB *)sub, 1);
                break;
            case 0x16D:
                func_801190C4(record, (StgInitA *)sub, 3);
                func_801190EC(record, (StgInitB *)sub, 0xB);
                break;
            case 0x17C:
                func_801190EC(record, (StgInitB *)sub, 0xC);
                break;
            case 0x1AE:
                func_801190EC(record, (StgInitB *)sub, 3);
                break;
            }
        } else if (scene->f09 == 0xF && scene->f10 == 1) {
            func_801190C4(record, (StgInitA *)sub, 4);
            func_801190EC(record, (StgInitB *)sub, 4);
        } else if (scene->f09 == 0x10 && scene->f10 == 1) {
            func_801190C4(record, (StgInitA *)sub, 3);
            func_801190EC(record, (StgInitB *)sub, 5);
            record->f09 += 1;
        }
        break;
    case 7:
        if (scene->f09 == 0x10) {
            switch (scene->f10) {
            case 0xA:
                func_801190EC(record, (StgInitB *)sub, 0xC);
                break;
            case 0x23:
                func_801190EC(record, (StgInitB *)sub, 5);
                break;
            case 0x50:
                func_801190C4(record, (StgInitA *)sub, 5);
                func_801190EC(record, (StgInitB *)sub, 0xC);
                break;
            case 0x82: /* identical to case 0x50, kept apart: merged arms compile to one block, the original has two */
                func_801190C4(record, (StgInitA *)sub, 5);
                func_801190EC(record, (StgInitB *)sub, 0xC);
                break;
            case 0x64:
            case 0xB4:
                func_801190EC(record, (StgInitB *)sub, 3);
                break;
            case 0xC8:
                func_801190C4(record, (StgInitA *)sub, 6);
                func_801190EC(record, (StgInitB *)sub, 0xC);
                break;
            case 0x122:
                func_801190EC(record, (StgInitB *)sub, 6);
                break;
            case 0x12C:
                record->fAC = 5;
                sub->f02 = 0;
                record->f09 += 1;
                break;
            }
        }
        break;
    case 8:
        if (scene->f09 == 0x10) {
            if (scene->f10 == 0x140) {
                func_801190C4(record, (StgInitA *)sub, 4);
                func_801190EC(record, (StgInitB *)sub, 0xD);
            } else if (scene->f10 == 0x168) {
                func_801190EC(record, (StgInitB *)sub, 7);
            }
        } else if (scene->f09 == 0x12 && scene->f10 == 1) {
            record->f56 = 0x100;
            func_801190C4(record, (StgInitA *)sub, 4);
            func_801190EC(record, (StgInitB *)sub, 4);
            record->fAC = 4;
            sub->f02 = 0;
            record->f09 += 1;
        }
        break;
    case 9:
        if (scene->f09 == 0x12) {
            switch (scene->f10) {
            case 0x1E:
                func_801190EC(record, (StgInitB *)sub, 0xD);
                break;
            case 0x78:
                record->fAC = 6;
                sub->f02 = 0;
                break;
            case 0xDC:
                func_801190EC(record, (StgInitB *)sub, 4);
                break;
            }
        } else if (scene->f09 == 0x14 && scene->f10 == 1) {
            func_801190C4(record, (StgInitA *)sub, 1);
            func_801190EC(record, (StgInitB *)sub, 1);
            record->f09 += 1;
        }
        break;
    case 10:
        if (scene->f09 == 0x14) {
            switch (scene->f10) {
            case 0x14:
                func_801190C4(record, (StgInitA *)sub, 4);
                func_801190EC(record, (StgInitB *)sub, 0xA);
                break;
            case 0x9F: /* the three arms are identical, kept apart as the original has three blocks */
                func_801190C4(record, (StgInitA *)sub, 4);
                func_801190EC(record, (StgInitB *)sub, 0xA);
                break;
            case 0x116:
                func_801190C4(record, (StgInitA *)sub, 4);
                func_801190EC(record, (StgInitB *)sub, 0xA);
                break;
            case 0x87:
            case 0xFE:
            case 0x1A4:
                func_801190C4(record, (StgInitA *)sub, 1);
                func_801190EC(record, (StgInitB *)sub, 1);
                break;
            case 0x1A9:
                func_801190C4(record, (StgInitA *)sub, 7);
                record->fAC = 7;
                sub->f02 = 0;
                break;
            case 0x217:
                func_801190EC(record, (StgInitB *)sub, 4);
                break;
            case 0x1AE:
            case 0x230:
                func_801190EC(record, (StgInitB *)sub, 0xD);
                break;
            }
        } else if (scene->f09 == 0x15 && scene->f10 == 1) {
            record->f56 = 0x400;
            record->fAC = 4;
            sub->f02 = 0;
            func_801190C4(record, (StgInitA *)sub, 4);
            func_801190EC(record, (StgInitB *)sub, 8);
            record->f09 += 1;
        }
        break;
    case 11:
        if (scene->f09 == 0x16) {
            switch (scene->f10) {
            case 0x28:
            case 0x69:
            case 0xBE:
                func_801190EC(record, (StgInitB *)sub, 8);
                break;
            case 0xA:
            case 0x3C:
            case 0x78:
            case 0xC8:
                func_801190EC(record, (StgInitB *)sub, 0xE);
                break;
            }
        } else if (scene->f09 == 0x17 && scene->f10 == 1) {
            record->f56 = 0;
            record->fAC = 8;
            sub->f02 = 0;
            func_801190C4(record, (StgInitA *)sub, 1);
            func_801190EC(record, (StgInitB *)sub, 1);
            record->f09 += 1;
        }
        break;
    case 12:
        record->fAD = 0xFF;
        if (scene->f09 == 0x18 && scene->f10 == 0xA) {
            record->f09 += 1;
        }
        break;
    case 13:
        if (scene->f09 == 0x19 && scene->f10 == 1) {
            record->fAC = 9;
            sub->f02 = 0;
            record->f09 += 1;
        }
        break;
    case 14:
        record->fAD = 0xFF;
        if (scene->f09 == 0x1E) {
            switch (scene->f10) {
            case 0x1E:
            case 0x5A:
            case 0xFA:
            case 0x19A:
                func_801190C4(record, (StgInitA *)sub, 10);
                func_801190EC(record, (StgInitB *)sub, 10);
                break;
            case 0x3C:
            case 0xDC:
            case 0x190:
            case 0x1D6:
                func_801190C4(record, (StgInitA *)sub, 1);
                func_801190EC(record, (StgInitB *)sub, 1);
                break;
            }
        } else if (scene->f09 == 0x1F && scene->f10 == 0xA) {
            func_801190C4(record, (StgInitA *)sub, 0xA);
            func_801190EC(record, (StgInitB *)sub, 0xA);
            record->f09 += 1;
        }
        break;
    case 15:
        if (scene->f09 == 0x1F && scene->f10 == 0x14) {
            func_801190C4(record, (StgInitA *)sub, 1);
            func_801190EC(record, (StgInitB *)sub, 1);
        }
        if (record->fA4 == 0x27) {
            record->fAC = 9;
            sub->f02 = 0x27;
            record->f09 += 1;
        }
        break;
    case 16:
        record->fAD = 0xFF;
        if (scene->f09 == 0x21 && scene->f10 == 1) {
            sub->f12 = 0;
            record->f09 += 1;
        }
        break;
    case 17:
        record->fAD = 0xFF;
        break;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_801190BC(StgRec *unused, void *unused1, void *unused2) {}

/* Sets fE = 0, fC = 0, fD = -1 and f04 = D_80132D38[script_index] on the init record cursor. */
void func_801190C4(void *unused, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_80132D38[script_index];
}

/* Sets f11 = 0, fF = 0, f10 = -1 and f08 = D_80132D64[script_index] on the init record cursor. */
void func_801190EC(void *unused, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_80132D64[script_index];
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
/* The same function as st1a's func_80111C40 (identical asm: tools/families.py), with this copy's own sound constants 0xE000D and 0x10000F. */
/* Steps two byte-sequence cursors supplied by the caller and updates
 * their current and previous bytes. A changed byte calls the sound helpers
 * with constants 0xE000D or 0x10000F; the sequences are unidentified. */
void func_80119114(StgRec *rec, void *cursors) {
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
        func_8002D320(rec->f88, 0xE000D, func_8002D404((s8)sequence_pair->cur1, 0x3E, 0x3A, 4));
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
        func_8002D320(rec->f88, 0x10000F, func_8002D404((s8)sequence_pair->cur2, 0x3E, 0x3A, 4));
    }
    sequence_pair->prev2 = sequence_pair->cur2;
}

extern u32 D_80132DA0[];
extern s16 D_800B521E;
/* The head of the sub-record at 0x440 (PS1-layout): `flags.w` is the packed view of the flags halfword (+0x440) and the random
 * halfword (+0x442, `s->f02 = rand()` in func_80119714), read whole; `flags.h` is the flags halfword written alone. Word +0x18. */
typedef struct {
    union {
        u32 w;
        u16 h;
    } flags;         /* 0x00 */
    u8 pad04[0x14];
    u32 f18;         /* 0x18 */
} StgFoeFlags;
PS1_LAYOUT(StgFoeFlags, 0x1C);


/* Per-frame handler of a foe-type stage object: runs the state handler D_80132DA0[f08], then, while the
 * halfword at +0x4BA is below 2, sets flag 0x200 of the sub-record if D_800B521E <= 0 (also arming +0x4BA/+0x4B8 and
 * sound 0x1E9 when mask 0x10200 of the packed word is clear: flag 0x200 and the low bit of the random halfword), else clears
 * it. Always clears sub word +0x18. */
void func_8011925C(ObjHdr *h) {
    StgFoeFlags *sub; /* the 0x440 sub-record, taken after the state handler */

    PS1_FN(StgFn, D_80132DA0[((StgRec *)h)->f08])((StgRec *)h);
    sub = (StgFoeFlags *)((u8 *)h + 0x440); /* PS1-layout */
    if (*(s16 *)((u8 *)h + 0x4BA) < 2) { /* PS1-layout */
        if (D_800B521E <= 0) {
            if (!(sub->flags.w & 0x10200)) {
                *(s16 *)((u8 *)h + 0x4BA) = 2; /* PS1-layout */
                *(s16 *)((u8 *)h + 0x4B8) = 0x3C; /* PS1-layout */
                func_8001A050(0x1E9, &((StgMove *)h)->pos);
            }
            sub->flags.h |= 0x200;
        } else {
            sub->flags.h &= 0xFDFF;
        }
    }
    sub->f18 = 0;
}

extern s32 D_80139738[5];

/* The sub-record at 0x440 of the record as func_80119320 initialises it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 f00;         /* 0x00 */
    u8 pad02[0x2];
    u32 f04;         /* 0x04 */
    u32 f08;         /* 0x08 */
    u32 fC;          /* 0x0C */
    u8 pad10[0x8];
    u32 f18;         /* 0x18 */
    u32 f1C;         /* 0x1C */
    u8 pad20[0x32];
    s8 f52;          /* 0x52 */
    s8 f53;          /* 0x53 */
    u32 f54;         /* 0x54 */
    u32 f58;         /* 0x58, address of an effect object */
    u32 f5C;         /* 0x5C, address of an effect object */
    u32 f60;         /* 0x60, address of an effect object */
    u32 f64;         /* 0x64, address of an effect object */
    u8 pad68[0x8];
    u16 f70;         /* 0x70 */
    u8 f72;          /* 0x72 */
    u8 f73;          /* 0x73 */
    u32 f74;         /* 0x74, address of the list of thresholds */
    u16 f78;         /* 0x78 */
    s16 f7A;         /* 0x7A */
    u8 f7C;          /* 0x7C */
    u8 f7D;          /* 0x7D */
    u8 f7E;          /* 0x7E */
    u8 f7F;          /* 0x7F */
} StgFoeInit;
PS1_LAYOUT(StgFoeInit, 0x80);

/* The head of the effect object func_80031518 hands out, as this initialiser fills it (PS1-layout). */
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

void func_80119714(StgRec *arg0);

/* Sets the colour halfword (the pad of the 16 vectors from 0x180) of a foe record to c. */
static inline void Foe_set_tint(StgRec *rec, u16 c) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        *(s16 *)((u8 *)rec + 0x186 + i * 8) = c; /* PS1-layout: the pad halfword of the 16 vectors from 0x180 (the loop runs past f180[10]) */
    }
}

/* Initialises a foe record: sets bit 1 of f00, calls func_8002F9C4, sets the pad halfwords of the 16 vectors from 0x180 to 0x4210 and
 * clears fields of the record and of the block at +0x440 (f00 = 0x26, f7A = -1). Four times it calls func_80031518 and stores the result in
 * f58/f5C/f60/f64 of the block; when it is non-null it sets *e = 1, f02 = 0x34, fC = the record's f01, fD = 5/0xA/6/0xB and bit 5 of f06.
 * It sets f6E/fB0/fB2 to byte 8 of the entry D_8009884C[f02] shifted left 7, fills D_80139738 with f6E/10 times 9, 6, 4 and 1 followed by
 * -1 and stores its address in the block's f74, sets f08 = 1 and f09 = 0, and calls func_800322A8(rec, 0, 0), Hud_row_take(rec, 0, 0, 0x81,
 * 0x805058) and func_80119714. */
#ifdef NON_MATCHING
void func_80119320(StgRec *rec) {
    StgFoeInit *s = (StgFoeInit *)((u8 *)rec + 0x440); /* PS1-layout */
    u8 *e;
    s32 hp;

    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: word over f15C and f15E; the halfword store of f15E below overlaps it, as the original has it; matching: this halfword store stays although the word store already clears those bits (removing it changes ten listing lines and shrinks the function by 4 bytes) */
    rec->f15E = 0;
    Foe_set_tint(rec, 0x4210);
    rec->f54 = 0;
    rec->f58 = 0;
    *(u32 *)((u8 *)rec + 0x64) = 0; /* PS1-layout: word over f64 and f66 */
    *(u32 *)((u8 *)rec + 0x44) = 0; /* PS1-layout: word over f44 and f46 */
    *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: word over f48 and f4A */
    s->f00 = 0x26;
    s->f04 = 0;
    s->f08 = 0;
    s->f18 = 0;
    s->f1C = 0;
    func_80036478((u8 *)s + 0x28 /* PS1-layout */, 0, -0x60);
    s->fC = 0;
    s->f52 = 0;
    s->f53 = 0;
    s->f54 = 0;
    s->f70 = 0;
    s->f72 = 0;
    s->f73 = 0;
    s->f7A = -1;
    s->f78 = 0;
    s->f7E = 0;
    s->f7C = 0;
    s->f7D = 0;
    s->f7F = 0;
    e = func_80031518();
    s->f58 = PS1_A(e);
    if (e != NULL) {
        *e = 1;
        /* s->f58 read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, s->f58)->f02 = 0x34;
        PS1_P(StgFoeEff, s->f58)->fC = rec->f01;
        PS1_P(StgFoeEff, s->f58)->fD = 5;
        *(s8 *)((u8 *)rec + 0x10F) = -1; /* PS1-layout */
        PS1_P(StgFoeEff, s->f58)->f06 |= 0x20;
    }
    e = func_80031518();
    s->f5C = PS1_A(e);
    if (e != NULL) {
        *e = 1;
        /* s->f5C read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, s->f5C)->f02 = 0x34;
        PS1_P(StgFoeEff, s->f5C)->fC = rec->f01;
        PS1_P(StgFoeEff, s->f5C)->fD = 0xA;
        *(s8 *)((u8 *)rec + 0x123) = -1; /* PS1-layout */
        PS1_P(StgFoeEff, s->f5C)->f06 |= 0x20;
    }
    e = func_80031518();
    s->f60 = PS1_A(e);
    if (e != NULL) {
        *e = 1;
        /* s->f60 read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, s->f60)->f02 = 0x34;
        PS1_P(StgFoeEff, s->f60)->fC = rec->f01;
        PS1_P(StgFoeEff, s->f60)->fD = 6;
        *(s8 *)((u8 *)rec + 0x113) = -1; /* PS1-layout */
        PS1_P(StgFoeEff, s->f60)->f06 |= 0x20;
    }
    e = func_80031518();
    s->f64 = PS1_A(e);
    if (e != NULL) {
        *e = 1;
        /* s->f64 read again for each store: cached in a local, 22 differing lines (1012 -> 992 B) */
        PS1_P(StgFoeEff, s->f64)->f02 = 0x34;
        PS1_P(StgFoeEff, s->f64)->fC = rec->f01;
        PS1_P(StgFoeEff, s->f64)->fD = 0xB;
        *(s8 *)((u8 *)rec + 0x127) = -1; /* PS1-layout */
        PS1_P(StgFoeEff, s->f64)->f06 |= 0x20;
    }
    hp = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[8] << 7; /* PS1-layout: entry of the table, byte +8 */
    rec->f6E = hp;
    rec->f78 = 0;
    rec->f10 = 0;
    rec->fB0 = hp;
    rec->fB2 = hp;
    /* rec->f6E read again for each threshold: cached in a local, 75 differing lines (1012 -> 884 B) */
    D_80139738[0] = rec->f6E / 10 * 9;
    D_80139738[1] = rec->f6E / 10 * 6;
    D_80139738[2] = rec->f6E / 10 * 4;
    D_80139738[3] = rec->f6E / 10;
    D_80139738[4] = -1;
    s->f74 = PS1_A(D_80139738);
    rec->f08 = 1;
    rec->f09 = 0;
    ((StgStateHw *)rec)->state_f0B = 0; /* matching: the combined state/f0B halfword clear (two named byte clears change three listing lines and add 4 bytes) */
    func_800322A8((u8 *)rec, 0, 0);
    Hud_row_take((u8 *)rec, 0, 0, 0x81, 0x805058);
    func_80119714(rec);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80119320);
#endif

/* Per-tick update of a foe record: copies fAC to fAD and pos/fix/rot to pos2/fix2/rot2, sets the pad halfwords of the 16 vectors from 0x180
 * to 0x4210, stores rand() in f02 of the block at +0x440, calls func_8005D4C0, calls func_8011C260 when bit 2 of the block's f00 is set and
 * runs the handler D_80132DAC[f09]. It then sets the record's f78 from D_80132DE4[block f53] and the block's fC to func_8004B414 when that
 * f78 is nonzero, else to 0. When bit 0 of the block's f00 is set it updates f09 according to its current value (calling func_8011C080 or
 * setting 7 depending on the life f6E), zeroes the state/f0B halfword and clears the bit. It decrements the block's fA and f78 while they
 * are nonzero (f7A = -1 when f78 is 0). When bit 5 of the block's f00 is set it calls func_800322A8(rec, fAC, 0) if fAC differs from fAD,
 * else func_80032488(rec); when the bit is clear it calls func_80033A28 and func_8003346C. It sets f44/f46/f48 to 16 times the change of
 * pos.x/y/z since pos2, calls func_8002C8CC when bit 1 of f00 is set and the first pad halfword is 0x4210, and, when bit 0 of f00 and bit 1
 * of the block's f00 are set, rotates a vector (0, +-0x200, 0) by the matrix at +0x240 and calls func_800341BC with the first pad vector
 * plus the result. */
void func_80119714(StgRec *rec) {
    StgFoeSub *s = (StgFoeSub *)((u8 *)rec + 0x440); /* PS1-layout */
    s32 entry;
    u8 anim; /* matching: u8, the type of fAC (u32 or s32 changes 2 lines) */

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    Foe_set_tint(rec, 0x4210);
    s->f02 = rand();
    func_8005D4C0();
    rec->f0E &= 0xF8;
    rec->f0F &= 0x11;
    if (s->f00 & 4) {
        func_8011C260(rec);
    }
    PS1_FN(StgFn, D_80132DAC[rec->f09])(rec);
    entry = D_80132DE4[s->f53];
    rec->f78 = entry;
    if (entry != 0) {
        s->fC = func_8004B414((u8 *)rec);
    } else {
        s->fC = 0;
    }
    if (s->f00 & 1) {
        switch (rec->f09) {
        case 5:
            /* rec->f6E read again in each test: cached in a local, 40 differing lines (996 -> 1004 B) */
            if (rec->f6E > 0 && --s->f70 != 0) {
                break;
            }
            /* fallthrough */
        case 0:
        case 2:
        case 3:
        case 4:
        case 6:
            if (rec->f6E > 0) {
                func_8011C080(rec);
            } else {
                rec->f09 = 7;
            }
            break;
        case 1:
            rec->f09 = 2;
            break;
        default:
            rec->f09 = 0;
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: state and f0B */
        s->f00 &= 0xFFFE;
    }
    if (s->fA != 0) {
        s->fA = s->fA - 1;
    }
    if (s->f78 != 0) {
        s->f78 = s->f78 - 1;
    } else {
        s->f7A = -1;
    }
    if (s->f00 & 0x20) {
        anim = rec->fAC;
        if (rec->fAD != anim) {
            func_800322A8((u8 *)rec, anim, 0);
        } else {
            func_80032488(rec);
        }
    } else {
        func_80033A28((u8 *)rec);
        func_8003346C((u8 *)rec);
    }
    rec->f44 = ((u16)((StgMove *)rec)->pos.x - (u16)((StgMove *)rec)->pos2.x) * 0x10;
    rec->f46 = ((u16)((StgMove *)rec)->pos.y - (u16)((StgMove *)rec)->pos2.y) * 0x10;
    rec->f48 = ((u16)((StgMove *)rec)->pos.z - (u16)((StgMove *)rec)->pos2.z) * 0x10;
    if ((rec->f00 & 2) && rec->f180[0].pad == 0x4210) {
        func_8002C8CC((u8 *)rec, 0x80, 0x200, 0);
    }
    if ((rec->f00 & 1) && (s->f00 & 2)) {
        s->f38.vx = 0;
        if (s->f00 & 0x400) {
            s->f38.vy = -0x200;
        } else {
            s->f38.vy = 0x200;
        }
        s->f38.vz = 0;
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x240), &s->f38, &s->f40); /* PS1-layout */
        s->f10 = rec->f180[0].vx + s->f40.vx;
        s->f12 = rec->f180[0].vy + s->f40.vy;
        s->f14 = rec->f180[0].vz + s->f40.vz;
        func_800341BC((u8 *)s + 0x10 /* PS1-layout: the 8-byte source */, 0x68, 0, 0x8000, rec->f01,
                      (u8 *)s + 0x18 /* PS1-layout: the object's record */, D_80132DF0[s->f52] | s->f08, 0, 0);
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80119AF8(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

/* The sub-record at 0x440 of the record as func_80119B18 uses it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 f00;        /* 0x00 (0x440) */
    u8 pad02[2];
    s16 f04;        /* 0x04 (0x444) */
    u8 pad06[2];
    s16 f08;        /* 0x08 (0x448) */
    u8 pad0A[0x46];
    s16 f50;        /* 0x50 (0x490) */
    u8 f52;         /* 0x52 (0x492) */
    u8 f53;         /* 0x53 (0x493) */
} StgBobSub;
PS1_LAYOUT(StgBobSub, 0x54);
/* The head of the effect object func_80031518 hands out, as func_80119B18 fills it (PS1-layout). */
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
 * 0, mask 0x20 into f00, f08 from byte +0xA of the D_8009884C entry for f02), takes a slot from
 * func_80031518() and fills it when non-NULL, then falls into state 1: sets f4E from f50 +
 * func_80048E6C(rec) - pos.y, calls func_8002FEA4 with the D_800BBCF8[f04] bob, sets mask 0x01
 * in f00 when f04 is 0x3F, then f04 = (f04 + 1) & 0x3F. */
void func_80119B18(StgRec *record) {
    StgBobSub *s = (StgBobSub *)((u8 *)record + 0x440); /* PS1-layout */
    StgBobEff *o;
    s16 y; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it adds the table entry; an s32 local changes 14 lines and shrinks the function from 392 to 384 bytes */

    switch (record->state) {
    case 0:
        record->state++;
        s->f50 = -0x60;
        record->fAC = 0;
        s->f04 = 0;
        s->f00 |= 0x20;
        s->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xA]; /* PS1-layout: entry of the table, byte +0xA */
        s->f53 = 0;
        s->f52 = 0;
        o = (StgBobEff *)func_80031518();
        if (o != NULL) {
            o->f00 = 1;
            o->f02 = 0x33;
            o->f03 = 0xFD;
            o->f2C = 0xC8;
            o->f2E = 0xC8;
            o->f30 = 0xC8;
            o->f32 = 0x700;
            o->f16 = 0x10;
            o->f18 = 0x10;
            o->f1A = 0x500;
            o->f14 = 0;
            o->fB = 0x3C;
            o->fA = 0;
        }
        /* fallthrough */
    case 1:
        y = s->f50 + func_80048E6C((u8 *)record) - record->pos.y;
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, (D_800BBCF8[s->f04] * 0x100 >> 16) + y, 0); /* matching form: a plain >> 8 of the table entry compiles to lhu, sll 16, sra 24; the original loads it with lh, sra 8 */
        if (s->f04 == 0x3F) {
            s->f00 |= 1;
        }
        s->f04 = ((u16)s->f04 + 1) & 0x3F;
        break;
    }
}

extern s16 D_800BBD38[];

/* The sub-record at 0x440 of the record as func_80119CA0 uses it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 f00;        /* 0x00 (0x440) */
    u16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 (0x444) */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 (0x448) */
    u8 pad0A[2];
    u32 fC;         /* 0x0C */
    u8 pad10[0x40];
    s16 f50;        /* 0x50 (0x490) */
    u8 f52;         /* 0x52 */
    u8 f53;         /* 0x53 */
    s16 f54;        /* 0x54 */
    u8 pad56[0x22];
    s16 f78;        /* 0x78 */
    s16 f7A;        /* 0x7A */
} StgHopSub;
PS1_LAYOUT(StgHopSub, 0x7C);

/* State switch on the sub-record at +0x440. 0 sets fAC = 0xD and f08 from byte +0xB of the
 * D_8009884C entry, and when f7A <= 0 and (f02 & 3) == 0 sets f7A and f78 and calls
 * func_8001A050(0x1E4). 1 waits for fA7 < 0, then fAC = 0xE, f04 = 0x10. 2 turns f56 toward the
 * player, bobs with D_800BBD38[f04] while f04 counts down, and on f04 < 0 sets fAC = 0xF, f54 =
 * 0x78, mask 0x400 in f00. 3 bobs with D_800BBCF8, f04 += 2 (mod 0x40) and counts f54 down while
 * (fC & 0xF00) == 0; once f54 < 0 or (fC & 0xF00) != 0 it sets fAC = 0x10, f08 from byte +0xA
 * and func_8001A050(0x1D4). 4 bobs down; on f04 < 0 sets mask 0x01 and clears mask 0x400 in f00. */
void func_80119CA0(StgRec *record) {
    StgHopSub *t = (StgHopSub *)((u8 *)record + 0x440); /* PS1-layout */
    s16 y; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it uses it */

    switch (record->state) {
    case 0:
        record->fAC = 0xD;
        record->state++;
        t->f04 = 0;
        t->f00 |= 0x20;
        t->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xB]; /* PS1-layout: entry of the table, byte +0xB */
        t->f53 = 1;
        t->f52 = 0;
        if (t->f7A <= 0 && (t->f02 & 3) == 0) {
            t->f7A = 1;
            t->f78 = 0x3C;
            func_8001A050(0x1E4, &record->pos);
        }
        break;
    case 1:
        if (record->fA7 < 0) {
            record->fAC = 0xE;
            record->state++;
            t->f04 = 0x10;
            t->f50 = -0x100;
            t->f52 = 1;
        }
        break;
    case 2:
        record->f56 = (record->f56 + func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, 0x100)) & 0xFFF;
        y = record->pos.y - (t->f50 + func_80048E6C((u8 *)record));
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, D_800BBD38[t->f04] * y >> 12, 0);
        t->f04 -= 1;
        if (t->f04 < 0) {
            record->fAC = 0xF;
            record->state++;
            t->f54 = 0x78;
            t->f50 = 0xC0;
            t->f04 = 0;
            t->f06 = 0;
            t->f52 = 1;
            func_8001A050(0x1D3, &record->pos);
            t->f00 |= 0x400;
        }
        break;
    case 3:
        record->f56 = (record->f56 + func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, 8)) & 0xFFF;
        y = ((PL_WORK *)D_800B51B0)->f3AA + t->f50 - record->pos.y; /* the Player_work cast is inline at each use, as in func_8011A488 (a PL_WORK *pl local grows the frame by 8 bytes) */
        record->f4E = y;
        func_8002FEA4((u8 *)record, record->f4C, (D_800BBCF8[t->f04] * 0x400 >> 16) + y, 0); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        if (record->f4C < 0x600) {
            record->f4C += 0x60;
        }
        t->f04 = (t->f04 + 2) & 0x3F;
        if (t->f06 < 0x40) {
            t->f06 += 4;
        }
        if ((t->fC & 0xF00) == 0) {
            t->f54 -= 1;
            if (t->f54 >= 0) {
                break;
            }
        }
        record->fAC = 0x10;
        record->state++;
        t->f04 = 0x10;
        t->f50 = -0x180;
        t->f52 = 0;
        t->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xA]; /* PS1-layout: entry of the table, byte +0xA */
        func_8001A050(0x1D4, &record->pos);
        break;
    case 4:
        y = record->pos.y - (t->f50 + func_80048E6C((u8 *)record));
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, D_800BBD38[t->f04] * y >> 12, 0);
        t->f04 -= 1;
        if (t->f04 < 0) {
            t->f00 = (t->f00 | 1) & 0xFBFF;
        }
        break;
    }
}

/* The record seen up to its fade block at 0x440 (PS1-layout: StgRec has only pad bytes there): the flags, the fade counter at 0x444, the halfword at 0x448,
 * the position/fixed-point pair at 0x478/0x480 that func_80030150 and func_8002FFC4 work on, and the bytes at 0x492. */
typedef struct {
    u8 pad0[0x440];
    u16 f440;       /* 0x440 */
    u8 pad442[2];
    s16 f444;       /* 0x444 */
    u8 pad446[2];
    s16 f448;       /* 0x448 */
    u8 pad44A[0x2E];
    StgPos f478;    /* 0x478 */
    StgPos32 f480;  /* 0x480 */
    s16 f490;       /* 0x490 */
    u8 f492;        /* 0x492 */
    u8 f493;        /* 0x493 */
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
    u16 f00;        /* 0x00 (0x440) */
    u8 pad02[2];
    s16 f04;        /* 0x04 (0x444) */
    u8 pad06[0x4A];
    s16 f50;        /* 0x50 (0x490) */
} StgTail440B;
PS1_LAYOUT(StgTail440B, 0x52);

/* State switch with the sub-record at +0x440. 0 sets fAC = 0xD, f66 = func_80031BEC(...) toward
 * the player, f64 and f66 = +-0x40 by its sign, and sub-record f490, f444, f448 and f493, then
 * func_8001A050(0x1DC). 1 spins f56 by f66, bobs, writes 16 halfword colours at +0x186 (stride
 * 8) from f04 & 0x1F, counts f04 down and on f04 < 0 goes to state 2 with f04 = 0xF. 2 counts
 * f444 down; at < 0 it sets f480 and fAC = 0, calls func_80030150 and func_8002FFC4, copies
 * f478/f480 to pos/fix, aims f56 at the player, plays func_8001A050(0x20B) and falls into state
 * 3, which bobs, fades the colours by (0x10 - f04) & 0x1F, and on f04 < 0 sets mask 0x03 in the
 * sub-record f00. */
void func_8011A080(StgRec *record) {
    StgRecFade *r = (StgRecFade *)record; /* PS1-layout */
    StgTail440B *t = (StgTail440B *)((u8 *)record + 0x440); /* PS1-layout */
    s32 i;
    s16 v; /* narrow on purpose: the halfword arithmetic keeps the 0x8000 colour flag as li -0x8000 and the sign test as sll 16 */
    s16 y; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it adds the table entry */
    u8 next; /* matching form: the state is read before the stores and written after them */

    switch (record->state) {
    case 0:
        record->state++;
        record->fAC = 0xD;
        record->f66 = func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, 0x800);
        v = 0x40;
        if (record->f66 < 0) {
            v = -0x40;
        }
        record->f64 = v >> 2;
        record->f66 = v;
        r->f490 = 0x60;
        r->f444 = 0x10;
        r->f440 |= 0x20;
        r->f448 = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xA]; /* stored before f493/f492/f440 on purpose: the original loads the table entry first */
        r->f493 = 2;
        r->f492 = 0;
        r->f440 &= 0xFFFD;
        func_8001A050(0x1DC, &record->pos);
        break;
    case 1:
        record->f56 = (record->f56 + record->f66) & 0xFFF;
        record->f66 = record->f66 + record->f64;
        y = r->f490 + func_80048E6C((u8 *)record) - record->pos.y;
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, (D_800BBCF8[r->f444] * 0x100 >> 16) + y, 0); /* matching form: a plain >> 8 of the table entry compiles to lhu, sll 16, sra 24; the original loads it with lh, sra 8 */
        for (i = 0; i < 0x10; i++) {
            v = t->f04 & 0x1F; /* 0..0x1F: the products below cannot overflow; they stand for << 5 and << 10 (a shift of the narrow s16 does not compile to the original's li -0x8000 / or) */
            *(u16 *)((u8 *)record + 0x186 + i * 8) = v | (v * 0x20) | (v * 0x400) | 0x8000; /* PS1-layout */
        }
        record->f0F |= 2;
        t->f04 -= 1;
        if (t->f04 < 0) {
            record->state += 1;
            record->f00 &= 0xFD;
            t->f04 = 0xF;
        }
        break;
    case 2:
        r->f444 -= 1;
        if (r->f444 >= 0) {
            break;
        }
        next = record->state + 1;
        r->f444 = 0x10;
        r->f490 = -0x60;
        r->f480.y = (s32)0xFF3F0000;
        r->f480.z = 0x04000000;
        record->fAC = 0;
        r->f480.x = 0;
        record->f00 |= 2;
        record->state = next;
        func_80030150(((StgRecFadeMotionArr *)r)->fix.values, ((StgRecFadeMotionArr *)r)->pos.values);
        func_8002FFC4((s16 *)&r->f478, (s32 *)&r->f480, func_80031198((SVECTOR *)&r->f478, (SVECTOR *)&((StgMove *)record)->pos2) & 0xFFF, 0x3000, 0, 0);
        ((StgMove *)record)->pos = r->f478;
        ((StgMove *)record)->fix = r->f480;
        record->f56 = func_80031198((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos) & 0xFFF;
        func_8001A050(0x20B, &record->pos);
        /* fall through */
    case 3:
        y = t->f50 + func_80048E6C((u8 *)record) - record->pos.y;
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, (D_800BBCF8[t->f04] * 0x100 >> 16) + y, 0); /* matching form, as in case 1 */
        for (i = 0; i < 0x10; i++) {
            v = (0x10 - t->f04) & 0x1F;
            *(u16 *)((u8 *)record + 0x186 + i * 8) = v | (v * 0x20) | (v * 0x400) | 0x8000; /* PS1-layout */
        }
        record->f0F |= 2;
        t->f04 -= 1;
        if (t->f04 < 0) {
            t->f00 |= 3;
        }
        break;
    }
}

s32 func_8011BD08(StgRec *arg0, s32 arg1);
void func_8011BDD8(StgRec *arg0, s32 arg1);

/* The record's tail from the flags at 0x440 as this handler sees it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 f00;        /* 0x00 (0x440) */
    u16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 (0x444) */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 (0x448) */
    u8 pad0A[0x2E];
    StgPos f38;     /* 0x38 (0x478) */
    StgPos32 f40;   /* 0x40 (0x480) */
    s16 f50;        /* 0x50 (0x490) */
    u8 f52;         /* 0x52 */
    u8 f53;         /* 0x53 */
    u8 pad54[0x14];
    u32 f68;        /* 0x68, address of an object */
    u32 f6C;        /* 0x6C, address of an object */
    u8 pad70[2];
    u8 f72;         /* 0x72 */
    u8 f73;         /* 0x73 */
    u8 pad74[4];
    s16 f78;        /* 0x78 */
    s16 f7A;        /* 0x7A */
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
 * the D_8009884C entry, f72 = f73 = 0, plays func_8001A050(0x1D7), and when f7A <= 0 sets
 * f7A/f78 and plays 0x1E3. 1 aims f56 at the player and bobs (f04 += 2 mod 0x40); on fA7 < 0 it
 * sets fAC = 7, sets masks 0x80/0x100 of f00 by func_8011BD08(rec, 0/1), f64 = +-2 by f02 & 1
 * and f0F mask 0x40; every pass of state 1 calls func_8011BDD8(rec, 0/1) and increments f72 and
 * f73. 2 spins f56, runs func_8011BDD8 while the signed f72/f73 are nonzero (counting them
 * down); on fA7 < 0 sets byte +0xE of the objects at f68/f6C to 1 for the masks set, and f0F =
 * (f0F & 0xEF) | 0x80. 3 waits for f0F mask 0x10, then fAC = 8, f04 = 0x10, f50 = -0x180. 4 bobs
 * down with D_800BBD38; on f04 < 0 sets mask 0x01 in f00. */
void func_8011A488(StgRec *arg0) {
    StgTail440C *t = (StgTail440C *)((u8 *)arg0 + 0x440); /* PS1-layout */
    s16 y; /* narrow on purpose: the original sign-extends the sum (sll/sra 16) before it uses it */
    s32 turn;

    switch (arg0->state) {
    case 0:
        arg0->fAC = 6;
        arg0->state += 1;
        t->f50 = 0x60;
        t->f04 = 0;
        t->f00 |= 0x20;
        t->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xA];
        t->f53 = 0;
        t->f52 = 0;
        t->f72 = 0;
        t->f73 = 0;
        func_8001A050(0x1D7, &arg0->pos);
        if (t->f7A <= 0) {
            t->f7A = 1;
            t->f78 = 0x3C;
            func_8001A050(0x1E3, &arg0->pos);
        }
        break;
    case 1:
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80)) & 0xFFF;
        y = ((PL_WORK *)D_800B51B0)->f3AA + t->f50 - arg0->pos.y;
        arg0->f4E = y;
        func_8002FEA4((u8 *)arg0, 0, (D_800BBCF8[t->f04] * 0x400 >> 16) + y, 0); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        t->f04 = (t->f04 + 2) & 0x3F;
        if (arg0->fA7 < 0) {
            arg0->fAC = 7;
            arg0->state += 1;
            t->f00 &= 0xFE7F;
            if (func_8011BD08(arg0, 0) != 0) {
                t->f00 |= 0x80;
            }
            if (func_8011BD08(arg0, 1) != 0) {
                t->f00 |= 0x100;
            }
            if (t->f00 & 0x180) {
                func_8001A050(0x1D8, &arg0->pos);
            }
            arg0->f66 = 0;
            turn = -2;
            if (t->f02 & 1) {
                turn = 2;
            }
            arg0->f64 = turn;
            arg0->f0F |= 0x40;
        }
        func_8011BDD8(arg0, 0);
        func_8011BDD8(arg0, 1);
        t->f72 += 1;
        t->f73 += 1;
        break;
    case 2:
        arg0->f56 = (arg0->f56 + arg0->f66) & 0xFFF;
        arg0->f66 = arg0->f66 + arg0->f64;
        if ((s8)t->f72 != 0) {
            func_8011BDD8(arg0, 0);
            t->f72 -= 1;
        }
        if ((s8)t->f73 != 0) {
            func_8011BDD8(arg0, 1);
            t->f73 -= 1;
        }
        if (arg0->fA7 < 0) {
            if (t->f00 & 0x80) {
                PS1_P(u8, t->f68)[0xE] = 1;
            }
            if (t->f00 & 0x100) {
                PS1_P(u8, t->f6C)[0xE] = 1;
            }
            arg0->state += 1;
            arg0->f0F = (arg0->f0F & 0xEF) | 0x80;
        }
        break;
    case 3:
        if (arg0->f0F & 0x10) {
            arg0->f0F &= 0xEF;
            arg0->fAC = 8;
            arg0->state += 1;
            t->f04 = 0x10;
            t->f50 = -0x180;
        }
        break;
    case 4:
        y = arg0->pos.y - (t->f50 + func_80048E6C((u8 *)arg0));
        arg0->f4E = y;
        func_8002FEA4((u8 *)arg0, 0, (D_800BBD38[t->f04] * y) >> 12, 0);
        t->f04 -= 1;
        if (t->f04 < 0) {
            t->f00 |= 1;
        }
        break;
    }
}

/* State switch with the sub-record at +0x440. 0 sets fAC = 0, f04 = 0x10, f50 = -0x180, f08 from
 * byte +0xE of the D_8009884C entry. 1 bobs down with D_800BBD38; on f04 < 0 sets fAC = 0xD,
 * f66/f64 = +-0x40 toward the player, f53 = 2, f50 = 0x60, plays 0x1DC. 2 spins f56, bobs,
 * writes 16 halfword colours at +0x186 from f04 & 0x1F; on f04 < 0 sets f04 = 0x40, fix = (0,
 * 0xFFBF0000, 0x04000000), calls func_80030150 and plays 0x1DD. 3 calls func_800398F8 every
 * third f04, spawns a func_80031618 effect when f06 is even, and on f04 < 0 sets fAC = 0xB, f04
 * = 0x10, f50 = -0x100, aims f56 at the player, f66/f64 = +-0x80 and >> 3, plays 0x20A and
 * 0x1DE; state 4 is the rest of that branch (effects when (f06 & 3) == 0, spin, bob, fade
 * colours, then state++ with sound 0x1DF). 5 waits for f0F mask 0x10, then fAC = 0xC (plays
 * 0x1E8 when f7A <= 0). 6 sets mask 0x01 in f00 when fA7 < 0. */
void func_8011A8A8(StgRec *record) {
    StgTail440C *t = (StgTail440C *)((u8 *)record + 0x440); /* PS1-layout */
    StgFx *fx;
    s32 i;
    s16 v; /* matching form: halfwords for v and y; widening v shrinks the function from 1880 to 1872 bytes, widening y removes the halfword narrowing and shrinks it to 1864 */
    s16 y;
    s32 next; /* matching form: the state is read before the stores and written after them */

    switch (record->state) {
    case 0:
        record->fAC = 0;
        record->state += 1;
        t->f04 = 0x10;
        t->f50 = -0x180;
        t->f00 |= 0x20;
        t->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xE];
        t->f53 = 0;
        t->f52 = 0;
        break;
    case 1:
        y = record->pos.y - (t->f50 + func_80048E6C((u8 *)record));
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, (D_800BBD38[t->f04] * y) >> 12, 0);
        t->f04 -= 1;
        if (t->f04 < 0) {
            record->fAC = 0xD;
            record->state += 1;
            record->f66 = func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, 0x800);
            v = 0x40;
            if (record->f66 < 0) {
                v = -0x40;
            }
            record->f64 = v >> 2;
            record->f66 = v;
            t->f53 = 2;
            t->f04 = 0x10;
            t->f50 = 0x60;
            t->f00 &= 0xFFFD;
            func_8001A050(0x1DC, &record->pos);
        }
        break;
    case 2:
        record->f56 = (record->f56 + record->f66) & 0xFFF;
        record->f66 = record->f66 + record->f64;
        y = t->f50 + func_80048E6C((u8 *)record) - record->pos.y;
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, (D_800BBCF8[t->f04] * 0x100 >> 16) + y, 0); /* matching form, as in the commented sibling: a plain >> 8 of the table entry grows the function from 1880 to 1888 bytes */
        for (i = 0; i < 0x10; i++) {
            v = t->f04 & 0x1F;
            *(u16 *)((u8 *)record + 0x186 + i * 8) = v | (v * 0x20) | (v * 0x400) | 0x8000; /* PS1-layout */ /* matching form: v * 0x20 and v * 0x400 in place of unsigned shifts; ((u32)v << 5) and ((u32)v << 10) change the code and shrink the function from 1880 to 1872 bytes */
        }
        record->f0F |= 2;
        t->f04 -= 1;
        if (t->f04 < 0) {
            next = record->state + 1;
            record->f00 &= 0xFD;
            record->state = next;
            t->f04 = 0x40;
            t->f06 = 0;
            ((StgMove *)record)->fix.y = (s32)0xFFBF0000;
            ((StgMove *)record)->fix.x = 0;
            ((StgMove *)record)->fix.z = 0x04000000;
            func_80030150(((StgMotionArr *)record)->fix.values, ((StgMotionArr *)record)->pos.values);
            func_8001A050(0x1DD, &record->pos);
        }
        break;
    case 3:
        if (t->f04 % 3 == 0) {
            t->f06 += 1;
            func_800398F8(t->f06, 0x800, 0xC00, (s16 *)((u8 *)record + 0x14)); /* PS1-layout: position at +0x14 */
        }
        if (!(t->f06 & 1)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x1D;
                fx->f3 = 0x42;
                fx->f0C = 1;
                fx->f0D = 1;
                fx->f0E = 0;
                fx->f38 = record->pos;
                fx->f38.x = (u16)(fx->f38.x - 0x80 + (rand() & 0xFF)); /* the u16 cast of the sum keeps -0x80 on the loaded halfword, not on the random byte */
                fx->f38.y = func_80048E6C((u8 *)record);
                fx->f38.z = (u16)(fx->f38.z - 0x80 + (rand() & 0xFF));
            }
        }
        t->f04 -= 1;
        if (t->f04 < 0) {
            next = record->state + 1;
            record->fAC = 0xB;
            record->f00 |= 2;
            record->state = next;
            t->f04 = 0x10;
            t->f50 = -0x100;
            record->f56 = func_80031198((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos) & 0xFFF;
            record->f0F |= 4;
            record->f66 = func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, 0x800);
            v = 0x80;
            if (record->f66 < 0) {
                v = -0x80;
            }
            record->f66 = v;
            record->f64 = v >> 3;
            func_8001A050(0x20A, &record->pos);
            func_8001A050(0x1DE, &record->pos);
    case 4: /* case 3 continues into the case 4 body when its counter runs out (the label sits in the branch) */
            if (t->f04 % 3 == 0) {
                t->f06 += 1;
                func_800398F8(t->f06, 0x800, 0xC00, (s16 *)((u8 *)record + 0x14)); /* PS1-layout: position at +0x14 */
            }
            if (!(t->f06 & 3)) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x1D;
                    fx->f3 = 0x42;
                    fx->f0C = 1;
                    fx->f0D = 1;
                    fx->f0E = 0;
                    fx->f38 = record->pos;
                    /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                    /* Retain & 0xFF: removing this mask gives 11 differing lines, size 1880 -> 1876 B. (formlint). */
                    fx->f38.x = (u16)(fx->f38.x - 0x80 + (rand() & 0xFF));
                    fx->f38.y = func_80048E6C((u8 *)record);
                    /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                    /* Retain & 0xFF: removing this mask gives 1 differing line. (formlint). */
                    fx->f38.z = (u16)(fx->f38.z - 0x80 + (rand() & 0xFF));
                }
            }
            record->f56 = (record->f56 + record->f66) & 0xFFF;
            record->f66 = record->f66 - record->f64;
            y = t->f50 + func_80048E6C((u8 *)record) - record->pos.y;
            record->f4E = y;
            func_8002FEA4((u8 *)record, 0, (D_800BBCF8[t->f04] * 0x100 >> 16) + y, 0); /* matching form, as above */
            for (i = 0; i < 0x10; i++) {
                v = (0x10 - t->f04) & 0x1F;
                *(u16 *)((u8 *)record + 0x186 + i * 8) = v | (v * 0x20) | (v * 0x400) | 0x8000; /* PS1-layout */ /* matching form, as above */
            }
            t->f04 -= 1;
            if (t->f04 < 0) {
                record->state += 1;
                t->f00 |= 2;
                record->f0F = (record->f0F | 8) & 0xEF;
                func_8001A050(0x1DF, &record->pos);
            }
        }
        break;
    case 5:
        if (record->f0F & 0x10) {
            record->f0F &= 0xEF;
            record->fAC = 0xC;
            record->state += 1;
            if (t->f7A <= 0) {
                t->f7A = 1;
                t->f78 = 0x3C;
                func_8001A050(0x1E8, &record->pos);
            }
        }
        break;
    case 6:
        if (record->fA7 < 0) {
            t->f00 |= 1;
        }
        break;
    }
}

s32 func_8011E9E8(StgPos *);

/*
 * Per-frame step of a stage-1A object that drops onto the ground near a target point (`obj`, the StgRec the table handler gets;
 * `tail` is the 0x7C-byte block at +0x440 that this stage's objects keep their private state in). Steps (`obj->state`):
 *   0  set up: pick the point to fall towards (the player's record at D_800B51C4 when func_8011E9E8 accepts it, else a point
 *      found with func_80030150/func_8002FFC4), turn towards it, work out the per-frame step (obj->f4C), play sound 0x1D5;
 *   1  move: step by func_8002FEA4 with a growing speed (obj->f4E) while the 0x444 counter runs down; each time obj->fA7 is
 *      negative, advance obj->fAC up to 4; when the ground height (func_80048E6C) is less than the object's y, snap to it,
 *      spawn an effect record there (func_80031618) and play sounds 0x1E0 and 0x1D6;
 *   2  landed: every fourth frame spawn an effect at a random offset around the object, until obj->fA7 goes negative;
 *   3  count the 0x444 counter down, then set bit 0 of tail->f00 (what the bit means is not known).
 * Not identified: what the object is; the effect kinds (5) and the sound ids are only known by number.
 */
void func_8011B000(StgRec *obj) {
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
        obj->fAC = 1;
        tail->f50 = -0x60;
        tail->f04 = 0x1E;
        tail->f00 |= 0x20;
        tail->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + obj->f02 * 4))[0xA];
        tail->f53 = 0;
        tail->f52 = 0;
        if (func_8011E9E8((StgPos *)D_800B51C4) != 0) {
            tail->f38 = *(StgPos *)D_800B51C4;
        } else {
            tail->f40.y = (s32)0xFF3F0000;
            tail->f40.x = 0;
            tail->f40.z = 0x04000000;
            func_80030150(((StgTail440CMotionArr *)tail)->fix.values, ((StgTail440CMotionArr *)tail)->pos.values);
            func_8002FFC4((s16 *)&tail->f38, (s32 *)&tail->f40, func_80031198((SVECTOR *)&tail->f38, (SVECTOR *)D_800B51C4) & 0xFFF, (func_80030374((s16 *)&tail->f38, D_800B51C4) - 0x100) * 0x10, 0, 0);
        }
        obj_pos = &obj->pos;
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)obj_pos, (SVECTOR *)&tail->f38, obj->f56, 0x800)) & 0xFFF;
        obj->f4C = func_80030374((s16 *)obj_pos, (s16 *)&tail->f38) / (tail->f04 + 2);
        func_8001A050(0x1D5, obj_pos);
        break;
    case 1:
        /* the countdown is unsigned: both reads are lhu, and the second comes after the f4E store (different base, so no merge) */
        obj->f4E = (0x10 - (u16)tail->f04) * 4;
        count = tail->f04 - 1;
        tail->f04 = count;
        func_8002FEA4((u8 *)obj, obj->f4C * 0x10, obj->f4E * 0x10, 0);
        if (obj->fA7 < 0) {
            /* fAC is a u8 step counter here (StgRec declares it s8): the byte is read and compared unsigned */
            if (*(u8 *)&obj->fAC != 4) {
                *(u8 *)&obj->fAC += 1;
                if (*(u8 *)&obj->fAC == 4) {
                    tail->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + obj->f02 * 4))[0xC];
                    tail->f52 = 1;
                }
            }
        }
        ground_y = func_80048E6C((u8 *)obj);
        if (ground_y < obj->pos.y) {
            ((StgMove *)obj)->fix.y = (u32)(s32)ground_y << 16;
            obj->pos.y = ground_y;
            obj->fAC = 5;
            obj->state += 1;
            tail->f04 = 0;
            tail->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + obj->f02 * 4))[0xA];
            tail->f52 = 0;
            effect = (StgFx *)func_80031618();
            if (effect != NULL) {
                effect->f2 = 0x80;
                effect->f3 = 6;
                effect->kind = 5;
                effect->f0F = 2;
                effect->f38 = obj->pos;
                effect->f38.y = func_80048E6C((u8 *)obj);
                func_8001A050(0x1E0, &obj->pos);
                func_8001A050(0x1D6, &obj->pos);
            }
        }
        break;
    case 2:
        if (!(tail->f04 & 3)) {
            effect = (StgFx *)func_80031618();
            if (effect != NULL) {
                effect->kind = 5;
                effect->f2 = 0x1D;
                effect->f3 = 0x41;
                effect->f0C = 1;
                effect->f0D = 2;
                effect->f0E = 0;
                effect->f38 = obj->pos;
                /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                effect->f38.x = (u16)(effect->f38.x - 0x100 + (rand() & 0x1FF));
                effect->f38.y = func_80048E6C((u8 *)obj);
                /* Retain (u16): removing this cast gives 3 differing lines. (formlint). */
                effect->f38.z = (u16)(effect->f38.z - 0x100 + (rand() & 0x1FF));
                func_800398F8(0x1E, 0x800, 0xC00, (s16 *)((u8 *)effect + 0x38) /* PS1-layout: the position pair f38 */);
            }
        }
        tail->f04 += 1;
        if (obj->fA7 < 0) {
            obj->state += 1;
            tail->f04 = 0xA;
        }
        break;
    case 3:
        tail->f04 -= 1;
        if (tail->f04 < 0) {
            tail->f00 |= 1;
        }
        break;
    }
}

/* State switch with the sub-record at +0x440. 0 sets fAC = 0, f50 = -0x180, f04 = 0, f06 = 0x10,
 * f08 from byte +0xD of the D_8009884C entry, f0C = 0, and plays 0x1E2 when f7A <= 0. 1 bobs
 * (f04 += 2 mod 0x40) and counts f06 down; at < 0 sets fAC = 9, f04 = 0x15, f06 = 7, plays
 * 0x1D9. 2 and 3 turn f56 toward the player (f66 ramps up to 0x80), run func_8011BDD8(rec, 0)
 * with f72 counters; 3 on f04 < 0 sets f0E mask 0x02 and mask 0x80 of f00 by func_8011BD08(rec,
 * 0). 4 waits for f0C == 2. 5 to 7 repeat that for slot 1 (func_8011BDD8(rec, 1), f73, f0E mask
 * 0x01, mask 0x100 of f00, waits for f0C == 4, then fAC = 0, f0E mask 0x04). 8 counts f04 down;
 * on < 0 clears f0F mask 0x10 and sets mask 0x01 in f00. */
void func_8011B4B4(StgRec *record) {
    StgTail440C *t = (StgTail440C *)((u8 *)record + 0x440); /* PS1-layout */
    s16 y; /* matching form: a halfword; widening it removes the halfword narrowing and shrinks the function from 1472 to 1464 bytes */
    s16 n; /* matching form: the decremented counter is tested from the register; t->f06 -= 1 reloads it */

    switch (record->state) {
    case 0:
        record->fAC = 0;
        record->state += 1;
        t->f50 = -0x180;
        t->f04 = 0;
        t->f06 = 0x10;
        t->f00 |= 0x20;
        t->f08 = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xD];
        t->f53 = 0;
        t->f52 = 0;
        record->f0C = 0;
        if (t->f7A <= 0) {
            t->f7A = 1;
            t->f78 = 0x3C;
            func_8001A050(0x1E2, &record->pos);
        }
        break;
    case 1:
        y = ((PL_WORK *)D_800B51B0)->f3AA + t->f50 - record->pos.y;
        record->f4E = y;
        func_8002FEA4((u8 *)record, 0, (D_800BBCF8[t->f04] * 0x400 >> 16) + y, 0); /* matching form: the direct >> 6 of the table entry grows the function from 1472 to 1476 bytes (see func_8011A488) */
        t->f04 = (t->f04 + 2) & 0x3F;
        n = t->f06 - 1;
        t->f06 = n;
        if (n < 0) {
            record->fAC = 9;
            record->state += 1;
            t->f04 = 0x15;
            t->f06 = 7;
            t->f72 = 0;
            t->f73 = 0;
            record->f66 = 0;
            func_8001A050(0x1D9, &record->pos);
        }
        break;
    case 2:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + func_80031BEC((SVECTOR *)((u8 *)record + 0x1A8), (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, record->f66)) & 0xFFF; /* PS1-layout */
        if (t->f06 == 0) {
            func_8011BDD8(record, 0);
            t->f72 += 1;
            if (t->f04 == 0) {
                record->state += 1;
                t->f04 = 6;
                t->f72 += t->f72 & 1;
            } else {
                t->f04 -= 1;
            }
        } else {
            t->f06 -= 1;
        }
        break;
    case 3:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + func_80031BEC((SVECTOR *)((u8 *)record + 0x1A8), (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, record->f66)) & 0xFFF; /* PS1-layout */
        if ((s8)t->f72 < 0) {
            func_8011BDD8(record, 0);
            t->f72 -= 4;
        }
        t->f04 -= 1;
        if (t->f04 < 0) {
            record->state += 1;
            record->f0E |= 2;
            t->f00 &= 0xFF7F;
            if (func_8011BD08(record, 0) != 0) {
                t->f00 |= 0x80;
            }
            if (t->f00 & 0x80) {
                func_8001A050(0x1D8, &record->pos);
            }
        }
        break;
    case 4:
        if (record->f0C == 2) {
            func_8001A050(0x1D9, &record->pos);
            record->state += 1;
            if (t->f00 & 0x80) {
                PS1_P(u8, t->f68)[0xE] = 1;
            }
            t->f04 = 0x15;
            record->f66 = 0;
        }
        break;
    case 5:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + func_80031BEC((SVECTOR *)((u8 *)record + 0x1D0), (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, record->f66)) & 0xFFF; /* PS1-layout */
        func_8011BDD8(record, 1);
        t->f73 += 1;
        if (t->f04 == 0) {
            record->fAC = 0xA;
            record->state += 1;
            t->f04 = 6;
            t->f73 += t->f73 & 1;
        } else {
            t->f04 -= 1;
        }
        break;
    case 6:
        if (record->f66 < 0x80) {
            record->f66 += 0x10;
        }
        record->f56 = (record->f56 + func_80031BEC((SVECTOR *)((u8 *)record + 0x1D0), (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, record->f66)) & 0xFFF; /* PS1-layout */
        if ((s8)t->f73 < 0) {
            func_8011BDD8(record, 1);
            t->f73 -= 4;
        }
        t->f04 -= 1;
        if (t->f04 < 0) {
            record->state += 1;
            record->f0E |= 1;
            t->f00 &= 0xFEFF;
            if (func_8011BD08(record, 1) != 0) {
                t->f00 |= 0x100;
            }
            if (t->f00 & 0x100) {
                func_8001A050(0x1D8, &record->pos);
            }
        }
        break;
    case 7:
        if (record->f0C == 4) {
            record->state += 1;
            if (t->f00 & 0x100) {
                PS1_P(u8, t->f6C)[0xE] = 1;
            }
            record->fAC = 0;
            record->f0E |= 4;
            t->f04 = 8;
        }
        break;
    case 8:
        t->f04 -= 1;
        if (t->f04 < 0) {
            record->f0F &= 0xEF;
            t->f00 |= 1;
        }
        break;
    }
}

typedef struct {
    u16 f00;         /* 0x00 (0x440) */
    u8 pad02[0x2];
    s16 f04;         /* 0x04 */
    u8 pad06[0x4A];
    u16 f50;         /* 0x50 */
    u8 pad52[0x6];
    u32 f58;         /* 0x58, address of an effect object */
    u32 f5C;         /* 0x5C, address of an effect object */
    u32 f60;         /* 0x60, address of an effect object */
    u32 f64;         /* 0x64, address of an effect object */
    u32 f68;         /* 0x68, address of an effect object */
    u32 f6C;         /* 0x6C, address of an effect object */
} StgHalSub;
PS1_LAYOUT(StgHalSub, 0x70);

/* The effect record func_80031518 returns, as func_8011BA74 fills it (PS1-layout: offsets in the comments). */
typedef struct {
    u8 kind;         /* 0x00 */
    u8 pad1;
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

/* Initializes the actor's halo effect and steps its vertical motion.
 * Reads the ground height and indexed sine offset before moving the actor.
 * At the last angle, marks optional children, releases all four effects,
 * and plays the completion sound; the angle wraps through 64 entries. */
void func_8011BA74(StgRec *record) {
    StgHalSub *actor = (StgHalSub *)((u8 *)record + 0x440); /* PS1-layout */
    StgHalFx *effect;
    s16 height; /* s16 (asm): the sum is built by addu/subu at 0x8011BB84/88, stored with sh 0x4E at 0x8011BB8C, then narrowed by the pair
                 * sll 16 (0x8011BB94) / sra 16 (0x8011BBA8) before the addu into func_8002FEA4's a2 (0x8011BBB4); as s32: 14 lines, 516 B */
    s32 ground;

    switch (record->state) {
    case 0:
        record->state = record->state + 1;
        *(s16 *)((u8 *)record + 0x490) = -0x60; /* PS1-layout */
        record->fAC = 0;
        *(s16 *)((u8 *)record + 0x444) = 0; /* PS1-layout */
        record->f440 |= 0x20;
        *(s16 *)((u8 *)record + 0x448) = PS1_P(u8, *PS1_P(u32, D_8009884C + record->f02 * 4))[0xA]; /* PS1-layout: entry of the table, byte +0xA */
        *((u8 *)record + 0x493) = 0; /* PS1-layout */
        *((u8 *)record + 0x492) = 0; /* PS1-layout */
        effect = (StgHalFx *)func_80031518();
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
        func_8001D854(0x10);
        /* fallthrough */
    case 1:
        ground = func_80048E6C((u8 *)record);
        height = (u32)actor->f50 + (u32)ground - (u32)(s32)((StgMove *)record)->pos.y;
        record->f4E = height;
        func_8002FEA4((u8 *)record, 0, (D_800BBCF8[actor->f04] * 0x100 >> 16) + height, 0); /* the sine entry scaled by 0x100 / 0x10000, as in func_80119B18 */
        if (actor->f04 == 0x3F) {
            if (actor->f00 & 0x80) {
                PS1_P(u8, actor->f68)[0xE] = 1;
            }
            if (actor->f00 & 0x100) {
                PS1_P(u8, actor->f6C)[0xE] = 1;
            }
            actor->f00 &= 0xFE7F;
            func_8003187C((u8 *)record);
            func_800318D8(PS1_P(u8, actor->f58));
            func_800318D8(PS1_P(u8, actor->f5C));
            func_800318D8(PS1_P(u8, actor->f60));
            func_800318D8(PS1_P(u8, actor->f64));
            func_8001DA8C(0x58);
        }
        actor->f04 = (actor->f04 + 1) & 0x3F;
    }
}

/* Spawns one object with f02 = 0x13 from the func_80031498 pool: f00 = f0F = 1, f04 = 2, the constant words f20/f24, the other
 * fields 0 and bit 5 of f06, then rounds its fixed-point position to pos (func_80030150). Returns 0, or 1 when the pool had no
 * free slot. What the object is, is not known. */
s32 func_8011BC80(void) {
    StgRec *obj;

    obj = (StgRec *)func_80031498();
    if (obj != NULL) {
        obj->f00 = 1;
        obj->f02 = 0x13;
        obj->f03 = 0;
        obj->f04 = 2;
        obj->f0F = 1;
        obj->f1C = 0;
        obj->f20 = 0xFF3F0000;
        obj->f24 = 0x08FC0000;
        obj->f56 = 0;
        func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
        obj->f06 |= 0x20;
        return 0;
    }
    return 1;
}

/* The effect slot func_80031518 hands out, as this function fills it (PS1-layout: offsets in the comments). */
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
    u32 f4A0;       /* 0x4A0 */
} StgRecSlots;
PS1_LAYOUT(StgRecSlots, 0x4A4);
/* The block from 0x440 (PS1-layout: offsets from 0x440 in the comments): the effect pointers of the entries, one word each, from 0x68 (0x4A8). */
typedef struct {
    u8 pad0[0x68];
    u32 eff[14];    /* 0x68, up to the sub-record at 0x4E0 */
} StgRecEffs;

/* Stores the func_80031518() slot's PS1 address in the sub-record's eff[arg1] (even when it is
 * NULL). When non-NULL it sets byte 0 = 1, f02 = 0x30, f04 = f03 = 0, fC = byte +1 of entry arg1
 * (stride 0x10C) of the f4A0 table, fD = arg1, fE = fF = 0 and returns 1; otherwise returns 0. */
s32 func_8011BD08(StgRec *arg0, s32 arg1) {
    StgRecEffs *slot = (StgRecEffs *)((u8 *)arg0 + 0x440); /* PS1-layout */
    u8 *eff;

    eff = func_80031518();
    slot->eff[arg1] = PS1_A(eff);
    if (eff != NULL) {
        *eff = 1;
        PS1_P(StgEffSlot, slot->eff[arg1])->f02 = 0x30;
        PS1_P(StgEffSlot, slot->eff[arg1])->f04 = 0;
        PS1_P(StgEffSlot, slot->eff[arg1])->f03 = 0;
        PS1_P(StgEffSlot, slot->eff[arg1])->fC = PS1_P(u8, ((StgRecSlots *)arg0)->f4A0)[arg1 * 0x10C + 1];
        PS1_P(StgEffSlot, slot->eff[arg1])->fD = arg1;
        PS1_P(StgEffSlot, slot->eff[arg1])->fE = 0;
        PS1_P(StgEffSlot, slot->eff[arg1])->fF = 0;
        return 1;
    }
    return 0;
}

#ifdef NON_MATCHING
/* PS1-layout: the 24 radial-emission bands, eight bytes each. */
typedef struct { s16 start, radius, angle, height; } StgRingBand;
PS1_LAYOUT(StgRingBand, 8);
extern StgRingBand D_80132DFC[];
u32 *func_8002D464(void);
/* Draws the active radial bands for one byte-selected actor slot.
 * Reads the band table and age again after allocating each packet.
 * Computes wrapped trig offsets, captures source coordinates, then fills the packet.
 * The allocator is required to return the packet the original code dereferences. */
void func_8011BDD8(StgRec *record, s32 index) {
    u32 slot = (u8)index;
    /* ASM 0x8011C03C/0x8011C044 masks the counter to a byte.
     * Wide counter: 120 lines, 624/680 B; byte counter: 112 lines, 632/680 B. */
    u8 band;
    u32 *packet;
    s32 age, angle, offset;
    s32 delta;
    s16 radius, height;
    StgPos position;
    u32 shade;

    for (band = 0; band < 24; band++) {
        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
        if (D_80132DFC[band].start < age && age < D_80132DFC[band].start + 16) {
            packet = func_8002D464();
            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
            delta = age - (u16)D_80132DFC[band].start;
            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
            offset = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
            offset = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
            packet[2] = ((u32)(s32)position.y << 16) + (u32)(s32)position.x;
            packet[7] = 0x3F40;
            packet[9] = 0x3F5F;
            packet[3] = 0x3D482040;
            packet[5] = 0x002E205F;
            packet[6] = (s16)delta + 8;
            packet[8] = 0;
            packet[4] = (s32)position.z;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011BDD8);
#endif

#ifdef NON_MATCHING
extern u8 D_80132EBC[];
extern u8 D_80132EC4[];
extern u8 D_80132ECC[];
extern u8 D_80132ED4[];
extern u8 D_80132EDC[];

/* Alternates weight banks by flag/life, chooses the next state, and tracks repeats.
 * The filtered weightSum bounds the roll, but selection deliberately uses the original weights. */
s32 func_8011C080(StgRec *rec) {
    St1aChoice *choice = (St1aChoice *)((u8 *)rec + 0x440); /* PS1-layout */
    u8 *weights;
    /* NEEDED: asm sign-extends loop indices and sums with sll/sra 16.
     * Shared s16 index: 480/480 bytes, 37 lines (score 450);
     * s32 index: 424/480 bytes, 84 lines (score 4210). */
    s16 weightSum;
    s16 prefixWeight;
    s16 weightIndex;

    if (!(choice->flags & 0x40)) {
        choice->flags |= 0x40;
        weights = D_80132EBC;
    } else {
        weights = D_80132ECC;
        if (rec->f6E >= ((s16)rec->fB0 >> 1)) {
            weights = D_80132EC4;
        }
        choice->flags &= ~0x40;
    }
    weightSum = 0;
    for (weightIndex = 0; weightIndex < 5; weightIndex++) {
        if (choice->previous == D_80132EDC[weightIndex] && choice->repeats >= 2) {
            D_80132ED4[weightIndex] = 0;
        } else {
            weightSum += weights[weightIndex];
            D_80132ED4[weightIndex] = weights[weightIndex];
        }
    }
    prefixWeight = 0;
    for (weightIndex = 0; weightIndex < 5; weightIndex++) {
        prefixWeight += weights[weightIndex];
        if ((s32)choice->random % weightSum < prefixWeight) { /* PS1-layout: random halfword */
            break;
        }
    }
    rec->f09 = D_80132EDC[weightIndex];
    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: clear both state bytes */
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
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011C080);
#endif

/* Handles damage at +0x458, updates life and hit counters, and plays reaction sounds.
 * Life thresholds can trigger one-shot sounds; a hit fills the pad halfwords.
 * The foe kind and the descriptor table's identity remain unknown. Returns 1. */
s32 func_8011C260(StgRec *rec) {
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
                if (func_80042208() != 0) {
                    hit->f00 &= 0xFFF3;
                    rec->fB2 = 0;
                    rec->f6E = 0;
                    damage = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[9]; /* PS1-layout: entry of the table, byte +9 */
                } else {
                    rec->f6E = 1;
                }
            }
            under_threshold = hit->f7A;
            if (hit->f7A < 0) {
                if (rec->f6E < *PS1_P(s32, hit->f74)) {
                    hit->f7A = 0;
                    hit->f78 = 0x3C;
                    hit->f74 += 4;
                    func_8001A050(0x1E1, &rec->pos);
                }
                under_threshold = hit->f7A < 3;
            } else {
                under_threshold = under_threshold < 3;
            }
            if (under_threshold != 0) {
                if (rec->f6E < (rec->fB0 / 10) * 7 && !(hit->f00 & 0x800)) {
                    hit->f7A = 3;
                    hit->f78 = 0x3C;
                    hit->f00 |= 0x800;
                    func_8001A050(0x1E5, &rec->pos);
                } else if (rec->f6E < (rec->fB0 / 10) * 5 && !(hit->f00 & 0x1000)) {
                    hit->f7A = 3;
                    hit->f78 = 0x3C;
                    hit->f00 |= 0x1000;
                    func_8001A050(0x1E6, &rec->pos);
                } else if (rec->f6E < (rec->fB0 / 10) * 2 && !(hit->f00 & 0x2000)) {
                    hit->f7A = 3;
                    hit->f78 = 0x3C;
                    hit->f00 |= 0x2000;
                    func_8001A050(0x1E7, &rec->pos);
                }
            }
            /* NEEDED (formlint): caching fA changes 7 lines, 868 -> 872 B. */
            if (hit->f00 & 8) {
                hit->fA = hit->fA + damage;
                /* NEEDED (formlint): signed fA comparison; dropping its cast changes 5 lines. */
                if ((hit->f18 & 0x20000000) || (s16)hit->fA >= (s32)PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[9]) { /* PS1-layout */
                    func_8001A050(0xA2, &rec->pos);
                    hit->fA = 0;
                }
            } else {
                func_8001A050(0xA0, &rec->pos);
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
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* Calls the function at D_80132EE4[f08] with the record, then func_8002C8CC(rec, 0x100, 0x200,
 * 0). */
void func_8011C5C4(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    PS1_FN(StgFn, D_80132EE4[record->f08])(record);
    func_8002C8CC((u8 *)record, 0x100, 0x200, 0);
}

void func_800177CC(void *, void *);
typedef struct ActAnimColor ActAnimColor; /* defined in src/main/actor_anim.c; only passed by pointer here */
void func_80033500(ActAnimColor *);

/* Init: sets mask 0x42 in f00, calls func_8002F9C4(rec, NULL), func_80033500 and func_800177CC
 * (sub-record at +0x440, +0x520), then stores words at +0x158, +0x15C, +0x51C, and +0x520 (1
 * when D_800C1B6B >= 2, else 0). Sets pos = (0, -0x33, 0x400) with pos2 copy, fix = (0xFFCD0000
 * on y, 0, 0x04000000 on z) with fix2 copy, f08 = 1, clears f54, f58, f64/f66, f44 to f4A, f56,
 * f78, f10, f09. Sets sub f98 = 1, f9A = f9B = 0, then (f98 > 0 always here) f98 = 0 and
 * func_800322A8(rec, f9A, f9B); the func_80032488(rec) branch is dead. */
#ifdef NON_MATCHING
void func_8011C620(StgRec *record) {
    StgSub440 *s = (StgSub440 *)((u8 *)record + 0x440); /* PS1-layout */

    record->f00 |= 0x42;
    func_8002F9C4((u8 *)record, NULL);
    func_80033500((ActAnimColor *)record);
    func_800177CC(s, (u8 *)record + 0x520 /* PS1-layout */);
    *(u32 *)((u8 *)record + 0x158) = 0x02000200; /* PS1-layout; matching: the byte-based store (the plain record->f158 store is scheduled below the D_800C1B6B load: 11 differing lines, 364 vs 368 bytes) */
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)record + 0x15C) = 0x42100200; /* PS1-layout: word over f15C and f15E */
    *(u32 *)((u8 *)record + 0x51C) = 0; /* PS1-layout */
    if (D_800C1B6B >= 2) {
        *(u32 *)((u8 *)record + 0x520) = 1; /* PS1-layout */
    } else {
        *(u32 *)((u8 *)record + 0x520) = 0; /* PS1-layout */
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
    record->f54 = 0;
    record->f58 = 0;
    *(u32 *)((u8 *)record + 0x64) = 0; /* PS1-layout: word over f64 and f66 */
    *(u32 *)((u8 *)record + 0x44) = 0; /* PS1-layout: word over f44 and f46 */
    *(u32 *)((u8 *)record + 0x48) = 0; /* PS1-layout: word over f48 and f4A */
    record->f56 = 0;
    record->f78 = 0;
    record->f10 = 0;
    record->f09 = 0;
    s->f98 = 1;
    s->f9A = 0;
    s->f9B = 0;
    if (s->f98 > 0) {
        s->f98 = 0;
        func_800322A8((u8 *)record, *(s8 *)&s->f9A, *(s8 *)&s->f9B);
    } else if (s->f98 == 0) {
        func_80032488(record);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011C620);
#endif

void func_8011EAFC(StgRec *, s32);
void func_8011ED6C(StgRec *);
extern u32 D_80132EF0[];

/* Per-frame step of a stage record (rec): keeps the second copies of its position and fixed-point position (pos2, fix2) current, runs the
 * mode handler D_80132EF0[f09], then serves the animation request in the 0x440 sub-record (sub): a positive request count (f98) is cleared and
 * starts the animation whose two signed bytes (f9A, f9B) it holds (func_800322A8); a zero count calls func_80032488, a negative one does nothing.
 * Last the halfword at +0x9C of the sub-record goes to func_8011EAFC. What the record is was not read. */
void func_8011C790(StgRec *rec) {
    StgSub440 *sub; /* the 0x440 sub-record, taken after the handler call */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    func_8011ED6C(rec);
    PS1_FN(StgFn, D_80132EF0[rec->f09])(rec);
    sub = (StgSub440 *)((u8 *)rec + 0x440); /* PS1-layout */
    if (sub->f98 > 0) {
        sub->f98 = 0;
        func_800322A8((u8 *)rec, *(s8 *)&sub->f9A, *(s8 *)&sub->f9B);
    } else if (sub->f98 == 0) {
        func_80032488(rec);
    }
    func_8011EAFC(rec, sub->f9C);
}
