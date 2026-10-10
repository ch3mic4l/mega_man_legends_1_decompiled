#include "common.h"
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
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */

s32 func_80048E6C(u8 *arg0);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
void func_8002C8CC(u8 *, s32, s32, s32);

extern u16 Game_stage;

void func_80107EC8(StgRec *);

s16 func_801054AC(StgRec *, s32);

void func_80053A30(void);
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
void func_8010031C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011206C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011220C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80112210);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801122D0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80112300);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011234C);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100384);

void func_8001DCD0(u32);
void func_8001DEE4(void);
void func_8001E460(s32, s32, s32);
void func_8001E4C4(u8 *, u8 *);
s32 func_8001DA58(u32 arg0);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_80113128;
extern StgEnt8 D_80113130[];

void func_80100578(void) {
    func_8001DEE4();
    func_8001DCD0(0x604);
    func_8001DCD0(0x605);
    func_8001E4C4((u8 *)&D_80113128, (u8 *)&D_80113130[D_800C1B62]);
    if (func_8001DA58(0x37U) != 0) {
        func_8001E460(4, 0, 0);
    }
    D_800989FC = 0;
}

extern u8 D_800989F8[];
extern s8 D_800C1B61;
extern u32 D_801130D0[];
extern u32 D_80113110[];

/* The handlers of D_80113110 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

void func_801005F0(void) {
    if (func_8001DA58(0x1FFU) == 0) {
        PS1_FN(StgFnR, D_80113110[D_800C1B61])((StgRec *)D_800989F8);
    }
    if (func_8001DA58(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_801130D0[D_800C1B62])[D_800C1B61])((StgRec *)D_800989F8);
    }
}

void func_80100690(StgRec *arg0) {
    s32 temp_v1;
    u8 next;

    temp_v1 = arg0->f04 & 0xFF;
    if (temp_v1 == 0) {
        next = arg0->f04 + 1;
    } else if (temp_v1 == 1 && ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0))) {
        func_8001E460(4, 0, 0);
        next = 0xFF;
    } else {
        return;
    }
    arg0->f04 = next;
}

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
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern s8 D_800C3570;
extern s8 D_800C3571;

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
    D_800C3564 = (s16) arg4;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100788);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801008D8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100984);

void func_8001DF10(void *);
extern u8 D_80112F90[];

void func_80100A48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F90);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100A94);

extern u8 D_80112F70[];

void func_80100B48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100B94);

void func_80100C48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100C94);

void func_80100D48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100D94);

void func_80100E48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100E94);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100F48);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80100FFC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801010B0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010116C);

s32 func_8001DA58(u32 arg0);

s32 func_80101228(StgRec *arg0) {
    if ((arg0->f04 == 0) && (func_8001DA58(0x22E) != 0) && (func_8001DA58(0x22F) == 0)) {
        func_8001DA8C(0x22F);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

extern u8 D_80113190;
extern u8 D_801131A4;
void func_8001EB98(u8 *);

s32 func_80101280(StgRec *arg0) {
    if (arg0->f04 == 0) {
        if (D_800C1B62 < 8) {
            func_8001DCD0(0x22DU);
        }
        if ((func_8001DA58(0x22DU) != 0) && (func_8001DA58(0x22EU) == 0)) {
            func_8001DDE4(0x55);
        }
        if ((func_8001DA58(0x22EU) != 0) && (func_8001DA58(0x22FU) != 0)) {
            func_8001EB98(&D_80113190);
        }
        if ((func_8001DA58(0x55U) != 0) && (func_8001DA58(0x233U) == 0)) {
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

s32 func_80101360(StgRec *arg0) {
    if ((arg0->f04 == 0) && (func_8001DA58(0x233U) != 0)) {
        if (func_8001DA58(0x234U) == 0) {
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

s32 func_80101404(StgRec *arg0) {
    func_8001DA8C(0x1FF);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101424);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101478);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101508);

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

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101604);

typedef struct {
    u8 f0;   /* 0x00 */
    u8 pad1;
    u8 f2;   /* 0x02 */
    u8 f3;   /* 0x03 */
} St08Obj;

u8 *func_80031418(void);
u8 *func_80031518(void);
u8 *func_80031734(void);
void func_80101478();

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

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101858);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801018CC);

void func_80101F84(void *arg0) {
    func_801018CC(arg0);
}

extern u32 D_80113228[];

void func_80101FA4(StgRec *arg0) {
    PS1_FN(StgFn, D_80113228[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80101FE0);

s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80017C30(u32);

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

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80102158);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801021D8);

void func_80102320(StgRec *arg0) {}

void func_80017C30(u32);
void func_8001F158();
extern s16 D_80098A72;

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

extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern u16 D_800B5206;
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
extern s8 D_80118514;
s32 func_80042238(u8 *);

void func_801023A4(StgRec *arg0) {
    if (func_80042238(D_800B51B0) != 0) {
        D_800B51B9 = 0x10;
        D_800B526D |= 0x10;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_800B51BA = 0;
        D_80118514 = 0;
        D_800B55E8 = *(u16 *)D_800B51C4;
        D_800B55EA = (u16)D_800B51C6[0];
        D_800B55EC = (u16)D_800B51C8[0];
        D_800B55D8 = (s32)((u32)*(u16 *)D_800B51C4 << 16);
        D_800B55DC = (s32)((u32)(u16)D_800B51C6[0] << 16);
        D_800B55E0 = (s32)((u32)(u16)D_800B51C8[0] << 16);
        D_800B55F2 = D_800B5206;
        arg0->f05 = 0;
        arg0->f06 = 0;
        arg0->f07 = 0;
        arg0->f04 = (u8)(arg0->f04 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80102498);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80102A24);

extern u32 D_8011330C[];

void func_80102B58(StgRec *arg0) {
    PS1_FN(StgFn, D_8011330C[arg0->f04])(arg0);
}

extern u32 D_80113874[];

void func_80102B94(StgRec *arg0) {
    PS1_FN(StgFn, D_80113874[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80102BD0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80102D90);

void func_80102F4C(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_801138A4[];

void func_80102F6C(StgRec *arg0) {
    PS1_FN(StgFn, D_801138A4[arg0->state])(arg0);
}

extern u8 D_801138B4[][16];
s32 func_8010545C(s32);
void func_80102FA8(StgRec *arg0) {
    u8 *row = D_801138B4[arg0->f0E & 3];

    arg0->fAC = func_8010545C(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_801053BC(s32);

void func_80103018(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_801053BC(arg0->f02);
        arg0->state++;
    }
}

void func_8010308C(StgRec *arg0) {
    if (arg0->f350 == 0 || --arg0->f350 == 0) {
        if (arg0->fA7 < 0) {
            if (arg0->f02 == 0x49) {
                arg0->fAC = 9;
                arg0->state++;
            } else {
                arg0->state = 0;
            }
        }
    }
}

void func_801030F4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_801138F4[];

void func_80103110(StgRec *arg0) {
    PS1_FN(StgFn, D_801138F4[arg0->state])(arg0);
}

s16 func_801054AC(StgRec *, s32);

void func_8010314C(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_801054AC(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80113960[][16];
extern u8 D_80113920[];
s32 func_8010546C(u8);
extern u8 D_80113980[];
void func_801031A4(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80113960[0];
    u8 *idx = D_80113920 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010546C(arg0->f02);
        arg0->f44 = func_801054AC(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010545C(arg0->f02);
        row = D_80113960[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010546C(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80113980;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_801054FC(StgRec *, s32, s32);
void func_80103308(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_801054FC(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010545C(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_801033EC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80103414(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80103490(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010545C(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_801053BC(s32);

void func_8010350C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_801053BC(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010546C(u8);
void func_80103570(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010545C(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010546C(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80103658(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    if (delta == 0) {
        arg0->state = 1;
        if (arg0->f35C != 0) {
            arg0->pos = arg0->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            arg0->f56 = arg0->f352;
        }
        arg0->f35C = 1 - arg0->f35C;
    }
}

u8 func_801054FC(StgRec *, s32, s32);
s32 func_8010546C(u8);
void func_80103714(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_801054FC(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010546C(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010546C(u8);

void func_801037B8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010546C(arg0->f02);
    }
}

extern u32 D_80113990[];

void func_801037FC(StgRec *arg0) {
    PS1_FN(StgFn, D_80113990[arg0->state])(arg0);
}

void func_80103838(StgRec *arg0) {
    u8 state = arg0->state;
    u8 e = arg0->f0E;
    s16 v;
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f362 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    state++;
    v = e << 3;
    arg0->f366 = v;
    arg0->f360 = v;
    arg0->state = state;
}

extern u8 D_801139BC[][16];
extern u8 D_801139AC[];
void func_8010386C(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_801139BC[0];
    u8 sel = D_801139AC[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_801054AC(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_801054AC(arg0, 1);
            arg0->fAC = func_8010546C(arg0->f02);
        }
        row = D_801139BC[0];
        break;
    case 1:
        arg0->fAC = func_8010545C(arg0->f02);
        row = D_801139BC[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010546C(arg0->f02);
        row = D_801139BC[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801039D8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80103BAC);

void func_80103CDC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80103D04(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if (delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

u8 func_801054FC(StgRec *, s32, s32);
void func_80103DAC(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_801054FC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010546C(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_801139EC[];

void func_80103E38(StgRec *arg0) {
    PS1_FN(StgFn, D_801139EC[arg0->state])(arg0);
}

void func_80103E74(StgRec *arg0) {
    arg0->f44 = func_801054AC(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80103ED0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801040F8);

void func_80104298(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801042C0(StgRec *arg0) {
    if (func_801054FC(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010545C(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80104368(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_801043CC(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010546C(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_80113A58[];

void func_8010441C(StgRec *arg0) {
    PS1_FN(StgFn, D_80113A58[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80104458(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010545C(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80104544(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_801053BC(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010545C(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_80104618(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010545C(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010545C(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801046BC);

u8 func_801046BC(StgRec *);
void func_80104740(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_801046BC(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80113A68[];

void func_80104804(StgRec *arg0) {
    PS1_FN(StgFn, D_80113A68[arg0->sub.cnt])(arg0);
}

void func_80104840(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010545C(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010492C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_801053BC(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010545C(arg0->f02);
    }
}

void func_80104A00(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_801046BC(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80113A74[];

void func_80104AC4(StgRec *arg0) {
    PS1_FN(StgFn, D_80113A74[arg0->sub.cnt])(arg0);
}

void func_80104B00(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_801054FC(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010545C(arg0->f02);
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0;

void func_80104C54(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0 == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            arg0->fAC = 5;
        } else {
            arg0->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_8010545C(s32);

void func_80104CA4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010545C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80113A8C[];

void func_80104D08(StgRec *arg0) {
    PS1_FN(StgFn, D_80113A8C[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80104D44);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80104EA4(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80104F2C(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010545C(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80104FE4(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010503C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl[0] |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_80113AA0[];

void func_80105110(StgRec *arg0) {
    PS1_FN(StgFn, D_80113AA0[arg0->sub.cnt])(arg0);
}

void func_8010514C(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80105234(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_801052B4(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010545C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80105354(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &arg0->sub;
    if (obj == arg0) {
        if (obj->f02 == 0x34) {
            obj->f09 = 6;
        } else if (obj->f02 == 0x11) {
            obj->f09 = 7;
        } else if (obj->f02 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

s32 func_801053BC(s32 arg0) {
    switch (arg0 & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

s32 func_8010545C(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010546C(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_801137F8[];

s16 func_801054AC(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_801137F8[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801054FC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801055A4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80105718);

extern u32 D_80113AAC[];

void func_80105B60(StgRec *arg0) {
    PS1_FN(StgFn, D_80113AAC[arg0->f09])(arg0);
}

typedef struct {
    u8 b[8];
} StgBytes8; /* unaligned-capable 8-byte copy unit */

void func_80105B9C(StgRec *arg0, StgRec *arg1) {
    u8 sp28[8];

    *(StgBytes8 *)sp28 = *(StgBytes8 *)((u8 *)arg0 + 0x14);
    *(u16 *)&sp28[2] -= 0x1E;
    func_800341BC(sp28, 0x1E, 0, 0x8000, arg0->f01, (u8 *)arg1 + 8, 0x0C800000, 0x800000, 0x80);
    *(u32 *)((u8 *)arg1 + 8) = 0;
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void func_8002F9C4(u8 *, u8 *);
void func_800322A8(u8 *, s32, s32);

void func_80105C2C(StgRec *arg0) {
    s32 temp_v1;
    s32 temp_v0;
    s32 temp_v1_2;

    arg0->pos.x = 0x1F4;
    arg0->pos.y = -1;
    arg0->pos.z = -0xA0;
    *(u32 *)&arg0->f54 = 0; /* PS1-layout */
    arg0->f56 = 0x400;
    arg0->f03 = 0;
    *(u32 *)&arg0->f64 = 0; /* PS1-layout */
    *(u32 *)&arg0->f58 = 0; /* PS1-layout */
    *(u32 *)&arg0->f44 = 0; /* PS1-layout */
    *(u32 *)&arg0->f48 = 0; /* PS1-layout */
    *(u32 *)&arg0->f64 = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)&arg0->f74 = 0; /* PS1-layout */
    arg0->f00 |= 2;
    temp_v1 = (s32)((u32)arg0->pos.x << 16);
    ((StgMove *)arg0)->fix2.x = temp_v1;
    ((StgMove *)arg0)->fix.x = temp_v1;
    temp_v0 = (s32)((u32)arg0->pos.z << 16);
    temp_v1_2 = (s32)((u32)arg0->pos.y << 16);
    ((StgMove *)arg0)->fix2.z = temp_v0;
    ((StgMove *)arg0)->fix.z = temp_v0;
    ((StgMove *)arg0)->fix2.y = temp_v1_2;
    ((StgMove *)arg0)->fix.y = temp_v1_2;
    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    *(u32 *)&arg0->f158 = 0x02000200;
    arg0->f15E = 0x4210;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    func_800322A8((u8 *)arg0, 0, 0);
    *(u32 *)&arg0->f350 = 0; /* PS1-layout */
    arg0->f09 += 1;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80105D54);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80105F1C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801060C0);

extern u32 D_80113AB4[];

void func_80106218(StgRec *arg0) {
    PS1_FN(StgFn, D_80113AB4[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80106254);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80106428);

extern u32 D_80113AC4[];

void func_801066D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80113AC4[arg0->f09])(arg0);
}

extern u8 D_800C4C4C;
extern u32 D_80113ACC[];

void func_80106714(ObjHdr *h) {
    if (D_800C4C4C == 0xB) {
        func_80031824((u8 *)(StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80113ACC[((StgRec *)h)->f08])((StgRec *)h);
}

typedef void StgFnRecU32(StgRec *, u32);
extern u32 D_80113AD8[];

void func_80106770(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u32 temp_a1;

    *(StgBytes8 *)((u8 *)arg0 + 0x2C) = *(StgBytes8 *)((u8 *)arg0 + 0x14);
    *(u32 *)&arg0->f34 = arg0->f1C; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x3C) = arg0->f24; /* PS1-layout */
    temp_a1 = arg0->f28;
    arg0->f40 = temp_a1;
    *(StgBytes8 *)((u8 *)arg0 + 0x5C) = *(StgBytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFnRecU32, D_80113AD8[arg0->f03])(arg0, temp_a1);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010683C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80106910);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80106D50);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80106EB8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80106F40);

void func_80107008(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80107028(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107050);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107180);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801071F4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107264);

extern u32 D_80113AE0[];
void func_801072C8(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80113AE0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107364);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801073F8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107470);

void func_80107620(StgRec *);
extern s16 D_80098A72;

void func_80107560(StgRec *arg0) {
    switch (arg0->f09) {
    case 0:
        func_80107620(arg0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        return;
    case 1:
        if (D_80098A72 == 0) {
            func_80053A08(0, 3);
            arg0->f09 = (u8) (arg0->f09 + 1);
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)arg0, 0x90, 0, 0);
        return;
    }
}

void func_80107620(StgRec *arg0) {
    s16 temp_v0;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (s32)((u32)temp_v0 << 0x10);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    func_800322A8((u8 *)arg0, 2, 0);
    arg0->state = 0;
}

extern u32 D_80113AF8[];

typedef void StgFnPA(StgRec *, u32);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80032488(void *);

void func_801076BC(ObjHdr *arg0) {
    u32 temp_a1;
    u8 temp_v0;

    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = ((StgRec *)arg0)->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    ((StgRec *)arg0)->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFnPA, D_80113AF8[((StgRec *)arg0)->f08])((StgRec *)arg0, temp_a1);
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)arg0)->state;
    if (temp_v0 != 0) {
        func_80032488(arg0);
        return;
    }
    ((StgRec *)arg0)->state = (u8)(temp_v0 + 1);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801077AC);

void func_80107AE4(StgRec *arg0) {
    s16 temp_v0;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32)(temp_v0 << 0x10);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->state = 0;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107B80);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107C70);

void func_80107D70(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80107EC8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107DC8);

void func_80107EA8(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80107EC8);

void func_80107FA4(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

/* One 0x3C0-byte slot of the 16-slot pool at D_8009F108 (PS1-layout): the signed byte at 0 (zero when the slot is free) and the
 * byte at 2 (0x50 for the slot this routine looks for); the rest is not understood yet. */
typedef struct {
    s8 f0;
    u8 f1;
    u8 f2;
    u8 pad3[0x3BD];
} StgPoolSlot0;
PS1_LAYOUT(StgPoolSlot0, 0x3C0);

extern StgPoolSlot0 D_8009F108[];

/* The first slot in use with the marker 0x50; one past the pool's end when there is none. */
StgPoolSlot0 *func_80107FF8(void) {
    StgPoolSlot0 *p;
    s32 i;

    p = D_8009F108;
    for (i = 0; i < 16; i++) {
        if ((p->f0 != 0) && (p->f2 == 0x50)) {
            return p;
        }
        p++;
    }
    return p;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80108040);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80108180);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801082F0);

void func_80032488(void *rec);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *arg0);

void func_801084C0(StgRec *arg0) {
    s16 temp_a1;
    s16 temp_v0;

    temp_a1 = arg0->f44;
    if (temp_a1 != 0) {
        func_8002FEA4((u8 *)arg0, temp_a1, 0, 0);
        temp_v0 = func_80048E6C((u8 *)arg0);
        arg0->pos.y = temp_v0;
        arg0->f20 = (u32)temp_v0 << 16;
    }
    if ((s8) arg0->f0E == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, arg0->f0D, 0);
    arg0->f0E = 0;
}

extern u32 D_80113B30[];

void func_80108540(StgRec *arg0) {
    PS1_FN(StgFn, D_80113B30[arg0->f09])(arg0);
}

void func_8010857C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_80113B3C[];

void func_8010859C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80113B3C[arg0->f08])(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x3C, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80108608);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010876C);

void func_801088EC(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010890C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80108C68);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80108D18);

void func_80108EF0(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80108F00);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010912C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109370);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801093EC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801094A4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109530);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801095A0);

extern u32 D_80113FC4[];

void func_80109710(StgRec *arg0) {
    PS1_FN(StgFn, D_80113FC4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010974C);

s16 func_8004920C(void *);
void func_8010A418(StgRec *, s32);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_80113FD4[];

void func_801099DC(StgRec *arg0) {
    VECTOR scale;
    MATRIX *temp_s1;
    u32 temp_a1;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = arg0->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    arg0->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    arg0->f58 = 0;
    arg0->f54 = 0;
    PS1_FN(StgFnPA, D_80113FD4[arg0->f09])(arg0, temp_a1);
    ((StgMove *)arg0)->pos.y = func_8004920C((u8 *)arg0 + 0x14);
    func_8010A418(arg0, 0x100);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C);
    ((StgMove *)arg0)->fix.y = (s32)((u32)((StgMove *)arg0)->pos.y << 16);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    func_80051B68((u8 *)arg0, 1, -1, 0x01000008U);
}

void func_80109B1C(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80109B3C(void) {}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109B44);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109B7C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109BF8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109DF4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80109FBC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010A148);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010A418);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010A54C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010A6F0);

extern u8 D_80113FEC[];

void func_8010A7E4(StgRec *arg0) {
    VECTOR scale;
    MATRIX *temp_s1;
    u8 temp_v0;
    u8 temp_v1;

    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    arg0->f02 = 4;
    temp_v0 = arg0->f00;
    temp_v1 = (u8)arg0->f0C;
    *(u32 *)&arg0->f54 = 0; /* PS1-layout */
    *(u32 *)&arg0->f58 = 0;
    *(u32 *)&arg0->f44 = 0;
    *(u32 *)&arg0->f48 = 0;
    *(u32 *)&arg0->f64 = 0;
    arg0->f70 = 0;
    *(u32 *)&arg0->f74 = 0;
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f00 = temp_v0 | 6;
    arg0->f56 = (s16)(((u32)temp_v1 << 9) & 0xE00);
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C);
    arg0->f02 = 0x2F;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    arg0->f6E = 0x400;
    arg0->f78 = PS1_A(D_80113FEC);
    arg0->f10 = 0;
    arg0->fB4 = 0x808080;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_8010A8E8(void) {}

void func_8010A8F0(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_80113FF8[];

void func_8010A910(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80113FF8[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010A94C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010AA94);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010ABAC);

void func_8010AD74(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010AD94);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010AEC8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010AF40);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010B0A0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010B248);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010B654);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010B774);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010B7E0);

extern u32 D_80114024[];

void func_8010B888(StgFx *arg0) {
    VECTOR scale;
    MATRIX *temp_s0;
    u32 temp_a1;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = ((StgRec *)arg0)->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    ((StgRec *)arg0)->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFnPA, D_80114024[((StgRec *)arg0)->f08])((StgRec *)arg0, temp_a1);
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s0, &scale);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010B9D0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010BA88);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010BBE0);

void func_8010BC9C(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010BCBC);

s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

void func_8010BD3C(StgRec *arg0) {
    Bytes8 sp28;

    sp28 = *(Bytes8 *)((u8 *)arg0 + 0x14);
    func_800341BC((u8 *)&sp28, 0x1E, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xBC, 0x0C800000, 0x800000, 0x80);
    *(u32 *)&arg0->fBC = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010BDC0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010BECC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010C0E4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010C268);

extern u8 D_800C4C4C;
extern u32 D_801140C0[];
void func_800318D8(u8 *arg0);

void func_8010C37C(ObjHdr *h) {
    if (D_800C4C4C == 0xB) {
        func_800318D8((u8 *)h);
        return;
    }
    PS1_FN(StgFn, D_801140C0[((StgRec *)h)->f08])((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010C3D8);

void func_8010C4AC(StgRec *arg0) {
    u8 sp28[8];

    *(StgBytes8 *)sp28 = *(StgBytes8 *)((u8 *)arg0 + 0x14);
    func_800341BC(sp28, 0x78 - arg0->f0D * 0x1E, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xBC, 0x04880000, 0x800000, 0x80);
    *(u32 *)&arg0->fBC = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010C544);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010C670);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010C784);

u8 *func_80036294(u8 id);
extern u32 D_801140F4[];

/* A handler of the table D_801140F4: the record and the object of its near-object id (func_80036294). */
typedef void StgObjFn(StgRec *, u8 *);

/* ObjCallR handler (objhdr.h): no result. */
void func_8010CB24(ObjHdr *h) {
    PS1_FN(StgObjFn, D_801140F4[((StgRec *)h)->f08])((StgRec *)h, func_80036294(((StgRec *)h)->f0F));
}

extern u32 D_801140FC[];

void func_8010CB78(StgRec *arg0) {
    PS1_FN(StgFn, D_801140FC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010CBB4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010CE6C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010CED8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D000);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D06C);

void func_8010D190(void) {}

void func_8010D198(void) {}

extern u32 D_80114128[];

void func_8010D1A0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 sp28[8];

    func_80051B68((u8 *)arg0, 7, 0, 0U);
    PS1_FN(StgFn, D_80114128[arg0->f08])(arg0);
    *(StgBytes8 *)sp28 = *(StgBytes8 *)((u8 *)arg0 + 0x38);
    *(u16 *)&sp28[2] -= 0x50;
    func_800341BC(sp28, 0x64, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
    *(u32 *)&arg0->f48 = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D260);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D3BC);

extern u32 D_80114134[];

void func_8010D474(StgRec *arg0) {
    PS1_FN(StgFn, D_80114134[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D4B0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D600);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010D908);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010DE88);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010DED4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010DF3C);

void func_8010DFE8(u8 arg0, u8 arg1) {
    s32 t;
    if (Game_stage == 0x105) {
        t = arg0 * 4 + 0x681;
        func_8001DA8C(t + arg1);
    }
}

extern u32 D_80114160[];

void func_8010E028(StgRec *arg0) {
    PS1_FN(StgFn, D_80114160[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E064);

extern u32 D_8011416C[];

void func_8010E114(StgRec *arg0) {
    u8 sp28[8];

    PS1_FN(StgFn, D_8011416C[arg0->f03])(arg0);
    if (arg0->f03 != 2) {
        func_80051B68((u8 *)arg0, 7, 0, 0U);
        *(StgBytes8 *)sp28 = *(StgBytes8 *)((u8 *)arg0 + 0x38);
        *(u16 *)&sp28[2] -= 0x2D;
        func_800341BC(sp28, 0x28, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
        *(u32 *)&arg0->f48 = 0; /* PS1-layout */
    }
}

void func_80031A4C(u8 *);
void func_8010E1E4(StgRec *arg0) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = arg0->f38;
        p->f38.y = arg0->f38.y - 0x28;
        func_80031A4C((u8 *)arg0);
    }
}

extern u32 D_80114178[];

void func_8010E260(StgRec *arg0) {
    PS1_FN(StgFn, D_80114178[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E29C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E340);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E520);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E6C4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E79C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010E828);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010EA20);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010EAA8);

extern u32 D_801141A0[];

void func_8010EB70(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 sp28[8];

    func_80051B68((u8 *)arg0, 7, 0, 0U);
    PS1_FN(StgFn, D_801141A0[arg0->f08])(arg0);
    *(StgBytes8 *)sp28 = *(StgBytes8 *)((u8 *)arg0 + 0x38);
    *(u16 *)&sp28[2] -= 0x2D;
    func_800341BC(sp28, 0x32, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
    *(u32 *)&arg0->f48 = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010EC30);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010ECD4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010ED14);

void func_8010EF00(StgRec *arg0) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = arg0->f38;
        p->f38.y = arg0->f38.y - 0x28;
        func_80031A4C((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010EF7C);

extern u32 D_80114214[];

void func_8010EFE8(StgRec *arg0) {
    PS1_FN(StgFn, D_80114214[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010F024);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010F23C);

typedef struct {
    s16 count;  /* 0x00 */
    s16 pad2;   /* 0x02 */
    u32 pad4;   /* 0x04 */
} St08Cnt;
extern St08Cnt D_801141BC[];
extern u32 D_80118548[];

void func_8010F274(StgRec *arg0) {
    s16 i;

    for (i = 0; i < D_801141BC[arg0->f03].count; i++) {
        func_800318D8(PS1_P(u8, D_80118548[i]));
    }
    func_80031A4C((u8 *)arg0);
}

void func_8010F324(void) {}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010F32C);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010F3DC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010F6C4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010F900);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010FB38);

void func_8010FD94(void *);
extern u8 D_8009CF88[];
extern u8 D_80118588[];

void func_8010FCD0(StgRec *arg0) {
    s16 i;

    for (i = 0; i < D_801141BC[arg0->f03].count; i++) {
        func_8010FD94(D_8009CF88 + D_80118588[i] * 0x10C);
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010FD94);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8010FE78);

void func_8002F9C4(u8 *, u8 *);

void func_8010FFB0(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    VECTOR scale;
    SVECTOR rot;
    u8 *temp_s0;

    if (D_800C4C4C == 0xB) {
        func_80031A4C((u8 *)arg0);
        return;
    }
    if (arg0->f08 == 0) {
        arg0->f00 |= 6;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
        temp_s0 = (u8 *)arg0 + 0x18;
        arg0->f40 = 0x808080;
        rot.vx = 0;
        rot.vy = 0;
        rot.vz = 0;
        RotMatrixYXZ(&rot, (MATRIX *) temp_s0);
        scale.vx = 0x200;
        scale.vy = 0x200;
        scale.vz = 0x200;
        ScaleMatrix((MATRIX *) temp_s0, &scale);
        arg0->f38.y = -1;
        arg0->f38.x = 0;
        arg0->f38.z = 0x200;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

extern u32 D_80114224[];

void func_80110084(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80114224[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801100C0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110150);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110314);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801103A8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110434);

void func_8001A008(s16, s32, s32);
void func_8001D854(u8);
s32 func_80042238(u8 *);
void func_801100C0();
void func_80110150(void *);
extern u8 D_80098788;

void func_801104C8(StgRec *arg0) {
    switch (arg0->f09) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_80110150(arg0);
            func_8001D854(0x10);
            func_801100C0(0, -1, 0x300, 0);
            arg0->f09 = arg0->f09 + 1;
            return;
        }
        return;
    case 1:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            func_8001A008(0x21, 1, 0);
            func_80053A08(0, 0xD);
            arg0->f09 = 0;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_801105AC);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110A54);

extern u32 D_80114394[];

void func_80110BA0(StgRec *arg0) {
    PS1_FN(StgFn, D_80114394[arg0->f08])(arg0);
}

extern u32 D_801143A0[];

void func_80110BDC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801143A0[arg0->f08])(arg0);
    *(u32 *)&arg0->f48 = 0; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110C28);

void func_80051B68(u8 *, s32, s32, u32);
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
extern u32 D_800B5334;

void func_80110CC0(StgRec *arg0) {
    func_80051B68((u8 *)arg0, 7, 0, 0);
    if (D_800B5334 == PS1_A(arg0)) {
        D_800B5334 = 0;
    }
    func_800341BC((u8 *)arg0 + 0x38, 0x28, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
}

extern u32 D_80118054[];
extern u32 D_80118064[];

void func_80110D44(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 fn;

    if (arg0->f0D == 0) {
        fn = D_80118054[arg0->f03];
    } else {
        fn = D_80118064[arg0->f03];
    }
    PS1_FN(StgFn, fn)(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110DB0);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110EA8);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80110FE4);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111108);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111248);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111370);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111420);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8011154C);

extern u32 D_8011833C[];

void func_80111608(StgRec *arg0) {
    PS1_FN(StgFn, D_8011833C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111644);

s32 func_8011193C(void);
void func_800319F4(u8 *);
void func_80111748(StgRec *);
void func_801116E0(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8011193C()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80111748(arg0);
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111748);

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_8011193C);

extern u32 D_8011847C[];

void func_801119F0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011847C[arg0->f08])(arg0);
}

s32 func_8003AC24(s32);
extern u8 D_80118345;
extern u8 D_8011837F[];
extern u8 D_801183B9[];
extern u8 D_801183F3[];
extern u8 D_8011842D[];

void func_80111A2C(StgRec *h) {
    s32 temp_v0;
    u8 temp_v1;

    temp_v0 = func_8003AC24(0x40100);
    *(s32 *)((u8 *)h + 0x20) = temp_v0;
    if (temp_v0 == 0) {
        func_800319F4((u8 *)h);
        return;
    }
    ((u8 *)h)[0x15] = 0;
    ((u8 *)h)[0x18] = 0;
    ((u8 *)h)[0x17] = 0;
    ((u8 *)h)[0x16] = 0;
    ((u8 *)h)[0x14] = 0;
    ((u8 *)h)[0x19] = D_80118345;
    ((u8 *)h)[0x1A] = D_8011837F[((u8 *)h)[0x15] * 2];
    ((u8 *)h)[0x1B] = D_801183B9[((u8 *)h)[0x16] * 2];
    ((u8 *)h)[0x1C] = D_801183F3[((u8 *)h)[0x17] * 2];
    temp_v1 = D_8011842D[((u8 *)h)[0x18] * 2];
    ((u8 *)h)[0x8] = ((u8 *)h)[0x8] + 1;
    ((u8 *)h)[0x1D] = temp_v1;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111B08);

extern u32 D_80118508[];

void func_80111D24(StgRec *arg0) {
    PS1_FN(StgFn, D_80118508[arg0->f08])(arg0);
}

extern u8 D_80118485;
extern u8 D_801184BF[];
extern u8 D_801184F9[];
extern u8 D_80118533[];
extern u8 D_8011856D[];

void func_80111D60(StgRec *h) {
    s32 temp_v0;
    u8 temp_v1;

    temp_v0 = func_8003AC24(0x30100);
    *(s32 *)((u8 *)h + 0x1C) = temp_v0;
    if (temp_v0 == 0) {
        func_800319F4((u8 *)h);
        return;
    }
    ((u8 *)h)[0x15] = 0;
    ((u8 *)h)[0x18] = 0;
    ((u8 *)h)[0x17] = 0;
    ((u8 *)h)[0x16] = 0;
    ((u8 *)h)[0x14] = 0;
    ((u8 *)h)[0x16] = D_80118485;
    ((u8 *)h)[0x17] = D_801184BF[((u8 *)h)[0x15] * 2];
    ((u8 *)h)[0x18] = D_801184F9[((u8 *)h)[0x16] * 2];
    ((u8 *)h)[0x19] = D_80118533[((u8 *)h)[0x17] * 2];
    temp_v1 = D_8011856D[((u8 *)h)[0x18] * 2];
    ((u8 *)h)[0x8] = ((u8 *)h)[0x8] + 1;
    ((u8 *)h)[0x1A] = temp_v1;
}

INCLUDE_ASM("asm/us/ovl/st08/nonmatchings/text", func_80111E3C);
