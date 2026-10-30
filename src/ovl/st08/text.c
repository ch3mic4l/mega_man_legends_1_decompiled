#include "common.h"
#include "nearobj.h"
#include "sndseq.h"
#include "stgqueue.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "cornerrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */

s32 func_80048E6C(u8 *arg0);
void func_8002C8CC(u8 *, s32, s32, s32);

extern u16 Game_stage;

void func_80107EC8(StgRec *);

s16 func_801054AC(StgRec *, s32);

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_801018CC(void *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_8011206C[];
extern u8 D_8011220C[];
extern u8 D_80112210[];
extern u8 D_801122D0[];
extern u8 D_80112300[];
extern u8 D_8011234C[];
/* Stores the addresses of D_8011206C, D_8011220C, D_80112210, D_801122D0, D_80112300 and D_8011234C into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void func_8010031C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011206C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011220C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80112210);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801122D0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80112300);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011234C);
}

extern u32 D_80112434[], D_8011262C[], D_801127DC[], D_8011295C[];
extern u8 D_801127F4[], D_801128E4[];
extern s16 D_80112974[];
extern s8 D_800C1B62[];
extern s8 D_800C356D;
extern s8 D_800B55FE[];
extern u8 D_800B5320[], D_800B5321[];
void func_80100578(void);

/* Draw set-up of the title entry D_800C1B61 selects (st08's copy of the family in the st0b..st1e overlays): the list func_80022FD4 gets from D_80112434, the entry's rectangle
 * (include/ovl/stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50. Entry 0 sets scene flag 0x31B, clears D_800B55FE and,
 * from scene D_800C1B62 = 5 on, hands func_8003AC9C the slot Map_cell_tile makes of D_80112974 with the key 0x93300; entry 4 sets D_800B5321 to 1, D_800B5320 to 0 and D_800B55FE to -1; any other entry
 * clears the player's byte f44E. Then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10(0) and the controller's next step func_80100578. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    func_80022FD4(PS1_P(u32, D_80112434[D_800C1B61[0]]));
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
    pl = (PL_WORK *)D_800B51B0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    switch (entry) {
    case 0:
        func_8001DA8C(0x31B);
        D_800B55FE[0] = 0;
        if (D_800C1B62[0] >= 5) {
            func_8003AC9C(Map_cell_tile(D_80112974), 0x93300);
        }
        break;
    case 4:
        D_800B5321[0] = 1;
        D_800B5320[0] = 0;
        D_800B55FE[0] = -1;
        break;
    default:
        pl->f44E = 0;
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_801127DC[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_8011262C[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    func_800371A0(&D_801128E4[D_8011295C[rec] * 8], &D_801127F4[rec * 40]);
    func_8005DC10(0);
    func_80100578();
}

void func_8001DCD0(u32);
void func_8001DEE4(void);
void func_8001E460(s32, s32, s32);
void func_8001E4C4(u8 *, u8 *);
s32 Sce_flag_test(u32 arg0);
extern s32 D_800989FC;
extern s32 D_80113128;
extern StgEnt8 D_80113130[];

/* Calls func_8001DEE4(), func_8001DCD0(0x604) and (0x605), then func_8001E4C4(&D_80113128, &D_80113130[D_800C1B62[0]]). When scene flag 0x37 is set it calls func_8001E460(4, 0, 0). Finally D_800989FC = 0. */
void func_80100578(void) {
    func_8001DEE4();
    func_8001DCD0(0x604);
    func_8001DCD0(0x605);
    func_8001E4C4((u8 *)&D_80113128, (u8 *)&D_80113130[D_800C1B62[0]]);
    if (Sce_flag_test(0x37U) != 0) {
        func_8001E460(4, 0, 0);
    }
    D_800989FC = 0;
}

extern u8 D_800989F8[];
extern u32 D_801130D0[];
extern u32 D_80113110[];

/* The handlers of D_80113110 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

/* Tests scene flag 0x1FF twice, in two separate ifs (so both handlers can run if the first one sets it). Scene flag 0x1FF clear: calls the handler D_80113110[D_800C1B61[0]] with D_800989F8. Scene flag 0x1FF set: calls D_801130D0[D_800C1B62[0]][D_800C1B61[0]] with D_800989F8. */
void func_801005F0(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        PS1_FN(StgFnR, D_80113110[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_801130D0[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* State byte f04: 0 -> 1. 1 -> when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100690(StgRec *arg0) {
    s32 temp_v1;
    /* u8 kept: widening `next` to u32/s32 gives 5 differing lines (formlint) */
    u8 next;
    u8 f04 = arg0->f04;

    temp_v1 = f04;
    if (temp_v1 == 0) {
        next = f04 + 1;
    } else if (temp_v1 == 1 && ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0))) {
        func_8001E460(4, 0, 0);
        next = 0xFF;
    } else {
        return;
    }
    arg0->f04 = next;
}

/* When f04 is 0 it sets f04 = 0xFF. */
void func_80100708(StgRec *arg0) {
    if (arg0->f04 == 0) {
        arg0->f04 = 0xFF;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C3570;
extern s8 D_800C3571;

/* Fills the block at D_800C3560..D_800C3571: D_800C356C = 2, D_800C356E = arg0, D_800C356F = arg1, D_800C3560 = arg2, D_800C3562 = arg3, D_800C3564 = arg4, D_800C356A = 0, D_800C356D = 0, D_800C3571 = 0xA, D_800C3570 = 2. */
void func_80100724(s8 arg0, s8 arg1, s16 arg2, s16 arg3, u16 arg4) {
    D_800C356C = 2;
    D_800C356E = arg0;
    D_800C356F = arg1;
    D_800C3560 = arg2;
    D_800C3562 = arg3;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xA;
    D_800C3570 = 2;
    D_800C3564 = arg4;
}

extern u32 D_80098A58;
extern s8 D_800C1B88;
extern u8 D_80112F78[];
void func_8001DF10(void *);

/* State byte f04. 0: func_8001DF10(D_80112F78), f04 = 1. 1: while mask 0x08000000 of D_80098A58 is clear, scene flag 0x604 -> func_80100724(8, 3, 0, 0, 0), else 0x605 -> func_80100724(8, 4, 0, 0, 0), else 0x606 -> D_800C1B88 = 0, func_8001DA8C(0x200), func_80100724(5, 0, 0x426, -1, 0x239F); then clears scene flags 0x604 and 0x605. Scene flag 0x607 is set when player f16B has mask 2 set, cleared otherwise. */
void func_80100788(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F78);
        arg0->f04 = arg0->f04 + 1;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x604) != 0) {
                func_80100724(8, 3, 0, 0, 0);
            } else if (Sce_flag_test(0x605) != 0) {
                func_80100724(8, 4, 0, 0, 0);
            } else if (Sce_flag_test(0x606) != 0) {
                D_800C1B88 = 0;
                func_8001DA8C(0x200);
                func_80100724(5, 0, 0x426, -1, 0x239F);
            }
            func_8001DCD0(0x604);
            func_8001DCD0(0x605);
        }
        if (pl->f16B & 2) {
            func_8001DA8C(0x607);
        } else {
            func_8001DCD0(0x607);
        }
        break;
    }
}

extern u8 D_8011297C[];

/* Walks the 4-byte entries at D_8011297C (halfword flag id, terminated by 0xFFFF; byte 2 is the argument). The first entry whose scene flag is set calls func_8001DDE4(entry[2]) and returns. If none is set and byte 4 of the record is 0 it calls func_8001DDE4(0x51) and sets byte 4 to 0xFF. */
void func_801008D8(StgRec *r) {
    u8 *arg0 = (u8 *)r;
    u8 *e;
    u16 id; /* narrow: widening it to u32/s32 changes 3 lines and shrinks the function from 172 to 168 bytes */

    e = D_8011297C;
    id = *(u16 *)e;
    if (id != 0xFFFF) {
        do {
            if (Sce_flag_test(id) != 0) {
                func_8001DDE4(e[2]);
                return;
            }
            e += 4;
            id = *(u16 *)e;
        } while (id != 0xFFFF);
    }
    if (arg0[4] == 0) { /* PS1-layout: byte 4 of the caller's record */
        func_8001DDE4(0x51);
        arg0[4] = 0xFF; /* PS1-layout */
    }
}

u8 *func_80031734(void);

/* Same entry walk as func_801008D8 over D_8011297C (first set scene flag -> func_8001DDE4(entry[2]), return). If none is set and byte 4 of the record is 0: func_80031734() returns a record; when it is not NULL its byte 0 = 1 and byte 2 = 0x33. The record's byte 4 = 0xFF in either case. */
void func_80100984(StgRec *r) {
    u8 *arg0 = (u8 *)r;
    u8 *e;
    u16 id; /* narrow, as in func_801008D8 */
    u8 *obj;

    e = D_8011297C;
    id = *(u16 *)e;
    if (id != 0xFFFF) {
        do {
            if (Sce_flag_test(id) != 0) {
                func_8001DDE4(e[2]);
                return;
            }
            e += 4;
            id = *(u16 *)e;
        } while (id != 0xFFFF);
    }
    if (arg0[4] == 0) { /* PS1-layout: byte 4 of the caller's record */
        obj = func_80031734();
        if (obj != NULL) {
            obj[0] = 1; /* PS1-layout: first free pool record */
            obj[2] = 0x33; /* PS1-layout */
        }
        arg0[4] = 0xFF; /* PS1-layout */
    }
}

extern u8 D_80112F90[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80112F90 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100A48(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_80112F90);
        obj->f04 = 0xFF;
    }
}

void func_8001E20C(s32 arg0);
extern u8 D_80112F80[];

/* State byte f04. 0: func_8001DF10(D_80112F80); when scene flag 0x37 is set it calls func_8001E20C(2) and func_8001E20C(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100A94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

extern u8 D_80112F70[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80112F70 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100B48(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_80112F70);
        obj->f04 = 0xFF;
    }
}

/* State byte f04. 0: func_8001DF10(D_80112F80); when scene flag 0x37 is set it calls func_8001E20C(2) and func_8001E20C(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100B94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

/* When f04 is 0 it calls func_8001DF10(D_80112F70) and sets f04 = 0xFF. */
void func_80100C48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

/* State byte f04. 0: func_8001DF10(D_80112F80); when scene flag 0x37 is set it calls func_8001E20C(2) and func_8001E20C(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100C94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

/* When f04 is 0 it calls func_8001DF10(D_80112F70) and sets f04 = 0xFF. */
void func_80100D48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

/* State byte f04. 0: func_8001DF10(D_80112F80); when scene flag 0x37 is set it calls func_8001E20C(2) and func_8001E20C(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100D94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

/* When f04 is 0 it calls func_8001DF10(D_80112F70) and sets f04 = 0xFF. */
void func_80100E48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80112F88[];

/* State byte f04. 0: func_8001DF10(D_80112F88); when scene flag 0x37 is set it calls func_8001E20C(5) and func_8001E20C(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100E94(StgRec *arg0) {
    u32 temp_v1;
    u32 next;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_8001DF10(D_80112F88);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        next = arg0->f04 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x225U) == 0 && Sce_flag_test(0x37U) == 0) {
            return;
        }
        func_8001E460(4, 0, 0);
        next = 0xFF;
        break;
    default:
        return;
    }
    arg0->f04 = next;
}

/* State byte f04. 0: func_8001DF10(D_80112F88); when scene flag 0x37 is set it calls func_8001E20C(5) and func_8001E20C(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100F48(StgRec *arg0) {
    u32 temp_v1;
    u32 next;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_8001DF10(D_80112F88);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        next = arg0->f04 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x225U) == 0 && Sce_flag_test(0x37U) == 0) {
            return;
        }
        func_8001E460(4, 0, 0);
        next = 0xFF;
        break;
    default:
        return;
    }
    arg0->f04 = next;
}

extern u8 D_80112F98[];
/* State byte f04. 0: func_8001DF10(D_80112F98); when scene flag 0x37 is set it calls func_8001E20C(5) and func_8001E20C(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_80100FFC(StgRec *arg0) {
    u32 temp_v1;
    u32 next;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_8001DF10(D_80112F98);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        next = arg0->f04 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x225U) == 0 && Sce_flag_test(0x37U) == 0) {
            return;
        }
        func_8001E460(4, 0, 0);
        next = 0xFF;
        break;
    default:
        return;
    }
    arg0->f04 = next;
}

void func_80101424(void);
extern u8 D_80112FA0[];

/* State byte f04. 0: func_80101424(), func_8001DF10(&D_80112FA0); when scene flag 0x37 is set it calls func_8001E20C(5) and func_8001E20C(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_801010B0(StgRec *arg0) {
    u32 temp_v1;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_80101424();
        func_8001DF10(&D_80112FA0);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

extern u8 D_80112FA8[];
/* State byte f04. 0: func_80101424(), func_8001DF10(&D_80112FA8); when scene flag 0x37 is set it calls func_8001E20C(5) and func_8001E20C(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls func_8001E460(4, 0, 0) and sets f04 = 0xFF. */
void func_8010116C(StgRec *arg0) {
    u32 temp_v1;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_80101424();
        func_8001DF10(&D_80112FA8);
        if (Sce_flag_test(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}


/* When f04 is 0, scene flag 0x22E is set and 0x22F is clear it calls func_8001DA8C(0x22F). Always calls func_8001DA8C(0x1FF); returns 0. */
s32 func_80101228(StgRec *arg0) {
    if ((arg0->f04 == 0) && (Sce_flag_test(0x22E) != 0) && (Sce_flag_test(0x22F) == 0)) {
        func_8001DA8C(0x22F);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

extern u8 D_80113190;
extern u8 D_801131A4;
void func_8001EB98(u8 *);

/* When f04 is 0: if D_800C1B62[0] < 8 it calls func_8001DCD0(0x22D); scene flag 0x22D set and 0x22E clear -> func_8001DDE4(0x55); 0x22E and 0x22F both set -> func_8001EB98(&D_80113190); 0x55 set and 0x233 clear -> func_8001EB98(&D_801131A4); then func_8001DA8C(0x7E6). Always calls func_8001DA8C(0x1FF); returns 0. */
s32 func_80101280(StgRec *arg0) {
    if (arg0->f04 == 0) {
        if (D_800C1B62[0] < 8) {
            func_8001DCD0(0x22DU);
        }
        if ((Sce_flag_test(0x22DU) != 0) && (Sce_flag_test(0x22EU) == 0)) {
            func_8001DDE4(0x55);
        }
        if ((Sce_flag_test(0x22EU) != 0) && (Sce_flag_test(0x22FU) != 0)) {
            func_8001EB98(&D_80113190);
        }
        if ((Sce_flag_test(0x55U) != 0) && (Sce_flag_test(0x233U) == 0)) {
            func_8001EB98(&D_801131A4);
        }
        func_8001DA8C(0x7E6U);
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

void func_8001E3F0(s32);
void func_8001EB98(u8 *);
extern u8 D_801131B8[];
extern u8 D_801131CC[];
extern u8 D_801131E0[];

/* When f04 is 0 and scene flag 0x233 is set: with flag 0x234 clear it calls func_8001EB98(D_801131B8) and func_8001E3F0(0xB), otherwise func_8001EB98(D_801131CC); then func_8001EB98 on D_801131E0 and D_801131E0 + 0x14. Always calls func_8001DA8C(0x1FF); returns 0. */
s32 func_80101360(StgRec *arg0) {
    if ((arg0->f04 == 0) && (Sce_flag_test(0x233U) != 0)) {
        if (Sce_flag_test(0x234U) == 0) {
            func_8001EB98(D_801131B8);
            func_8001E3F0(0xB);
        } else {
            func_8001EB98(D_801131CC);
        }
        func_8001EB98(D_801131E0);
        func_8001EB98(D_801131E0 + 0x14);
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

/* Calls func_8001DA8C(0x1FF); returns 0. */
s32 func_80101404(StgRec *arg0) {
    func_8001DA8C(0x1FF);
    return 0;
}

s32 func_8003AC9C(s32 slot, s32 key);
s32 Map_cell_tile(s16 *arg0);
extern StgPos D_80100004;

/* Copies D_80100004 to a local StgPos and calls func_8003AC9C(Map_cell_tile(&pos), PS1_STAGE_WINDOW). */
void func_80101424(void) {
    StgPos tmp = D_80100004;

    func_8003AC9C(Map_cell_tile((s16 *)&tmp), (s32)PS1_STAGE_WINDOW);
}

extern s8 D_800B51B8;
extern s8 D_800B55F8;
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern u8 D_800B526D;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern s16 D_800B55F0;
extern u16 D_800B55F2;
extern s16 D_800B55F4;

/* Sets D_800B51B8 = 3 and D_800B51B9 = 1, stores arg0..arg2 in the halfwords D_800B55E8/EA/EC and (<< 16) in the words D_800B55D8/DC/E0, D_800B55F2 = arg3, clears D_800B55F0, D_800B55F4 and D_800B55F8, and ORs mask 0x10 into D_800B526D. */
void func_80101478(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    D_800B51B8 = 3;
    D_800B51B9 = 1;
    D_800B55E8 = arg0;
    D_800B55EA = arg1;
    D_800B55EC = arg2;
    D_800B55D8 = (u32)arg0 << 0x10;
    D_800B55DC = (u32)arg1 << 0x10;
    D_800B55E0 = (u32)arg2 << 0x10;
    D_800B55F0 = 0;
    D_800B55F2 = arg3;
    D_800B55F4 = 0;
    D_800B55F8 = 0;
    D_800B526D |= 0x10;
}

/* Table of three 0x10-byte records, each starting with a u32. Finds the first record whose value is <= arg1; that record and those after it are shifted down one place (the u32 and the halfwords at +4..+0xA; the last record is dropped), arg1 is stored in the u32 and its index is returned. Returns 3 when arg1 is below all three. */
s32 func_80101508(u8 *arg0, u32 arg1) {
    s32 i;
    u8 *cur;
    u8 *dst;
    u16 *src;
    u16 *out;
    s32 j;
    s32 lim; /* signed compare of the addresses (slt), as the original */

    /* PS1-layout: three 0x10-byte records (u32 score, four u16), shifted down to insert arg1 */
    i = 0;
    cur = arg0;
    do {
        if (arg1 >= *(u32 *)cur) {
            if (i < 2) {
                dst = arg0 + 0x20; /* PS1-layout: record 2 of the table at arg0 */
                lim = i * 0x10 + (s32)PS1_A(arg0);
                do {
                    j = 0;
                    src = (u16 *)(dst - 0x10);
                    out = (u16 *)dst;
                    *(u32 *)out = *(u32 *)src;
                    do {
                        out[2] = src[2];
                        src++;
                        out++;
                        j++;
                    } while (j < 4);
                    dst -= 0x10;
                } while (lim < (s32)PS1_A(dst));
            }
            *(u32 *)cur = arg1;
            /* the original returns a u8 index: dropping the mask changes 1 line (the andi) */
            return i & 0xFF;
        }
        i++;
        cur += 0x10;
    } while (i < 3);
    return 3;
}

/* Fills the block at D_800C3560..D_800C3571: D_800C356C = 1, D_800C356E = 8, D_800C356F = 2, D_800C3560 = arg0, D_800C3562 = arg1, D_800C3564 = arg2, D_800C356A = arg3, D_800C356D = 0, D_800C3571 = 0xA, D_800C3570 = 2. */
void func_8010159C(s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
    D_800C356C = 1;
    D_800C356E = 8;
    D_800C356F = 2;
    D_800C3560 = arg0;
    D_800C3562 = arg1;
    D_800C3564 = arg2;
    D_800C356A = arg3;
    D_800C356D = 0;
    D_800C3571 = 0xA;
    D_800C3570 = 2;
}

typedef struct {
    u8 f0;   /* 0x00 */
    u8 pad1;
    u8 f2;   /* 0x02 */
    u8 f3;   /* 0x03 */
    u8 pad4[0x4];
    u8 f8;   /* 0x08 */
} St08Obj;

extern s32 D_800C4C54[];
extern u16 D_800C0C26;
extern u16 D_800C0C2A[];

u8 *func_80031418(void);

#ifdef NON_MATCHING
/* Frame counter D_800C4C54 (+1 per call): at 900 sets rec f04 = 6; every 300 frames allocates a pool slot (func_80031418) and
 * marks it f0 = 1, f2 = 8, f8 = 2. Then narrows the two button masks D_800C0C26/2A to the player's pad bits (mask 0x09 kept)
 * and drops the left/right bits when the stick Y is past +-0xC8. */
void func_80101604(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *slot;
    s32 frames;

    frames = (s32)((u32)D_800C4C54[0] + 1u);
    D_800C4C54[0] = frames;
    if (frames >= 0x384) {
        rec->f04 = 6;
        return;
    }
    if (frames == (frames / 300) * 300) {
        slot = func_80031418();
        if (slot != NULL) {
            slot[0] = 1; /* PS1-layout */
            slot[2] = 8; /* PS1-layout */
            slot[8] = 2; /* PS1-layout */
        }
    }
    D_800C0C2A[0] &= pl->f12C | pl->f12E | (pl->f13A | pl->f13C) | 9;
    D_800C0C26 &= pl->f134 | (pl->f12C | pl->f12E | (pl->f13A | pl->f13C)) | 9;
    if (D_800B51C4[0] < -0xC8) {
        D_800C0C26 &= ~pl->f12C;
        D_800C0C2A[0] &= ~pl->f12C;
    }
    if (D_800B51C4[0] >= 0xC9) {
        D_800C0C26 &= ~pl->f12E;
        D_800C0C2A[0] &= ~pl->f12E;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101604);
#endif

u8 *func_80031518(void);
void func_80101478();

/* Spawns objects: two from func_80031418() (f0 = 1, f2 = 8, f3 = loop index 0 and 1), one from func_80031518() (f0 = 1, f2 = 0x21) and one from func_80031734() (f0 = 1, f2 = 0x1F, f3 = 1), each only when the call returns non-NULL. Ends with func_80101478(0, -1, -0xE0, 0x800). */
void func_80101798(void) {
    s32 i;
    St08Obj *temp_v0;
    St08Obj *temp_v0_2;
    St08Obj *temp_v0_3;

    for (i = 0; i < 2; i++) {
        temp_v0 = (St08Obj *)func_80031418();
        if (temp_v0 != NULL) {
            temp_v0->f0 = 1;
            temp_v0->f2 = 8;
            temp_v0->f3 = i;
        }
    }
    temp_v0_2 = (St08Obj *)func_80031518();
    if (temp_v0_2 != NULL) {
        temp_v0_2->f0 = 1;
        temp_v0_2->f2 = 0x21;
    }
    temp_v0_3 = (St08Obj *)func_80031734();
    if (temp_v0_3 != NULL) {
        temp_v0_3->f0 = 1;
        temp_v0_3->f2 = 0x1F;
        temp_v0_3->f3 = 1;
    }
    func_80101478(0, -1, -0xE0, 0x800);
}

void func_8005C224(s32 value);
extern s32 D_800C1C30;
extern u8 D_800C4C52[];
extern s32 D_80113208[];
extern s32 D_80113220;
extern u8 D_80113224;

/* D_800C1C30 == 3: func_8005C224(D_80113220 + 2 * d * d) with d = D_800C4C52[0] - D_80113224. Otherwise func_8005C224(D_80113208[D_800C1C30 * 2]). */
void func_80101858(void) {
    s32 d;
    s32 value;

    if (D_800C1C30 == 3) {
        s32 sq;
        d = D_800C4C52[0] - D_80113224;
        sq = d * d;
        func_8005C224(D_80113220 + sq * 2);
    } else {
        value = D_80113208[D_800C1C30 * 2];
        func_8005C224(value);
    }
}

void func_8001E6C0(s32, s32, s32);
void func_80039820(void);
void func_80042314(u8 *arg0);
s32 func_80042238(u8 *);
extern s16 D_80098A72;
extern u8 D_800A395C;
#ifdef NON_MATCHING
extern u8 D_800BC730[], D_800C1C24[], D_8011320C[];
extern u8 D_80098788, D_80118510;
extern s8 D_800C1B93, D_800B55FB;
extern s16 D_800AD146;
extern s32 D_800C4C58;
void func_8005C230(s32);
void func_8005C23C(s32);
typedef struct {
    u8 pad0[0x10];
    u32 f10, f14, f18;
    u8 pad1C[0x24];
    u32 f40, f44, f48;
} St08SceneMotion;
PS1_LAYOUT(St08SceneMotion, 0x4C);
/* Run the score scene through motion, messages, ranking and reward states.
 * Read the player and scene gates, update motion and stage state, and call
 * the score display helpers every frame, including while waiting. */
void func_801018CC(void *record) {
    StgRec *controller = (StgRec *)record;
    St08SceneMotion *motion = (St08SceneMotion *)D_800BC730;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    int message, flag;
    switch (controller->f04) {
    case 0:
        if (func_80042238(D_800B51B0)) {
            func_8001D854(0x10); func_80101798();
            D_800C1B93 = 2; func_800425FC((CornerRec *)player, 0);
            D_800B55FB = 1; func_8001E6C0(0, 0, 0);
            motion->f14 = (u32)-0x01000000; motion->f18 = 0x04900000;
            motion->f40 = 0x08000000; motion->f44 = 0x00700000;
            motion->f10 = 0; motion->f48 = 0x02000000;
            controller->f04 = 1;
        }
        break;
    case 1:
        if (D_80098A72 == 0 && D_80098788 == 0) {
            func_8001A008(0x19, 1, 0); controller->f04 = 2;
        }
        break;
    case 2:
        if (controller->f05 == 0) {
            motion->f18 += 0xFFEE0000u;
            if ((s32)motion->f18 <= -0x020E0000) {
                motion->f18 = (u32)-0x020E0000; ++controller->f05;
            }
        } else {
            motion->f40 += 0xFFD30000u;
            if ((s32)motion->f40 <= 0) {
                motion->f40 = 0; func_80053A08(0, 0);
                controller->f04 = 3; controller->f05 = 0;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001D854(0x10); func_80053A08(0, (u32)D_800C1C30 + 9);
            controller->f04 = 4;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
            func_8001A050(0x163, &player->pos); D_800AD146 = 0x1E;
            Cd_enqueue_4_id(0x2001000F); D_800C4C52[0] = 0;
            D_800C4C58 = 0; D_800C4C54[0] = 0; func_80042314(D_800B51B0);
            func_80053A08(2, 0x1A); func_80053A08(1, 0x23);
            func_80053A08(3, (u32)D_800C1C30 + 0x2D); controller->f04 = 5;
        }
        break;
    case 5: func_80101604(controller); break;
    case 6:
        if (func_80042238(D_800B51B0)) {
            func_8001A050(0x163, &player->pos); func_8001D854(0x40);
            func_80053AA4(2); func_80053AA4(3); func_80053AA4(1);
            func_80053A08(0, 0x1F); controller->f04 = 7;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
            if (D_800C4C52[0] < D_8011320C[(u32)D_800C1C30 * 8]) {
                func_8001A008(0x1A, 1, 0); func_80053A08(0, 3); D_80118510 = 0xFF;
            } else {
                D_80118510 = func_80101508(D_800C1C24, D_800C4C52[0]);
                func_8001E3F0(7);
                flag = Sce_flag_test(0x314);
                if (D_80118510 == 0) {
                    if (!flag && D_800C1C30 == 3) {
                        func_8005C218(100); func_80053A08(0, 7); func_8001DA8C(0x314);
                    } else { func_80101858(); func_80053A08(0, 6); }
                    func_8001A008(0x1C, 1, 0); func_8001A050(0x164, &player->pos);
                } else {
                    if (!flag && D_800C1C30 == 3) {
                        func_8005C218(100); func_8001DA8C(0x314); func_80053A08(0, 5);
                    } else { func_80101858(); func_80053A08(0, 4); }
                    func_8001A008(0x1B, 1, 0);
                }
                if ((u32)D_800C1C30 < 3) ++D_800C1C30;
            }
            controller->f04 = 8;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            message = 0x1D;
            if (D_80118510 < 3) { func_8005C24C(D_80118510 + 9); message = 0x1C; }
            func_80053A08(0, message); controller->f04 = 9;
        }
        break;
    case 9:
        if (!(D_80098A58 & 0x08000000) && func_8001A0A8(0) == 0) {
            if ((u8)D_80098A58 == 0) { func_80017C30(9); controller->f04 = 10; }
            else { func_80053A08(0, 8); controller->f04 = 13; }
        }
        break;
    case 10: if (D_80098A72 == 0) controller->f04 = 11; break;
    case 11: func_80101798(); func_80017C30(1); controller->f04 = 12; break;
    case 12: if (D_80098A72 == 0) controller->f04 = 3; break;
    case 13:
        if (!(D_80098A58 & 0x08000000)) {
            func_8010159C(-190, -65, 662, 0x800); controller->f04 = 14;
        }
        break;
    case 14:
        if (D_800C356C == 2) {
            func_8001D854(0xA0); D_800C1B93 = 0; D_800C356C = (u8)D_800C356C + 1;
            func_80042314(D_800B51B0); D_800A395C = 1; D_800B55FB = 0;
            func_80039820(); D_800AD146 = 0x7F; func_800425FC((CornerRec *)player, D_800C1B64[0]);
            controller->f00 = 0;
        }
        break;
    }
    func_8005C230(D_800C4C54[0]); func_8005C23C(D_800C4C52[0]);
}
#else
INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801018CC);
#endif


/* One-call wrapper: func_801018CC(arg0). */
void func_80101F84(void *arg0) {
    func_801018CC(arg0);
}

extern u32 D_80113228[];

/* Runs the handler of a stage record: calls the function that the table D_80113228 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80101FA4(StgRec *obj) {
    PS1_FN(StgFn, D_80113228[obj->f04])(obj);
}

u8 *func_8001EAE8(u8 *);
extern u32 D_800BC7F0;
extern u8 D_80113238[];
extern u8 D_8011324C[];
extern u8 D_801132EC[];
void func_8001F158(void);

/* State byte f05. 0: func_8001EAE8(D_80113238) returns an object whose byte 6 has mask 0x20 cleared; func_8001E6C0(0, 0, 0), D_800BC7F0 = address of D_8011324C, fA4 = address of D_801132EC, f05 = 1 and falls into case 1. 1: when func_80042238(player) is non-zero: player kind = 3, player f09 = 0, mask 2 cleared from player f00, f05 = f06 = f07 = 0, f04++ and func_8001F158(). */
void func_80101FE0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *obj;

    switch (arg0->f05) {
    case 0:
        obj = func_8001EAE8(D_80113238);
        obj[6] &= 0xDF; /* PS1-layout */
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_8011324C);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801132EC);
        arg0->f05 = arg0->f05 + 1;
        /* fallthrough */
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 &= 0xFD;
            arg0->f05 = 0;
            arg0->f06 = 0;
            arg0->f07 = 0;
            arg0->f04 = arg0->f04 + 1;
            func_8001F158();
        }
        break;
    }
}

s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80017C30(u32);

/* When f08 is not 0xFF it calls the handler fA4[1] with the record; when func_8001DE84() is then non-zero: func_80017C30(10), f05 = 0, f04 += 1. When f08 is 0xFF: f05 = 0, f04 += 2. Always ends with func_8001EC0C() and func_8001F070(). */
void func_801020C4(StgRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
        if (func_8001DE84() != 0) {
            func_80017C30(10);
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
    } else {
        arg0->f05 = 0;
        arg0->f04 += 2;
    }
    func_8001EC0C();
    func_8001F070();
}

/* When f08 is not 0xFF it calls the handler fA4[1] with the record. When D_80098A72 is 0 the byte at +4 is incremented. Ends with func_8001EC0C() and func_8001F070(). */
void func_80102158(StgRec *h) {
    if (((StgHdlRec *)h)->f08 != 0xFF) {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)h)->fA4)[1])(h);
    }
    if (D_80098A72 == 0) {
        ((StgHdlRec *)h)->pad0[4] = (u8) (((StgHdlRec *)h)->pad0[4] + 1);
    }
    func_8001EC0C();
    func_8001F070();
}

void func_8003697C(void);

/* State byte f05. 0: f05 = 1. 1: when D_80098A72 is 0: func_8003697C(), func_80042314(player), D_800A395C = 1, func_80039820(), f05++. 2: fills the block at D_800C3560..D_800C3571 (D_800C356C = 2, D_800C356E = 8, D_800C356F = 1, D_800C3560 = -0x100, D_800C3562 = -1, D_800C3564 = 0x80, D_800C356A = 0, D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 2), ORs mask 3 into player f00, calls func_8001DA8C(0x22E) and sets the record's f00 = 0. */
void func_801021D8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 state; /* narrow local kept: widening it to u32 changes 12 lines and shrinks the function from 328 to 308 B, to s32 changes 10 lines (324 B) */

    state = arg0->f05;
    switch (state) {
    case 0:
        arg0->f05 = state + 1;
        break;
    case 1:
        if (D_80098A72 == 0) {
            func_8003697C();
            func_80042314((u8 *)pl);
            D_800A395C = 1;
            func_80039820();
            arg0->f05 = arg0->f05 + 1;
        }
        break;
    case 2:
        D_800C356C = 2; /* stored first (store order kept for the match): after D_800C3562 the li of 2 into a1 lands later than in the original */
        D_800C356E = 8;
        D_800C356F = 1;
        D_800C3560 = -0x100;
        D_800C3562 = -1;
        D_800C3564 = 0x80;
        D_800C356A = 0;
        D_800C356D = 0;
        *(u8 *)&D_800C3571 = 0xFF;
        D_800C3570 = 2;
        pl->f00 |= 3;
        func_8001DA8C(0x22E);
        arg0->f00 = 0;
        break;
    }
}

void func_80102320(StgRec *arg0) {}

void func_80017C30(u32);

/* State byte f06. 0: func_80017C30(0xA), f06 = 1. 1: when D_80098A72 is 0 it calls func_8001F158(). */
void func_80102328(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->f06;
    switch (temp_v1) {
    case 0:
        func_80017C30(0xA);
        arg0->f06 = (u8)(arg0->f06 + 1);
        break;
    case 1:
        if (D_80098A72 == 0) {
            func_8001F158();
        }
        break;
    }
}

extern s8 D_80118514;

/* When func_80042238(player) is non-zero: D_800B51B9 = 0x10, mask 0x10 ORed into D_800B526D, D_800B55F0 = D_800B55F4 = D_800B51BA = D_80118514 = 0; copies the halfwords at D_800B51C4/C6/C8 to D_800B55E8/EA/EC (and << 16 into the words D_800B55D8/DC/E0), D_800B55F2 = D_800B5206; f05 = f06 = f07 = 0 and f04++. */
void func_801023A4(StgRec *arg0) {
    if (func_80042238(D_800B51B0) != 0) {
        D_800B51B9 = 0x10;
        D_800B526D |= 0x10;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_800B51BA = 0;
        D_80118514 = 0;
        D_800B55E8 = *(u16 *)D_800B51C4;
        D_800B55EA = D_800B51C6[0];
        D_800B55EC = D_800B51C8[0];
        D_800B55D8 = (s32)((u32)*(u16 *)D_800B51C4 << 16);
        D_800B55DC = (s32)((u32)(u16)D_800B51C6[0] << 16);
        D_800B55E0 = (s32)((u32)(u16)D_800B51C8[0] << 16);
        D_800B55F2 = D_800B5206[0];
        arg0->f05 = 0;
        arg0->f06 = 0;
        arg0->f07 = 0;
        arg0->f04 = arg0->f04 + 1;
    }
}
