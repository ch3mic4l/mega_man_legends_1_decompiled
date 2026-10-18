#include "common.h"
#include "nearobj.h"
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
extern u32 D_801130D0[];
extern u32 D_80113110[];

/* The handlers of D_80113110 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

void func_801005F0(void) {
    if (func_8001DA58(0x1FFU) == 0) {
        PS1_FN(StgFnR, D_80113110[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (func_8001DA58(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_801130D0[D_800C1B62])[D_800C1B61[0]])((StgRec *)D_800989F8);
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

void func_8001E20C(s32 arg0);
extern u8 D_80112F80[];

void func_80100A94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

extern u8 D_80112F70[];

void func_80100B48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

void func_80100B94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100C48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

void func_80100C94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100D48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

void func_80100D94(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_80112F80);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(2);
            func_8001E20C(3);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100E48(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80112F70);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80112F88[];

void func_80100E94(StgRec *arg0) {
    u8 temp_v1;
    u8 next;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_8001DF10(D_80112F88);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        next = arg0->f04 + 1;
        break;
    case 1:
        if (func_8001DA58(0x225U) == 0 && func_8001DA58(0x37U) == 0) {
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

void func_80100F48(StgRec *arg0) {
    u8 temp_v1;
    u8 next;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_8001DF10(D_80112F88);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        next = arg0->f04 + 1;
        break;
    case 1:
        if (func_8001DA58(0x225U) == 0 && func_8001DA58(0x37U) == 0) {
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
void func_80100FFC(StgRec *arg0) {
    u8 temp_v1;
    u8 next;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_8001DF10(D_80112F98);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        next = arg0->f04 + 1;
        break;
    case 1:
        if (func_8001DA58(0x225U) == 0 && func_8001DA58(0x37U) == 0) {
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

void func_801010B0(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_80101424();
        func_8001DF10(&D_80112FA0);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

extern u8 D_80112FA8[];
void func_8010116C(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->f04;
    switch (temp_v1) {
    case 0:
        func_80101424();
        func_8001DF10(&D_80112FA8);
        if (func_8001DA58(0x37U) != 0) {
            func_8001E20C(5);
            func_8001E20C(6);
        }
        arg0->f04 = arg0->f04 + 1;
        return;
    case 1:
        if ((func_8001DA58(0x225U) != 0) || (func_8001DA58(0x37U) != 0)) {
            func_8001E460(4, 0, 0);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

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

s32 func_8003AC9C(s32 slot, s32 key);
s32 func_80048C60(s16 *arg0);
extern StgPos D_80100004;

void func_80101424(void) {
    StgPos tmp = D_80100004;

    func_8003AC9C(func_80048C60((s16 *)&tmp), (s32)PS1_STAGE_WINDOW);
}

extern s8 D_800B51B8;
extern s8 D_800B55F8;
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

void func_8005C224(s32 value);
extern s32 D_800C1C30;
extern u8 D_800C4C52;
extern s32 D_80113208[];
extern s32 D_80113220;
extern u8 D_80113224;

void func_80101858(void) {
    s32 d;
    s32 value;

    if (D_800C1C30 == 3) {
        s32 sq;
        d = D_800C4C52 - D_80113224;
        sq = d * d;
        func_8005C224(D_80113220 + sq * 2);
    } else {
        value = D_80113208[D_800C1C30 * 2];
        func_8005C224(value);
    }
}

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

extern s16 D_80098A72;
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
