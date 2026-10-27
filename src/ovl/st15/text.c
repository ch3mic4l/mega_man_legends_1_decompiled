#include "common.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "plwork.h"

#include "ps1ptr.h"
#include "memmap.h"
#include "scene.h"
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "ovl/stgrect.h"
void func_80030150(s32 *, s16 *);
void func_80032488(void *);

extern u32 D_801084FC;
extern s16 D_80108500;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_801084F4;
extern s16 D_801084F8;

void func_80101C40(StgRec *arg0);
void func_80101D4C(StgRec *);

void func_801019D0(StgRec *arg0);
void func_80101AB8(StgRec *);

void func_80101524();
void func_8010191C(StgRec *);

void func_80100FF0(StgRec *);
void func_80101148(StgRec *);

void func_800322A8(u8 *, s32, s32);

extern u8 D_80102480[];
extern u8 D_80102604[];
extern u8 D_80102634[];
extern u8 D_80102638[];
extern u8 D_8010263C[];
extern u8 D_80102650[];
/* Stores the addresses of D_80102480, D_80102604, D_80102634, D_80102638, D_8010263C, D_80102650 at scratchpad +0x58, +0x5C, +0x60, +0x64, +0x68, +0x6C. */
void func_80100034(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80102480);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80102604);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80102634);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80102638);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010263C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80102650);
}

void func_80100200(void);
extern u32 D_80102654[], D_801026C0[], D_801026E0[], D_80102760[];
extern u8 D_801026E8[], D_80102738[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st15's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after func_80022FD4 on the entry's list;
 * D_800B55FE is cleared; then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10(0) and the controller's next step func_80100200 follow. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_80102654[D_800C1B61[0]]));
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
    extra = &D_801026E0[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_801026C0[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80102738[D_80102760[entry] * 8], &D_801026E8[entry * 40]);
    func_8005DC10(0);
    func_80100200();
}

extern s32 D_800989FC;

/* D_800989FC = 0. */
void func_80100200(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 D_80102778[];
extern u8 D_800989F8[];
/* Calls the function at D_80102778[D_800C1B62[0]] (a table) indexed by the signed byte D_800C1B61, with D_800989F8. */
void func_80100210(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80102778[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001DDE4(s32 arg0);

/* If f04 == 0: func_8001DDE4(0x4A), f04++. */
void func_80100264(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x4A);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

void func_801002B0(StgRec *arg0) {}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];

/* D_800C356C[0] = -1, D_800C356E = 0x15, D_800C356F = arg0, D_800C3564[0], D_800C3562[0], D_800C3560[0], D_800C356A[0], D_800C356D[0] = 0, D_800C3571[0] = D_800C3570[0] = 0xFF. */
void func_801002B8(s8 arg0) {
    D_800C356C[0] = -1;
    D_800C356E = 0x15;
    D_800C356F = arg0;
    D_800C3564[0] = 0;
    D_800C3562[0] = 0;
    D_800C3560[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
}

/* If f10 == 0: func_801002B8(1); the flag byte of the records at f34, f2C and f38 |= 2. */
void func_8010031C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_801002B8(1);
        *PS1_P(u8, arg0->f34) |= 2;
        *PS1_P(u8, arg0->f2C) |= 2;
        *PS1_P(u8, *(u32 *)&arg0->f38) |= 2;
    }
}

/* Per-frame step of a compound object (child record addresses in f24..f38). When f10 is 0 it calls func_801002B8(0), clears bit 1 of f00
 * on the f34, f2C and f38 children (f09 = 1 on f38), sets f1C/f24 and clears f09 and the state on the f24 child and sets bit 1 of
 * f00 on the f24, f28 and f30 children. When f10 is 0x96 it sets f09 = 1 and the state to 0 on the f24 child. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a bit constant parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801003A0(StgRec *rec) {
    s32 bit = 2; /* the bit lives in a variable: a literal ~2 compiles to andi 0xFD instead of the original's and with a register holding -3 */
    StgRec *obj;
    StgRec *obj2; /* a second pointer variable: with one pointer cc1 picks other registers for the child records */

    if (rec->f10 == 0) {
        func_801002B8(0);
        obj2 = PS1_P(StgRec, rec->f34);
        obj2->f00 &= ~bit;
        obj2 = PS1_P(StgRec, rec->f2C);
        obj2->f00 &= ~bit;
        obj2 = PS1_P(StgRec, *(u32 *)&rec->f38);
        obj2->f09 = 1;
        obj2->f00 &= ~bit;
        /* f24 is read again in the second if; caching it in a local changes 23 lines of the function */
        obj = PS1_P(StgRec, rec->f24);
        obj->f1C = 0xFF380000;
        obj->f09 = 0;
        obj->state = 0;
        obj->f24 = 0xFF9C0000;
        obj->f00 |= bit;
        obj = PS1_P(StgRec, rec->f28);
        obj->f00 |= bit;
        obj2 = PS1_P(StgRec, rec->f30);
        obj2->f00 |= bit;
    }
    if (rec->f10 == 0x96) {
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 1;
        obj->state = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st15/nonmatchings/text", func_801003A0);
#endif

/* Two independent tests. When f10 == 0: the record whose address is in f28 gets f09 = 0 and state
 * = 0. When f10 == 0xD2: the record whose address is in f30 gets f09 = 0, state = 0 and f110 = 9. */
void func_801004A0(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v0_2;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f28);
        temp_v0->f09 = 0;
        temp_v0->state = 0;
    }
    if (arg0->f10 == 0xD2) {
        temp_v0_2 = PS1_P(StgRec, arg0->f30);
        temp_v0_2->f09 = 0;
        temp_v0_2->state = 0;
        temp_v0_2->f110 = 9;
    }
}

/* On f10 == 0: record at f24 gets f09 = 2, state = 0. On f10 == 0x29: the same record gets f09 = 3, state = 0. */
void func_801004EC(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
    if (arg0->f10 == 0x29) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 3;
        temp_v1->state = 0;
    }
}

/* On f10 == 0: record at f24 gets f09 = 4, state = 0. */
void func_80100534(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 4;
        temp_v1->state = 0;
    }
}

/* On f10 == 0: func_801002B8(1); the flag byte of the records at f24, f28, f30 &= ~2 (clears mask 0x02) and of f34, f2C |= 2. */
void func_8010055C(StgRec *arg0) {
    /* signed byte view: the original keeps the mask -3 in a register (a u8 view folds it to andi 0xFD); one pointer local reloaded per flag byte (matching form) */
    s8 *p;

    if (arg0->f10 == 0) {
        func_801002B8(1);
        p = (s8 *)PS1_P(u8, arg0->f24);
        *p &= ~2;
        p = (s8 *)PS1_P(u8, arg0->f28);
        *p &= ~2;
        p = (s8 *)PS1_P(u8, arg0->f30);
        *p &= ~2;
        p = (s8 *)PS1_P(u8, arg0->f34);
        *p |= 2;
        p = (s8 *)PS1_P(u8, arg0->f2C);
        *p |= 2;
    }
}

/* By f10, on the record at f24 (c) and others:
 * 0: func_801002B8(0); c f09 = 5, state = 0, f56 = 0xA28, flag byte |= 2; flag bytes of f28, f30 |= 2; of f34, f2C &= ~2.
 * 0x46: c f09 = 6, state = 0, flag byte |= 2. 0x73: f09 = 7, same. 0xAA: f09 = 8, same. */
void func_80100610(StgRec *arg0) {
    StgRec *c;
    s8 *p; /* signed byte view: the original keeps the mask -3 in a register (a u8 view folds it to andi 0xFD) */

    if (arg0->f10 == 0) {
        func_801002B8(0);
        c = PS1_P(StgRec, arg0->f24);
        c->f09 = 5;
        c->state = 0;
        c->f56 = 0xA28;
        *(u8 *)c |= 2;
        c = PS1_P(StgRec, arg0->f28);
        *(u8 *)c |= 2;
        c = PS1_P(StgRec, arg0->f30);
        *(u8 *)c |= 2;
        p = (s8 *)PS1_P(u8, arg0->f34);
        *p &= ~2;
        p = (s8 *)PS1_P(u8, arg0->f2C);
        *p &= ~2;
    }
    if (arg0->f10 == 0x46) {
        /* f24 is read again in each block: caching it in a local changes 19 lines and shrinks the function from 328 to 324 bytes */
        c = PS1_P(StgRec, arg0->f24);
        c->f09 = 6;
        c->state = 0;
        *(u8 *)c |= 2;
    }
    if (arg0->f10 == 0x73) {
        c = PS1_P(StgRec, arg0->f24);
        c->f09 = 7;
        c->state = 0;
        *(u8 *)c |= 2;
    }
    if (arg0->f10 == 0xAA) {
        c = PS1_P(StgRec, arg0->f24);
        c->f09 = 8;
        c->state = 0;
        *(u8 *)c |= 2;
    }
}

/* On f10 == 0: record at f28 gets f09 = 1, state = 0, f0D = 1, and the flag byte of the record at f30 &= 0xFD. On f10 == 0xA: record at f28 gets f0D = 0. */
void func_80100758(StgRec *arg0) {
    u8 *temp_v1_2;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
        temp_v1->f0D = 1;
        temp_v1_2 = PS1_P(u8, arg0->f30);
        *temp_v1_2 &= 0xFD;
    }
    if (arg0->f10 == 0xA) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f0D = 0;
    }
}

/* On f10 == 0: record at f28 gets f09 = 2, state = 0. */
void func_801007B8(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
}

void func_80017C30(u32);

/* On f10 == 0: func_801002B8(1); flag bytes of the records at f24, f28, f30 &= ~2; for the records at f34 and f2C: flag byte |= 2 and state += 1. On f10 == 0x352: func_80017C30(0xB). */
void func_801007E0(StgRec *arg0) {
    /* signed byte view: the original keeps the mask -3 in a register (a u8 view folds it to andi 0xFD); one pointer local reloaded per flag byte (matching form) */
    s8 *p;
    StgRec *c;
    s32 n; /* the original loads state before the flag byte and stores the flag first; `c->state += 1` in either order swaps those (8 and 12 differing lines) */

    if (arg0->f10 == 0) {
        func_801002B8(1);
        p = (s8 *)PS1_P(u8, arg0->f24);
        *p &= ~2;
        p = (s8 *)PS1_P(u8, arg0->f28);
        *p &= ~2;
        p = (s8 *)PS1_P(u8, arg0->f30);
        *p &= ~2;
        c = PS1_P(StgRec, arg0->f34);
        n = c->state + 1;
        *(u8 *)c |= 2;
        c->state = n;
        c = PS1_P(StgRec, arg0->f2C);
        n = c->state + 1;
        *(u8 *)c |= 2;
        c->state = n;
    }
    if (arg0->f10 == 0x352) {
        func_80017C30(0xB);
    }
}

void func_8002EE90(s32, s32);
s32 func_8005382C(s32, u32, s32);
void Moji_work_stop_all(void);
void func_80067B7C(void);
extern s16 D_80098A72;
extern u32 D_8008CE90;
extern u8 D_800BBA90[];
extern u8 D_800BBAC8;
extern u8 D_800BBB00;
extern u16 D_800C0C2A;

/* Switch on f05, with the word at +0xC as a timer that is incremented at the end.
 * 0: if D_80098A72 == 0: D_800BBA90[0] &= 0xFC, D_800BBAC8 |= 3, func_8002EE90(0x56, 0x80), func_80017C30(2), timer = 0, f05++.
 * 1: timer == 0x12C: func_80017C30(0xA), f05++.
 * 2: if D_80098A72 == 0: byte at D_800BBA90 + 0x38 &= 0xFC, D_800BBB00 |= 3, func_80017C30(2), timer = 0, f05++, func_80067B7C(), func_8005382C(0, D_8008CE90, -1).
 * 3: timer == 0x12C: f05++. 4: timer == 0x5DC or D_800C0C2A & 8: func_80017C30(0xB), f05++.
 * 5: if D_80098A72 == 0: f04++, Moji_work_stop_all(). */
void func_801008BC(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        if (D_80098A72 == 0) {
            D_800BBA90[0] &= 0xFC;
            D_800BBAC8 |= 3;
            func_8002EE90(0x56, 0x80);
            func_80017C30(2);
            *(s32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout */
            arg0->f05++;
        }
        break;
    case 1:
        if (*(s32 *)((u8 *)arg0 + 0xC) == 0x12C) { /* PS1-layout */
            func_80017C30(0xA);
            arg0->f05++;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            u8 *flags = D_800BBA90 + 0x38; /* the title record D_800BBAC8; kept as a pointer: the plain `D_800BBAC8 &= 0xFC` reloads the address for the store */

            *flags &= 0xFC;
            D_800BBB00 |= 3;
            func_80017C30(2);
            *(s32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout */
            arg0->f05++;
            func_80067B7C();
            func_8005382C(0, D_8008CE90, -1);
        }
        break;
    case 3:
        if (*(s32 *)((u8 *)arg0 + 0xC) == 0x12C) { /* PS1-layout */
            arg0->f05++;
        }
        break;
    case 4:
        if (*(s32 *)((u8 *)arg0 + 0xC) == 0x5DC || (D_800C0C2A & 8)) { /* PS1-layout */
            func_80017C30(0xB);
            arg0->f05++;
        }
        break;
    case 5:
        if (D_80098A72 == 0) {
            arg0->f04++;
            Moji_work_stop_all();
        }
        break;
    }
    *(s32 *)((u8 *)arg0 + 0xC) += 1; /* PS1-layout */
}

void func_8001E6C0(s32, s32, s32);
void func_8001F20C(u8 *, u8 *);
u8 *func_8001EAE8(u8 *);
extern u8 D_801027B8[];
extern u8 D_80102A00[];
extern u8 D_80102A78[];

/* func_8001E6C0(0, 0, 0), func_8001F20C(D_80102A78, D_801027B8), then func_8001EAE8 on each of the 7 entries (0x14 bytes apart) from D_80102A00. */
void func_80100A84(StgRec *arg0) {
    u8 *rec;
    s32 i;

    func_8001E6C0(0, 0, 0);
    i = 0;
    func_8001F20C(D_80102A78, D_801027B8);
    rec = D_80102A00;
    do {
        func_8001EAE8(rec);
        i += 1;
        rec += 0x14;
    } while (i < 7);
}

/* If f08 != 0xFF: calls the function at word 1 of the table at fA4, with arg0. */
void func_80100AF4(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

s32 func_8001D878(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
void func_80039820(void);
void func_80012F78(void (*)(void));
void func_8001EC0C(void);
void func_8001F070(void);
void func_80013420(void);
extern s32 D_80098AA8;
extern u8 D_800A395C;
extern u8 D_800C1B92[];

/* Step of the stage object that sequences the leave of the stage (kind unknown), state in f04: 0 waits for func_80042238 on the work area and queues CD request 0x2001000A;
 * 1 waits for func_8001D878 and starts a one-frame countdown at +0xC; 2 counts it down and calls func_80017C30(2); 3 runs func_80100A84 once and falls into 4 and 5, which
 * run func_80100AF4, func_8001EC0C and func_8001F070 each frame. In state 5, once D_80098A72 is zero, it queues CD request (0, 1, 0), clears the record's flags, sets
 * bit 0 of the work area, calls func_80042314, sets D_800A395C, runs func_80039820, clears D_80098AA8 and bit 7 of D_800C1B92 and registers func_80013420 with func_80012F78. */
void func_80100B34(StgRec *rec) {
    switch (rec->f04) {
    case 0:
        if (func_80042238(D_800B51B0) == 0) {
            return;
        }
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
        Cd_enqueue_4_id(0x2001000A);
        rec->f04++;
        return;
    case 1:
        if (func_8001D878() == 0) {
            return;
        }
        *(s32 *)((u8 *)rec + 0xC) = 1; /* PS1-layout */
        rec->f04++;
        return;
    case 2:
        *(s32 *)((u8 *)rec + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)rec + 0xC) != 0) { /* PS1-layout */
            return;
        }
        func_80017C30(2);
        rec->f04++;
        return;
    case 3:
        func_80100A84(rec);
        rec->f04++;
        /* fall through */
    case 4:
    case 5:
        func_80100AF4((StgHdlRec *)rec);
        func_8001EC0C();
        func_8001F070();
        if (rec->f04 == 5 && D_80098A72 == 0) {
            Cd_enqueue_2(0, 1, 0);
            rec->f00 = 0;
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            D_80098AA8 = 0;
            D_800C1B92[0] &= 0x7F;
            func_80012F78(func_80013420);
        }
        break;
    }
}

/* D_801084F8 = 0; func_8002D320(f88, 0x10000F, func_8002D404(byte at D_801084F4, 0x33, 0x37, 5)). */
void func_80100CC8(StgRec *arg0) {
    D_801084F8 = 0;
    func_8002D320(arg0->f88, 0x10000f, func_8002D404(*PS1_P(u8, D_801084F4), 0x33, 0x37, 5));
}

/* D_80108500 = 0; func_8002D320(f88, 0x120011, func_8002D404(byte at D_801084FC, 0x33, 0x37, 5)). */
void func_80100D24(StgRec *arg0) {
    D_80108500 = 0;
    func_8002D320(arg0->f88, 0x120011, func_8002D404(*PS1_P(u8, D_801084FC), 0x33, 0x37, 5));
}

/* Steps two scripts of 4-byte entries (halfword duration at entry +2): first at D_801084F4 with counter D_801084F8, second at D_801084FC with counter D_80108500.
 * For each: if the duration is nonzero and negative, the pointer += duration * 4 and func_80100CC8 (func_80100D24 for the second) is called; if positive, the counter is incremented and, when it equals the duration, the pointer += 4 and the same call is made. */
void func_80100D80(StgRec *arg0) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_801084F4)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801084F4; /* read-modify-write through the global's address, as the original does (plain `D_801084F4 += ...` is cached) */

            *pos += dur * 4;
            func_80100CC8(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801084F8; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801084F4)[1]) { /* PS1-layout: duration halfword */
                D_801084F4 += 4;
                func_80100CC8(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_801084FC)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801084FC; /* read-modify-write through the global's address, as the original does (plain `D_801084FC += ...` is cached) */

            *pos += dur * 4;
            func_80100D24(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80108500; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801084FC)[1]) { /* PS1-layout: duration halfword */
                D_801084FC += 4;
                func_80100D24(arg0);
            }
        }
    }
}

extern u8 D_800C4C48[];
extern s32 D_800C4C64;
extern u32 D_80108504, D_80108508;
extern u32 D_80102BFC[], D_80102C20[];
void func_80100D80(StgRec *arg0);

/* One entry of the two trigger schedules (D_80108504 and D_80108508 point into them; the stage sets them): f0's low byte is 0xFF at the end, f0 and f2 are the
 * scene keys a trigger waits for, f4 selects the table word to hand on. */
typedef struct {
    u16 f0;
    u16 f2;
    u16 f4;
} SceneEnt;
PS1_LAYOUT(SceneEnt, 6);

/* Fires the entry the first cursor points at when its key equals the scene key (the halfword at the scene record's +8, then D_800C4C64) and the entry of the second when its key equals the
 * scene record's +8 and +0x1C, each with its own table and handler, and moves that cursor on by one entry (6 bytes); then runs func_80100D80. */
void func_80100EA8(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, D_80108504);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->f2 == D_800C4C64)) { /* PS1-layout: byte 0 of f0, the scene record's key halfword (+8, +9) */
        D_801084F4 = D_80102BFC[entry->f4];
        func_80100CC8(rec);
        D_80108504 += 6;
    }
    entry = PS1_P(SceneEnt, D_80108508);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)&scene_rec[8]) && ((s32)entry->f2 == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        D_801084FC = D_80102C20[entry->f4];
        func_80100D24(rec);
        D_80108508 += 6;
    }
    func_80100D80(rec);
}

void func_8002F9C4(u8 *, u8 *);
extern u8 D_80102C54[], D_80102C8C[];

/* Init handler: clears the stage record's scratch state (func_8002F9C4), sets the two flag words at +0x158 and +0x15C, points the stage's two schedule cursors (D_80108504 and D_80108508) at their first entries and steps to the next state (f08). */
void func_80100FF0(StgRec *rec) {
    func_8002F9C4((u8 *)rec, NULL);
    *(u32 *)((u8 *)rec + 0x158) = 0x02000200; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    D_80108504 = PS1_A(D_80102C54);
    D_80108508 = PS1_A(D_80102C8C);
    rec->f08++;
}

/* If state == 0: func_800322A8(rec, 1, 0), state++. */
void func_80101064(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 2, 0), state++. */
void func_801010B0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 3, 0), state++. */
void func_801010FC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_80100EA8(StgRec *);
extern u32 D_80102CE8[];

/* Calls D_80102CE8[f09](rec). If f0D == 0: func_80030150(rec + 0x1C, rec + 0x14), func_80032488(rec). Then func_80100EA8(rec). */
void func_80101148(StgRec *arg0) {
    PS1_FN(StgFn, D_80102CE8[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
        func_80032488(arg0);
    }
    func_80100EA8(arg0);
}

/* An object-loop handler (D_80102604[9][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801011B8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80100FF0((StgRec *)h);
    }
    func_80101148((StgRec *)h);
}

extern s16 D_80108510;
extern u32 D_8010850C;
/* D_80108510 = 0; func_8002D320(f88, 0x110010, func_8002D404(byte at D_8010850C, 0x2A, 0x40, 6)). */
void func_801011FC(StgRec *arg0) {
    D_80108510 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_8010850C), 0x2A, 0x40, 6));
}

extern s16 D_80108518;
extern u32 D_80108514;
/* D_80108518 = 0; func_8002D320(f88, 0x130012, func_8002D404(byte at D_80108514, 0x2A, 0x40, 6)). */
void func_80101258(StgRec *arg0) {
    D_80108518 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80108514), 0x2A, 0x40, 6));
}

/* Steps two scripts of 4-byte entries (halfword duration at entry +2): first at D_8010850C with counter D_80108510, second at D_80108514 with counter D_80108518.
 * For each: if the duration is nonzero and negative, the pointer += duration * 4 and func_801011FC (func_80101258 for the second) is called; if positive, the counter is incremented and, when it equals the duration, the pointer += 4 and the same call is made. */
void func_801012B4(StgRec *arg0) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_8010850C)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_8010850C; /* read-modify-write through the global's address, as the original does (plain `D_8010850C += ...` is cached) */

            *pos += dur * 4;
            func_801011FC(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80108510; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_8010850C)[1]) { /* PS1-layout: duration halfword */
                D_8010850C += 4;
                func_801011FC(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_80108514)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80108514; /* read-modify-write through the global's address, as the original does (plain `D_80108514 += ...` is cached) */

            *pos += dur * 4;
            func_80101258(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80108518; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80108514)[1]) { /* PS1-layout: duration halfword */
                D_80108514 += 4;
                func_80101258(arg0);
            }
        }
    }
}

extern u32 D_8010851C, D_80108520;
extern u32 D_80102DD0[];
void func_801012B4(StgRec *arg0);

/* The same two schedules as func_80100EA8 with the other pair of handlers (func_801011FC, func_80101258) and their one table, D_80102DD0. */
void func_801013DC(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, D_8010851C);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->f2 == D_800C4C64)) { /* PS1-layout: byte 0 of f0, the scene record's key halfword (+8, +9) */
        D_8010850C = D_80102DD0[entry->f4];
        func_801011FC(rec);
        D_8010851C += 6;
    }
    entry = PS1_P(SceneEnt, D_80108520);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)&scene_rec[8]) && ((s32)entry->f2 == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        D_80108514 = D_80102DD0[entry->f4];
        func_80101258(rec);
        D_80108520 += 6;
    }
    func_801012B4(rec);
}

extern u8 D_80102E04[];

/* func_8002F9C4(rec, 0); f158 = 0x02000200, the word at f15C = 0x42100200; D_8010851C = D_80108520 = the address of D_80102E04; func_800322A8(rec, 0, 0); f08++. */
void func_80101524(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, (u8 *)0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    D_8010851C = PS1_A(D_80102E04);
    D_80108520 = PS1_A(D_80102E04);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 += 1;
}

/* If state == 0: func_800322A8(rec, 1, 0), state++. */
void func_801015A0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 2, 0), state++. */
void func_801015EC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
}

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);

/* Switch on state. 0: f0C = 0, func_800322A8(rec, 3, 0), state++.
 * 1: f0C++ and, when it reaches 0x18, state++; func_8002FEA4(rec, 0x1A, 0, 0) on every call. */
void func_80101638(StgRec *arg0) {
    u8 temp_v0;
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {
    case 0:
        arg0->f0C = 0;
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state = (u8)(arg0->state + 1);
        break;
    case 1:
        temp_v0 = *(u8 *)&arg0->f0C + 1;
        arg0->f0C = temp_v0;
        if ((s8)temp_v0 == 0x18) {
            arg0->state = (u8)(arg0->state + 1);
        }
        func_8002FEA4((u8 *)arg0, 0x1A, 0, 0);
        break;
    }
}

/* If state == 0: func_800322A8(rec, 4, 0), state++. */
void func_801016E4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 5, 0), state++. */
void func_80101730(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 6, 0), state++. */
void func_8010177C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 7, 0), state++. */
void func_801017C8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

/* Switch on state. 0: func_800322A8(rec, 8, 0), state++.
 * 1: if the byte at the pointer f98 == 4: func_800322A8(rec, 9, 0), state++. */
void func_80101814(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state = arg0->state + 1;
        break;
    case 1:
        if (*PS1_P(u8, arg0->f98) == 4) {
            func_800322A8((u8 *)arg0, 9, 0);
            arg0->state = arg0->state + 1;
        }
        break;
    }
}

/* Switch on state. 0: func_800322A8(rec, 0xA, 0), state++.
 * 1: if the byte at the pointer f98 == 0x1F: func_800322A8(rec, 0xB, 0), state++. */
void func_80101898(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0xA, 0);
        arg0->state = arg0->state + 1;
        break;
    case 1:
        if (*PS1_P(u8, arg0->f98) == 0x1F) {
            func_800322A8((u8 *)arg0, 0xB, 0);
            arg0->state = arg0->state + 1;
        }
        break;
    }
}

void func_801013DC(StgRec *);
extern u32 D_80102E88[];

/* Calls D_80102E88[f09](rec). If f0D == 0: func_80030150(rec + 0x1C, rec + 0x14), func_80032488(rec). Then func_801013DC(rec). */
void func_8010191C(StgRec *arg0) {
    PS1_FN(StgFn, D_80102E88[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
        func_80032488(arg0);
    }
    func_801013DC(arg0);
}

/* An object-loop handler (D_80102604[11][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010198C(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101524((StgRec *)h);
    }
    func_8010191C((StgRec *)h);
}

/* func_8002F9C4(rec, 0); f158 = 0x02000200, the word at f15C = 0x42100200, f08++. */
void func_801019D0(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, (u8 *)0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

/* If state == 0: func_800322A8(rec, 0x10, 0), state++. */
void func_80101A20(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0, 0), state++. */
void func_80101A6C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
}

extern u32 D_80102EAC[];

/* Calls D_80102EAC[f09](rec). If f0D == 0: func_80030150(rec + 0x1C, rec + 0x14), func_80032488(rec). */
void func_80101AB8(StgRec *arg0) {
    PS1_FN(StgFn, D_80102EAC[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
        func_80032488(arg0);
    }
}

/* An object-loop handler (D_80102480[0][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101B20(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_801019D0((StgRec *)h);
    }
    func_80101AB8((StgRec *)h);
}

/* func_8002FEA4(rec, 0x100, 0, 0). */
void func_80101B64(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
}

void func_80101B8C(StgRec *arg0) {}

extern u32 D_80102EB4[];

/* Object-loop handler of an st15 stage object (installed through the object table, called by main via ObjCall): on its first call (f08 == 0) sets the scale words
 * at +0x158/+0x15C, starts animation 0 and moves on (f08++). Every call then runs the phase handler D_80102EB4[f09], copies the three words at +0x1C to the halfwords at +0x14
 * (func_80030150) and ticks the animation (func_80032488). Argument: the object header, a StgRec. No return value. */
void func_80101B94(ObjHdr *obj) {
    if (((StgRec *)obj)->f08 == 0) {
        func_8002F9C4((u8 *)obj, 0);
        ((StgRec *)obj)->f158 = 0xC800C8;
        *(u32 *)((u8 *)obj + 0x15C) = 0x421000C8; /* PS1-layout: a word over f15C and f15E */
        func_800322A8((u8 *)obj, 0, 0);
        ((StgRec *)obj)->f08++;
    }
    PS1_FN(StgFn, D_80102EB4[((StgRec *)obj)->f09])((StgRec *)obj);
    func_80030150((s32 *)((u8 *)obj + 0x1C) /* PS1-layout */, (s16 *)((u8 *)obj + 0x14) /* PS1-layout */);
    func_80032488(obj);
}

/* func_8002F9C4(rec, 0); f158 = 0x02000200, the word at f15C = 0x42100200, f08++. */
void func_80101C40(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, (u8 *)0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

/* Switch on state. 0: func_800322A8(rec, 1, 0), state++. 1: nothing. 2: f24 += 0xFFFF0000.
 * Then f0C++ (a byte) and f20 = rsin((s32)(f0C << 24) >> 19) * 0xA0. */
void func_80101C90(StgRec *arg0) {
    u8 t;

    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
        break;
    case 1:
        break;
    case 2:
        arg0->f24 += 0xFFFF0000;
        break;
    }
    t = arg0->f0C + 1;
    arg0->f0C = t;
    arg0->f20 = rsin((s32)((u32)t << 0x18) >> 0x13) * 0xA0;
}

extern u32 D_80102EBC[];

/* Calls D_80102EBC[f09](rec). If f0D == 0: func_80030150(rec + 0x1C, rec + 0x14), func_80032488(rec). */
void func_80101D4C(StgRec *arg0) {
    PS1_FN(StgFn, D_80102EBC[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
        func_80032488(arg0);
    }
}

/* An object-loop handler (D_80102480[95][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101DB4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101C40((StgRec *)h);
    }
    func_80101D4C((StgRec *)h);
}

/* Initialises a record: calls func_8002F9C4, writes the f158/f15C constants, calls func_800322A8(rec, 0, 0), sets the pad of the six f180
 * entries to 0x4210 (bit 15 on entry 3), clears f0E/f0F and advances f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a constant parked in a local only to steer the schedule (devicelint D4; the plain form differs and the farm permuter's score-0 form keeps the local); kept as the PC body. Its byte identity at commit a80697a6f is the equivalence proof (no functest). */
void func_80101DF8(StgRec *rec) {
    s32 i;
    s32 c;

    func_8002F9C4((u8 *)rec, (u8 *)0);
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E */
    func_800322A8((u8 *)rec, 0, 0);
    c = 0x4210; /* the constant in a local: the plain store in the loop loads it after the counter (6 lines off) */
    for (i = 5; i >= 0; i--) {
        rec->f180[i].pad = c;
    }
    *(u16 *)((u8 *)rec + 0xE) = 0; /* PS1-layout: the halfword over f0E and f0F */
    rec->f180[3].pad |= 0x8000;
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st15/nonmatchings/text", func_80101DF8);
#endif

/* Switch on state. Case 0: func_800322A8(rec, 0, 0) and state++. Case 1: nothing. Case 2: f24 +=
 * 0xFFFF0000 (u32 arithmetic). After the switch, always: f0C = (u8)(f0C + 1) and f20 =
 * rsin((s8)f0C * 32) * 0xA0. */
void func_80101E80(StgRec *arg0) {
    u8 t;

    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
        break;
    case 1:
        break;
    case 2:
        arg0->f24 += 0xFFFF0000;
        break;
    }
    t = *(u8 *)&arg0->f0C + 1;
    arg0->f0C = t;
    arg0->f20 = rsin((s8)t * 32) * 0xA0;
}

extern u32 D_80102EC0[];

/* Calls D_80102EC0[f09](rec). If f0D == 0: func_80030150(rec + 0x1C, rec + 0x14), func_80032488(rec). */
void func_80101F3C(StgRec *arg0) {
    PS1_FN(StgFn, D_80102EC0[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
        func_80032488(arg0);
    }
}

/* If f08 == 0: func_80101DF8(rec). Then func_80101F3C(rec); the halfword at +0xE += 4.
 * Builds an identity-scale matrix m (diagonal 0x1000), RotMatrixY(halfword at +0xE, m), copies it to m2,
 * MulMatrix(matrix at +0x248, m2) and MulMatrix(matrix at +0x288, m). */
void func_80101FA4(ObjHdr *h) {
    MATRIX m;
    MATRIX m2;

    if (((StgRec *)h)->f08 == 0) {
        func_80101DF8((StgRec *)h);
    }
    func_80101F3C((StgRec *)h);
    *(u16 *)((u8 *)h + 0xE) += 4; /* PS1-layout: the halfword over f0E and f0F */
    /* identity written as word stores, as the original (halfword stores of the typed MATRIX change the code) */
    ((s32 *)&m)[0] = 0x1000;
    ((s32 *)&m)[1] = 0;
    ((s32 *)&m)[2] = 0x1000;
    ((s32 *)&m)[3] = 0;
    ((s32 *)&m)[4] = 0x1000;
    ((s32 *)&m)[5] = 0;
    ((s32 *)&m)[6] = 0;
    ((s32 *)&m)[7] = 0;
    RotMatrixY(*(s16 *)((u8 *)h + 0xE), &m); /* PS1-layout */
    m2 = m;
    MulMatrix((MATRIX *)((u8 *)h + 0x248), &m2); /* PS1-layout */
    MulMatrix((MATRIX *)((u8 *)h + 0x288), &m); /* PS1-layout */
}

extern u32 D_8010318C[];

/* Runs the state handler of a stage record: calls the function that the table D_8010318C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80102080(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8010318C[obj->f08])(obj);
}

extern u32 D_8010307C[];
extern u8 D_800AD168[];
s32 func_801023B4(StgAnim *a);
void func_800319F4(u8 *);

/* f20 and f1C = D_8010307C[f03] (a script address). f0C = byte 2 of the script at f20 and f0D = 0.
 * The word at +0x1C is then replaced by D_800AD168 + (byte 0 + (byte 1 << 8)) * 2, with both bytes
 * read from the address that word held (the script's first entry). When func_801023B4(rec) is
 * nonzero, func_800319F4(rec). Finally f08 = 1, regardless. */
void Stg_anim_start(StgRec *arg0) {
    u32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_v0_b;

    temp_v0 = D_8010307C[arg0->f03];
    arg0->f20 = temp_v0;
    arg0->f1C = temp_v0;
    temp_v1 = PS1_P(u8, arg0->f20)[2];
    arg0->f0D = 0;
    arg0->f0C = temp_v1;
    temp_a0 = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */)[1];
    temp_v0_b = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */)[0];
    *(u32 *)&arg0->pos.z = PS1_A(D_800AD168) + (((u32)temp_v0_b + ((u32)temp_a0 << 8)) * 2); /* PS1-layout */
    if (func_801023B4((StgAnim *)arg0) != 0) {
        func_800319F4((u8 *)arg0);
    }
    arg0->f08 = 1;
}

void Stg_anim_palette_step(StgRec *);
/* f0D++. If f0C < (s8)f0D: func_801023B4(rec) and, when it returns nonzero, func_800319F4(rec). Then Stg_anim_palette_step(rec). */
void func_80102158(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801023B4((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    Stg_anim_palette_step(arg0);
}

extern u16 D_801030E8[];
extern u16 D_801030EA[];
extern u16 D_801030EC[];

/* With k = f03 * 3, base = D_801030E8[k] and count = D_801030EA[k] (halfwords). When D_801030EC[k]
 * is nonzero and count is nonzero: for i < count, each of the three 5-bit channels (masks 0x1F,
 * 0x3E0, 0x7C00) of the halfwords prev_image[i] (c0) and cur_image[i] (c1) is blended as c0 + (c1
 * - c0) * f0D / f0C (signed division), and the result is stored with mask 0x8000 set in the
 * halfword D_800AD168[base + i]. When D_801030EC[k] is 0 instead: only if f0D == 0,
 * func_800176DC(prev_image, D_800AD168 + base, count / 16). */
void Stg_anim_palette_step(StgRec *arg0) {
    s32 k = arg0->f03 * 3;
    s32 base = D_801030E8[k];
    s32 count = D_801030EA[k];
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[6]; /* matching form: unused frame filler, the original frame is larger */
    s32 i;
    s32 c0, c1;
    s32 duration;
    s32 r, g, b;

    if (D_801030EC[k] != 0) {
        if (count != 0) {
            i = 0;
            do {
                c0 = PS1_P(u16, ((StgAnim *)arg0)->prev_image)[i];
                c1 = PS1_P(u16, ((StgAnim *)arg0)->cur_image)[i];
                duration = arg0->f0C;
                /* f0D is read again in each channel term: caching it changes 43 lines and the size from 500 to 496 B */
                r = (c0 & 0x1F) + ((((c1 & 0x1F) - (c0 & 0x1F)) * arg0->f0D) / duration);
                g = ((c0 & 0x3E0) >> 5) + (((((c1 & 0x3E0) >> 5) - ((c0 & 0x3E0) >> 5)) * arg0->f0D) / duration);
                b = ((c0 & 0x7C00) >> 10) + (((((c1 & 0x7C00) >> 10) - ((c0 & 0x7C00) >> 10)) * arg0->f0D) / duration);
                ((u16 *)D_800AD168)[base + i] = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)b << 10); /* the (s32) keeps the -0x8000 constant signed (an unsigned or folds into ori) */
                i++;
            } while (i < count);
        }
    } else {
        if (arg0->f0D == 0) {
            func_800176DC(PS1_P(u16, ((StgAnim *)arg0)->prev_image), (u16 *)D_800AD168 + base, count / 16);
        }
    }
}

/* Steps an animation script. prev_image = cur_image. With ctl the signed control byte of the current entry:
 * ctl == -1: returns -1 when entry_ticks == ticks_shown (else the entry stays); other negative ctl: entry = script + (ctl & 0x7F) * 4; ctl >= 0: entry += 4.
 * Then entry_ticks = the new entry's duration, ticks_shown = 0, cur_image = D_800AD168 + (lo + hi * 0x100) * 2. Returns 0. */
s32 func_801023B4(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}
