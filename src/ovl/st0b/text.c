#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"

void func_801134F0(StgRec *);
void func_8011352C(StgRec *);

void func_80113410(StgRec *);

void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_801033C8(void *, u8 *, s32);
void func_80102D90(void *, u8 *, s32);
void func_80103BC8(void *, u8 *, s32);
void func_80104404();

s16 func_80109BB8(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_8010F34C(void *arg0);

void func_801053B0(void *arg0);

void func_8001F158(void);

void func_800319F4(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80119D28[];

extern u8 D_801190DC[];
extern u8 D_801191A8[];
extern u8 D_801191DC[];
extern u8 D_80119260[];
extern u8 D_801192C8[];
extern u8 D_801192FC[];
void func_8010037C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801190DC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_801191A8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_801191DC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80119260);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_801192C8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801192FC);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801003E4);

void func_8001DEE4(void);
extern s32 D_800989FC;

void func_80100570(void) {
    func_8001DEE4();
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80119814[];
extern u8 D_800989F8[];
void func_80100598(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80119814[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

s32 func_8001DA58(u32 arg0);

void func_801005EC(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x1C) == 0) {
            arg0->f04 = 1;
        } else {
            arg0->f04 = 2;
        }
        return;
    case 1:
        if (func_8001DA58(0x1B) != 0) {
            func_8001DDE4(0x21);
            arg0->f04 = 0xFF;
        }
        return;
    case 2:
        if (func_8001DA58(0x1F) != 0) {
            func_8001DDE4(0x26);
            arg0->f04 = 0xFF;
        }
        return;
    }
}

void func_8010069C(StgRec *arg0) {
    if (arg0->f05 == 0 && func_8001DA58(0x1D) != 0) {
        func_8001DDE4(0x23);
        arg0->f05 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801006F0);

void func_8001DF10(void *);
extern u8 D_80119890[];

void func_801007BC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80119890);
        arg0->f04 = 0xFF;
    }
}

extern u32 D_801198A0[];

void func_80100808(StgRec *arg0) {
    PS1_FN(StgFn, D_801198A0[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80100844);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80100A64);

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
s32 Cd_is_busy(void);
void func_8002EE90(s32 a, s32 b);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *arg0);
extern u8 D_800A395C;
extern u8 D_800B5226;
extern s16 D_80098A72;
void func_80101070(s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);

void func_80100AF8(StgRec *arg0) {
    if (D_80098A72 == 0) {
        switch (arg0->f05) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            func_8002EE90(0x7E, 0x80);
            Cd_enqueue_6(0x7E);
            goto advance;
        case 1:
            if (Cd_is_busy() == 0) {
                func_8003697C();
                goto advance;
            }
            break;
        case 2:
            D_800A395C = 1;
            func_80039820();
            func_80042314(D_800B51B0);
            D_800B5226 = 0;
            D_800B51B0[0] |= 3;
        advance:
            arg0->f05 = (u8)(arg0->f05 + 1);
            break;
        case 3:
            func_80101070(1, 2);
            arg0->f00 = 0;
            break;
        }
    }
    if (arg0->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

void func_80101110();
extern u8 D_80119D04;

void func_80100C34(StgHdlRec *h) {
    if (D_80119D04 != 0) {
        func_80101110(D_80119D04, D_80119D04, D_80119D04, 2);
        D_80119D04 -= 1;
    }
    if (((StgRec *)h)->f10 == 0x64) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 0;
    }
}

void func_80100CAC(StgHdlRec *h) {
    StgRec *temp_v0;

    switch (((StgRec *)h)->f10) {
    case 0:
        temp_v0 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v0->f09 = 2;
        temp_v0->state = 0;
        temp_v0->f0D = 0;
        return;
    case 0x28:
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
        return;
    case 0x32:
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 0;
        return;
    }
}

void func_8003187C(u8 *arg0);
void func_80101070(s32, s32);

void func_80100D10(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        func_8003187C(PS1_P(u8, arg0->f24));
        func_8003187C(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80101070(0, 2);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80100D74);

extern u8 D_801198FC[];

void func_80100E2C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        func_8001EAE8(D_801198FC);
        func_8001EAE8(D_801198FC + 0x14);
        func_8001EAE8(D_801198FC + 0x28);
        func_8001EAE8(D_801198FC + 0x3C);
        func_8001EAE8(D_801198FC + 0x50);
    }
}

extern u8 D_801198AC[];

void func_80100E8C(StgHdlRec *h) {
    u8 *p;
    u8 *q;

    if (((StgRec *)h)->f10 == 0) {
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f28));
        func_80031824(PS1_P(u8, ((StgRec *)h)->f2C));
        func_80031824(PS1_P(u8, ((StgRec *)h)->f30));
        func_80031824(PS1_P(u8, ((StgRec *)h)->f34));
        func_80031824(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38));
        func_80101070(0, 0);
        ((StgRec *)h)->f06 = 0;
    }
    if (((StgRec *)h)->f06 == 0) {
        func_8001EAE8(D_801198AC);
        p = PS1_P(u8, ((StgRec *)h)->f24);
        p[9] = 3;
        p[10] = 0;
        func_8001EAE8(D_801198AC + 0x14);
        p = PS1_P(u8, ((StgRec *)h)->f28);
        p[9] = 2;
        p[10] = 0;
        func_8001EAE8(D_801198AC + 0x28);
        q = PS1_P(u8, ((StgRec *)h)->f2C);
        q[9] = 0;
        q[10] = 0;
        ((StgRec *)h)->f06 = ((StgRec *)h)->f06 + 1;
    }
}

void func_80100F84(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0xA) {
        PS1_P(StgRec, arg0->f28)->f0D = 0;
    }
}

void func_80100FA8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 5;
        temp_v1->state = 0;
        PS1_P(StgRec, arg0->f28)->f09 = 4;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80100FDC);

void func_80101048(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 5;
        temp_v1->state = 0;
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
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80101070(s32 arg0, s32 arg1) {
    D_800C356C = -1;
    D_800C356E = 0xB;
    D_800C356F = (s8) arg1;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    if (arg0 != 0) {
        D_800C3560 = 0xA00;
        D_800C3562 = -0x262;
        D_800C3564 = -0x2000;
        D_800C356A = 0x600;
        return;
    }
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101110);

extern u32 D_80119D08[];

void func_80101234(StgRec *arg0) {
    PS1_FN(StgFn, D_80119D08[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101270);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101480);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101524);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801016A4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010179C);

void func_80101864(StgHdlRec *h) {
    StgRec *temp_v0;
    StgRec *arg0 = (StgRec *)h;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f28);
        temp_v0->f09 = 2;
        temp_v0->state = 0;
        temp_v0->f0D = 0;
    }
}

void func_80101890(StgHdlRec *h) {
    StgRec *temp_v0;
    StgRec *arg0 = (StgRec *)h;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, *(u32 *)&arg0->f38.z); /* PS1-layout */
        temp_v0->f09 = 2;
        temp_v0->state = 0;
        temp_v0->f0D = 0;
    }
}

void func_801018BC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->f09 = 3;
        temp_v0->state = 0;
        temp_v0->f0D = 0;
    }
}

void func_801018E8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->f09 = 4;
        temp_v0->state = 0;
        temp_v0->f0D = 0;
    }
}

void func_80017C30(u32);
void func_80101FB4(StgRec *);
void func_80101E2C(s8 arg0);
extern u8 D_80119D50[];

void func_80101914(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f24));
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f28));
        func_80031824(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.z)); /* PS1-layout */
        func_8001EAE8(D_80119D50);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 2;
        func_80101E2C(5);
    }
    if (((StgRec *)h)->f10 == 0x46) {
        func_80017C30(0xE);
    }
    func_80101FB4((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801019B0);

void func_80101BD0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    switch (arg0->f10) {
    case 0x96:
        PS1_P(StgRec, arg0->f24)->f0D = 0;
        return;
    case 0xB4:
        func_8001EAE8(D_80119D28);
        return;
    }
}

void func_80101C24(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f0D = temp_v1->f0D + 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101C54);

void func_800318D8(u8 *rec);
void func_80101E2C(s8 arg0);
extern u8 D_80119D14[];

void func_80101CC8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80031824(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.z)); /* PS1-layout */
        func_800318D8(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.x)); /* PS1-layout */
        func_80031824(PS1_P(u8, ((StgRec *)h)->f24));
        func_8001EAE8(D_80119D14);
        func_8001EAE8(D_80119D14 + 0x14);
        func_80101E2C(1);
    }
}

void func_80101D40(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 7;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f0D = temp_v1->f0D + 1;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
    }
}

extern u8 D_80119D3C[];
void func_80101E2C(s8 arg0);

void func_80101D98(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 i;
    u8 *base;
    u8 *p;

    if (arg0->f10 == 0) {
        i = 0;
        func_8003187C(PS1_P(u8, arg0->f24));
        base = D_80119D3C;
        func_8003187C(PS1_P(u8, arg0->f28));
        p = base + 0x28;
        func_8001EAE8(base);
        func_8001EAE8(base + 0x8C);
        do {
            func_8001EAE8(p);
            i++;
            p += 0x14;
        } while (i < 5);
        func_80101E2C(5);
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
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80101E2C(s8 arg0) {
    D_800C356E = 0xB;
    D_800C356C = -1;
    D_800C356F = arg0;
    D_800C356D = 0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101E90);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80101FB4);

extern u32 D_8011A2E8[];

void func_80102234(StgRec *arg0) {
    PS1_FN(StgFn, D_8011A2E8[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80102270);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80102430);

void func_8001EC0C(void);
void func_8001F070(void);

void func_801024DC(StgRec *h) {
    if (((StgHdlRec *)h)->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)h)->fA4)[1])((StgHdlRec *)h);
    }
    if (D_80098A72 == 0) {
        ((StgHdlRec *)h)->pad0[4] = (u8) (((StgHdlRec *)h)->pad0[4] + 1);
    }
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010255C);

void func_801026E4(StgHdlRec *arg0) {
    func_8001F158();
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80102704);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801027F4);

void func_80032488(void *rec);
void func_80102DD8(void *, void *);
extern u32 D_8011A420[];

void func_801028E8(ObjHdr *h) {
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, D_8011A420[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80102DD8((StgRec *)h, p);
}

void func_8010295C(StgRec *arg0) {
    s8 var_v0;
    u8 *temp_s1;

    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    temp_s1 = arg0->f4E0;
    switch (D_800C4C50) {
    case 0:
        func_800322A8((u8 *)arg0, 8, 0);
        func_80102D90((u8 *)arg0, temp_s1, 3);
        arg0->f09 = 1;
        break;
    case 3:
        func_800322A8((u8 *)arg0, 0xA, 0);
        func_80102D90((u8 *)arg0, temp_s1, 4);
        ((StgMove *)arg0)->pos.x = 0x104;
        ((StgMove *)arg0)->pos.y = 0x14;
        ((StgMove *)arg0)->pos.z = 0xD2;
        arg0->f09 = 3;
        break;
    case 5:
        func_800322A8((u8 *)arg0, 0xB, 0);
        func_80102D90((u8 *)arg0, temp_s1, 7);
        ((StgMove *)arg0)->pos.x = 0x104;
        ((StgMove *)arg0)->pos.y = 0x14;
        ((StgMove *)arg0)->pos.z = 0xD2;
        arg0->f09 = 4;
        break;
    }
    arg0->state = 0;
    arg0->f0D = (s8)(arg0->f0D + 1);
}

extern s32 D_800C4C58;

void func_80102AA8(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        func_80102D90(arg0, temp_s1, 3);
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x1E) {
        func_80102D90(arg0, temp_s1, 0);
    }
}

extern s32 D_800C4C58;

void func_80102B30(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 9, 0);
        func_80102D90(arg0, temp_s1, 1);
        arg0->state = (u8) (arg0->state + 1);
    }
    if (D_800C4C58 == 0x19) {
        func_80102D90(arg0, temp_s1, 2);
    }
    if (D_800C4C58 == 0x91) {
        func_80102D90(arg0, temp_s1, 5);
    }
}

void func_80102BDC(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xA, 0);
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0x1:
        func_80102D90(arg0, p, 4);
        arg0->f0D = 0;
        return;
    case 0x55:
        func_80102D90(arg0, p, 4);
        return;
    case 0x48:
    case 0xAA:
        func_80102D90(arg0, p, 6);
        return;
    }
}

extern u8 D_800C4C51;

void func_80102CB4(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xB, 0);
        func_80102D90(arg0, p, 7);
        arg0->state += 1;
    }
    if (D_800C4C51 == 1) {
        switch (D_800C4C58) {
        case 0x20:
            func_80102D90(arg0, p, 8);
            break;
        case 0x12C:
        case 0x15E:
            func_80102D90(arg0, p, 9);
            break;
        }
    }
}

extern u32 D_8011A520[];
extern u32 D_8011A548[];

void func_80102D90(void *arg0, u8 *arg1, s32 arg2) {
    /* PS1-layout: halfwords at +0x0..+0xA, words at +0xC and +0x10 */
    *(s16 *)(arg1 + 0x4) = 0;
    *(s16 *)(arg1 + 0x0) = 0;
    *(s16 *)(arg1 + 0xA) = 0;
    *(s16 *)(arg1 + 0x6) = 0;
    *(s16 *)(arg1 + 0x8) = -1;
    *(s16 *)(arg1 + 0x2) = -1;
    *(u32 *)(arg1 + 0xC) = D_8011A520[arg2];
    *(u32 *)(arg1 + 0x10) = D_8011A548[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80102DD8);

void func_80032488(void *rec);
void func_80103410(void *, void *);
extern u32 D_8011A570[];

void func_80102F24(ObjHdr *h) {
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, D_8011A570[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80103410((StgRec *)h, p);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80102F98);

extern s32 D_800C4C58;

void func_80103020(StgRec *arg0) {
    u8 *tab = arg0->f4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
    switch (D_800C4C58) {
    case 0x28:
        func_801033C8((u8 *)arg0, tab, 1);
        break;
    case 0x41:
        func_801033C8((u8 *)arg0, tab, 0);
        break;
    }
}

void func_801030BC(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    func_800322A8((u8 *)arg0, 2, 0);
    func_801033C8(arg0, (u8 *)arg0 + 0x4E0, 0xB);
    arg0->f09 = 3;
    arg0->state = 0;
    arg0->f0D = (u8) (arg0->f0D + 1);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80103144);

void func_80103238(StgRec *arg0) {}

void func_80103240(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout: sub-record base at +0x4E0 */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        func_801033C8(arg0, temp_s1, 5);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    switch (D_800C4C58) {
    case 0x64:
        func_801033C8(arg0, temp_s1, 6);
        break;
    case 0x91:
    case 0x50:
        func_801033C8(arg0, temp_s1, 7);
        break;
    case 0xD2:
    case 0x9B:
        func_801033C8(arg0, temp_s1, 0xC);
        break;
    case 0x11D:
    case 0xB4:
        func_801033C8(arg0, temp_s1, 5);
        break;
    case 0x12C:
        func_801033C8(arg0, temp_s1, 8);
        break;
    case 0x140:
        func_801033C8(arg0, temp_s1, 0xD);
        break;
    case 0x16D:
        func_801033C8(arg0, temp_s1, 0xE);
        break;
    case 0x190:
        func_801033C8(arg0, temp_s1, 0xA);
        break;
    }
}

extern u32 D_8011A6E4[];
extern u32 D_8011A720[];

void func_801033C8(void *arg0, u8 *arg1, s32 arg2) {
    /* PS1-layout: halfwords at +0x0..+0xA, words at +0xC and +0x10 */
    *(s16 *)(arg1 + 0x4) = 0;
    *(s16 *)(arg1 + 0x0) = 0;
    *(s16 *)(arg1 + 0xA) = 0;
    *(s16 *)(arg1 + 0x6) = 0;
    *(s16 *)(arg1 + 0x8) = -1;
    *(s16 *)(arg1 + 0x2) = -1;
    *(u32 *)(arg1 + 0xC) = D_8011A6E4[arg2];
    *(u32 *)(arg1 + 0x10) = D_8011A720[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80103410);

void func_80103C10(void *, void *);
extern u32 D_8011A75C[];

void func_8010355C(ObjHdr *h) {
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, D_8011A75C[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80103C10((StgRec *)h, p);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801035D0);

void func_80103724(StgRec *arg0) {
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        func_80103BC8(arg0, temp_s1, 1);
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x1E) {
        func_80103BC8(arg0, temp_s1, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801037AC);


void func_80103858(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xA, 0);
        func_80103BC8(arg0, p, 3);
        arg0->state += 1;
    }
}

void func_801038C0(StgRec *arg0) {
    u8 *tab = arg0->f4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xB, 0);
        arg0->state++;
    }
    if (D_800C4C58 == 7) {
        func_80103BC8((u8 *)arg0, tab, 4);
    }
    if (D_800C4C58 == 0x4B) {
        func_80103BC8((u8 *)arg0, tab, 5);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010395C);

extern u8 D_800C4C51;

void func_80103A1C(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = arg0->f4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xD, 0);
        func_80103BC8(arg0, temp_s1, 8);
        arg0->state = (u8)(arg0->state + 1);
    }
    if (D_800C4C51 == 0) {
        switch (D_800C4C58) {
        case 0x46:
        case 0x14:
            func_80103BC8(arg0, temp_s1, 0xB);
            return;
        case 0x32:
            func_80103BC8(arg0, temp_s1, 8);
            arg0->f0D = 0;
            break;
        case 0x50:
            func_80103BC8(arg0, temp_s1, 9);
            return;
        case 0x10E:
            func_80103BC8(arg0, temp_s1, 9);
            arg0->f0D = 0;
            break;
        case 0x11D:
        case 0x39:
            arg0->f0D = (u8)(arg0->f0D + 1);
            return;
        case 0x172:
        case 0xF0:
            func_80103BC8(arg0, temp_s1, 0xC);
            return;
        case 0x190:
            func_80103BC8(arg0, temp_s1, 0xA);
            arg0->f0D = 0;
            break;
        }
    }
}

void func_80103BC0(StgRec *arg0) {}

extern s32 D_8011A8D0[];
extern s32 D_8011A904[];

void func_80103BC8(void *arg0, u8 *arg1, s32 arg2) {
    s16 *h = (s16 *)arg1;

    h[2] = 0;
    h[0] = 0;
    h[5] = 0;
    h[3] = 0;
    h[4] = -1;
    h[1] = -1;
    *(s32 *)(arg1 + 0xC) = D_8011A8D0[arg2];
    *(s32 *)(arg1 + 0x10) = D_8011A904[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80103C10);

void func_8010444C(void *, void *);
extern u8 D_800C4C4F;
extern u32 D_8011A938[];

void func_80103D5C(ObjHdr *h) {
    u8 *temp_s1;

    temp_s1 = (u8 *)(StgRec *)h + 0x4E0;
    PS1_FN(StgFn, D_8011A938[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    if (D_800C4C4F == 0) {
        func_8010444C((StgRec *)h, temp_s1);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80103DE0);

void func_80103E68(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        func_80104404(arg0, p, 0);
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0xAA:
    case 0x50:
        func_80104404(arg0, p, 1);
        return;
    case 0x96:
    case 0x104:
        func_80104404(arg0, p, 2);
        return;
    }
}

void func_80104404();

void func_80103F3C(StgRec *arg0) {
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        func_80104404(arg0, temp_s1, 3);
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x28) {
        func_80104404(arg0, temp_s1, 2);
    }
}

void func_8002F9C4(u8 *arg0, u8 *arg1);

void func_80103FC4(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    func_800322A8((u8 *)arg0, 3, 0);
    arg0->f09 = 4;
    arg0->state = 0;
    arg0->f0D = (u8) arg0->f0D + 1;
}

void func_8010403C(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        func_80104404(arg0, temp_s1, 4);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    switch (D_800C4C58) {
    case 0x14:
        func_80104404(arg0, temp_s1, 5);
        return;
    case 0xC3:
        func_80104404(arg0, temp_s1, 4);
        return;
    }
}

void func_801040E8(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        func_80104404(arg0, p, 7);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0x19:
    case 0xAA:
        func_80104404(arg0, p, 6);
        return;
    case 0x28:
        func_80104404(arg0, p, 7);
        return;
    }
}

void func_801041A8(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        func_80104404(arg0, temp_s1, 8);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    switch (D_800C4C58) {
    case 0xA:
        func_80104404(arg0, temp_s1, 9);
        return;
    case 0x4B:
        func_80104404(arg0, temp_s1, 0xA);
        return;
    }
}

void func_80104254(StgRec *arg0) {
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        func_80104404(arg0, temp_s1, 9);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    if (D_800C4C58 == 0xDC) {
        func_80104404(arg0, temp_s1, 0xA);
    }
}

void func_801042DC(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0; /* PS1-layout: sub-record base at +0x4E0 */

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        func_80104404(arg0, p, 9);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x127) {
        func_80104404(arg0, p, 0xB);
    }
}

void func_8002F9EC(u8 *, s32);

void func_80104364(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
        arg0->f00 |= 2;
        func_8002F9EC((u8 *)arg0, 0);
        func_800322A8((u8 *)arg0, 0, 0);
        func_80104404(arg0, p, 0);
        arg0->f0D = (u8) (arg0->f0D + 1);
        arg0->state = (u8) (arg0->state + 1);
    }
}

extern s32 D_8011AA90[];
extern s32 D_8011AAC0[];

void func_80104404(void *arg0, u8 *arg1, s32 arg2) {
    s16 *h = (s16 *)arg1;

    h[2] = 0;
    h[0] = 0;
    h[5] = 0;
    h[3] = 0;
    h[4] = -1;
    h[1] = -1;
    *(s32 *)(arg1 + 0xC) = D_8011AA90[arg2];
    *(s32 *)(arg1 + 0x10) = D_8011AAC0[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010444C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80104598);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801045F8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801048FC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80105118);

void func_8003187C(u8 *arg0);

void func_801053B0(void *arg0) {
    /* PS1-layout: the word at +0x450 of the record is an address (PS1_P) */
    func_8003187C(arg0);
    func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x450)));
}

void func_801053E4(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80105404);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010552C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80105790);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801058E4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80105DC8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80105DF4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801060E0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801060F8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106228);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106278);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106550);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106838);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801068C8);

void func_80106958(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 5;
        temp_v0->f2 = 0x80;
        temp_v0->f3 = 0x42;
        temp_v0->f0C = 1;
        temp_v0->f0D = 2;
        temp_v0->f38 = *(StgPos *)((u8 *)arg0 + 0x1C0); /* PS1-layout */
    }
    *(s8 *)((u8 *)arg0 + 0x11B) = -1; /* PS1-layout: byte in pad115 */
    *(u8 *)&arg0->f0D += 1;
}

void func_801069E4(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 5;
        temp_v0->f2 = 0x80;
        temp_v0->f3 = 0x42;
        temp_v0->f0C = 1;
        temp_v0->f0D = 2;
        temp_v0->f38 = *(StgPos *)((u8 *)arg0 + 0x1B8); /* PS1-layout */
    }
    *(s8 *)((u8 *)arg0 + 0x117) = -1; /* PS1-layout: byte in pad115 */
    *(u8 *)&arg0->f0D += 1;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106A70);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106B08);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106C90);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106E4C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80106F6C);

void func_801070B0(void *arg0) {
    func_801053B0(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801070D0);

void func_80107130(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout: f15C and f15E as one word */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f0D = 0;
    arg0->f09 = 1;
    arg0->state = 0;
}

void func_801071A0(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.x = arg0->pos.x + 2;
        arg0->pos.y = arg0->pos.y - 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801071D0);

void func_80107298(void) {}

extern u32 D_8011B170[];

void func_801072A0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B170[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801072DC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010749C);

void func_80107658(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8011B1A0[];

void func_80107678(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B1A0[arg0->state])(arg0);
}

extern u8 D_8011B1B0[][16];
s32 func_80109B68(s32);
void func_801076B4(StgRec *arg0) {
    u8 *row = D_8011B1B0[arg0->f0E & 3];

    arg0->fAC = func_80109B68(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80109AC8(s32);

void func_80107724(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80109AC8(arg0->f02);
        arg0->state++;
    }
}

void func_80107798(StgRec *arg0) {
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

void func_80107800(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8011B1F0[];

void func_8010781C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B1F0[arg0->state])(arg0);
}

s16 func_80109BB8(StgRec *, s32);

void func_80107858(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80109BB8(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8011B25C[][16];
extern u8 D_8011B21C[];
s32 func_80109B78(u8);
extern u8 D_8011B27C[];
void func_801078B0(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8011B25C[0];
    u8 *idx = D_8011B21C + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80109B78(arg0->f02);
        arg0->f44 = func_80109BB8(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80109B68(arg0->f02);
        row = D_8011B25C[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80109B78(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8011B27C;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_80109C08(StgRec *, s32, s32);
void func_80107A14(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80109C08(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80107AF8(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80107B20(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80107B9C(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80109AC8(s32);

void func_80107C18(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80109AC8(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80109B78(u8);
void func_80107C7C(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80109B68(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80109B78(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80107D64(StgRec *arg0) {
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

u8 func_80109C08(StgRec *, s32, s32);
s32 func_80109B78(u8);
void func_80107E20(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80109C08(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80109B78(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80109B78(u8);

void func_80107EC4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80109B78(arg0->f02);
    }
}

extern u32 D_8011B28C[];

void func_80107F08(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B28C[arg0->state])(arg0);
}

void func_80107F44(StgRec *arg0) {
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

extern u8 D_8011B2B8[][16];
extern u8 D_8011B2A8[];
void func_80107F78(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8011B2B8[0];
    u8 sel = D_8011B2A8[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80109BB8(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80109BB8(arg0, 1);
            arg0->fAC = func_80109B78(arg0->f02);
        }
        row = D_8011B2B8[0];
        break;
    case 1:
        arg0->fAC = func_80109B68(arg0->f02);
        row = D_8011B2B8[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80109B78(arg0->f02);
        row = D_8011B2B8[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801080E4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801082B8);

void func_801083E8(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80108410(StgRec *arg0) {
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

u8 func_80109C08(StgRec *, s32, s32);
void func_801084B8(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80109C08(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80109B78(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8011B2E8[];

void func_80108544(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B2E8[arg0->state])(arg0);
}

void func_80108580(StgRec *arg0) {
    arg0->f44 = func_80109BB8(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801085DC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80108804);

void func_801089A4(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801089CC(StgRec *arg0) {
    if (func_80109C08(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80109B68(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80108A74(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80108AD8(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80109B78(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8011B354[];

void func_80108B28(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B354[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80108B64(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80109B68(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80108C50(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80109AC8(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80109B68(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_80108D24(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80109B68(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80108DC8);

u8 func_80108DC8(StgRec *);
void func_80108E4C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80108DC8(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8011B364[];

void func_80108F10(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B364[arg0->sub.cnt])(arg0);
}

void func_80108F4C(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80109B68(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80109038(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80109AC8(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80109B68(arg0->f02);
    }
}

void func_8010910C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80108DC8(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8011B370[];

void func_801091D0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B370[arg0->sub.cnt])(arg0);
}

void func_8010920C(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80109C08(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80109B68(arg0->f02);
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

void func_80109360(StgRec *arg0) {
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

s32 func_80109B68(s32);

void func_801093B0(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8011B388[];

void func_80109414(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B388[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80109450);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_801095B0(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80109638(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80109B68(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_801096F0(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80109748(StgRec *arg0) {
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

extern u32 D_8011B39C[];

void func_8010981C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B39C[arg0->sub.cnt])(arg0);
}

void func_80109858(StgRec *arg0) {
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

void func_80109940(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_801099C0(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80109A60(StgRec *arg0) {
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

s32 func_80109AC8(s32 arg0) {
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

s32 func_80109B68(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80109B78(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8011B0F4[];

s16 func_80109BB8(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8011B0F4[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80109C08);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80109CB0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80109DF4);

void func_80109FA0(StgRec89 *arg0, s32 arg1) {
    arg0->f89 = arg1 & 0x3F;
}

extern u32 D_8011B3A8[];
void func_80109FAC(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011B3A8[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80109FE8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A110);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A2D4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A490);

typedef void StgSubFn(StgRec *, s32);
typedef void StgSubFn2(s32, s32);
extern u32 D_8011B3B8[];
extern u32 D_8011B3CC[];

void func_8010A558(StgRec *arg0, s32 arg1, s32 arg2) {
    s32 temp_a2;
    s32 temp_s0;
    u8 *temp_s2;
    u8 *temp_v1;

    temp_s0 = arg1 & 0xFF;
    temp_v1 = (u8 *)arg0 + ((temp_s0 << 7) + 0x14);
    temp_a2 = (arg2 & 0xFF) * 0x10;
    temp_s2 = temp_v1 + temp_a2;
    PS1_FN(StgSubFn, D_8011B3B8[(s8)arg0->f00])(arg0, (s32)PS1_A(temp_s2));
    if ((arg0->f01 >> temp_s0) & 1) {
        PS1_FN(StgSubFn2, D_8011B3CC[(s8)arg0->f0B])((s32)PS1_A(temp_s2), arg0->f10);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A604);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A70C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A834);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010A95C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010AA4C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010AB6C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010AC10);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010ACE0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010ADC4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010AE94);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010AF98);

void func_80032488(void *);
extern u32 D_8011B3EC[];

void func_8010B0B8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011B3EC[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010B118);

void func_8010B288(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
}

void func_8010B2D4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->f0D = 0;
        arg0->state += 1;
    }
}

extern u32 D_800C4C6C[];

void func_8010B320(StgRec *arg0) {
    StgMove *src;

    arg0->f0D = 0;
    src = PS1_P(StgMove, D_800C4C6C[0]);
    ((StgMove *)arg0)->pos = src->pos;
    *(u16 *)((u8 *)arg0 + 0x16) += 0x39A;
    ((StgMove *)arg0)->fix = src->fix;
    ((StgMove *)arg0)->fix.y += 0x39A;
}

extern u32 D_8011B3FC[];

void func_8010B394(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011B3FC[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
    }
}

void func_8010B3F4(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    func_800322A8((u8 *)arg0, 1, 0);
    arg0->f09 = 1;
    arg0->state = 0;
    arg0->f0D = (u8) (arg0->f0D + 1);
}

void func_8010B470(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010B4BC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010B6D8);

void func_8010B8D4(StgRec *arg0, s16 arg1) {
    s32 n;
    u8 *p;

    /* PS1-layout: halfword at +0x186 of each 8-byte entry (three, from +0), halfword at +0x19E */
    n = 0;
    if (arg0->f03 == 0) {
        arg0->f15E = arg1;
        return;
    }
    arg0->f15E = 0;
    p = (u8 *)arg0;
    do {
        *(s16 *)(p + 0x186) = arg1;
        n += 1;
        p += 8;
    } while (n < 3);
    *(s16 *)((u8 *)arg0 + 0x19E) = 0;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010B914);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010BAFC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010BBA0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010BE88);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010BED8);


void func_8010BE88();
void func_80036470(u8 *);

s32 func_8003648C(void *arg0, u8 *arg1);
s32 func_800364B0(u8 *arg0, u8 *arg1, s32 arg2);

void func_8010C060(StgRec *arg0, u8 *arg1) {
    u16 temp_v0;
    u16 temp_v1;
    u8 *temp_a0;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    func_8010BE88();
    if (arg0->state == 0) {
        u16 temp_a1 = (u16)arg0->f56;
        *(u16 *)(arg1 + 0x18) = 0;
        *(s16 *)(arg1 + 0x1A) = (s16)((temp_a1 + 0x800) & 0xFFF);
        arg0->state = (u8)(arg0->state + 1);
    }
    temp_v1 = *(u16 *)(arg1 + 0x14);
    if (!(temp_v1 & 0x800)) {
        if (temp_v1 & 8) {
            func_80036470(arg1 + 0x3C);
            temp_v0 = *(u16 *)(arg1 + 0x24) - 1;
            *(u16 *)(arg1 + 0x24) = temp_v0;
            if ((s32)((u32)temp_v0 << 16) <= 0) {
                *(u16 *)(arg1 + 0x18) = 0;
                *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) & 0xFFF7);
            }
        } else {
            temp_a0 = arg1 + 0x3C;
            if (arg0->f03 == 0) {
                if (func_800364B0(temp_a0, (u8 *)arg0, *(s16 *)(arg1 + 0x1A)) != 0) {
                    *(u16 *)(arg1 + 0x18) = 0;
                    if ((s32)((u32)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(pl + 0x14), *(s16 *)(arg1 + 0x1A), 0x800) << 16) > 0) {
                        *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) | 0x15);
                        return;
                    }
                    *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) | 0x25);
                }
            } else if (func_8003648C(temp_a0, (u8 *)arg0) != 0) {
                if (!(*(u16 *)(arg1 + 0x18) & 0xF) && !(*(u16 *)(arg1 + 0x16) & 3)) {
                    *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) | 5);
                }
                *(u16 *)(arg1 + 0x18) = (u16)(*(u16 *)(arg1 + 0x18) + 1);
            }
        }
    }
}

s32 func_8003648C(void *arg0, u8 *arg1);
s32 func_800364B0(u8 *arg0, u8 *arg1, s32 arg2);
void func_8010BE88();
void func_8010C264(u8 *arg0, u8 *arg1);
void func_8010C3B0(u8 *arg0, u8 *arg1);

void func_8010C1EC(u8 *arg0, u8 *arg1) {
    func_8010BE88();
    if (arg0[3] == 0) {
        func_800364B0(arg1 + 0x3C, arg0, *(s16 *)(arg1 + 0x1A));
        func_8010C3B0(arg0, arg1);
        return;
    }
    func_8003648C(arg1 + 0x3C, arg0);
    func_8010C264(arg0, arg1);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010C264);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010C3B0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010C69C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010C8C0);

void func_8010CC38(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8011B42C[];

void func_8010CC58(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B42C[arg0->f08])(arg0);
}

void func_8010CD90(StgRec *);
extern s32 D_80120350[4];

void func_8010CC94(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->sub.flags = 0;
    *(u32 *)&arg0->sub.f4 = 0; /* PS1-layout */
    *(StgPos32 *)D_80120350 = ((StgMove *)arg0)->fix;
    arg0->f354 = ((StgMove *)arg0)->pos;
    func_8002FFC4((s16 *)((u8 *)arg0 + 0x354), D_80120350, arg0->f56, 0x100, 0, 0);
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)&arg0->f44 = 0; /* PS1-layout */
    *(u32 *)&arg0->f48 = 0; /* PS1-layout */
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f78 = 0;
    arg0->f10 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)&arg0->state = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    func_8010CD90(arg0);
}

extern u32 D_8011B438[];

void func_8010CD90(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = *(u8 *)&arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    *(u16 *)&arg0->sub.f2 = rand();
    PS1_FN(StgFn, D_8011B438[arg0->f09])(arg0);
    if (arg0->sub.flags & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        arg0->sub.flags &= 0xFFFE;
    }
    temp_a1 = *(u8 *)&arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
        return;
    }
    func_80032488(arg0);
}

void func_8010CEA0(u8 *arg0) {
    func_80031824(arg0);
}

void func_8010CEC0(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

extern u32 D_8011B43C[];
void func_80032304(u8 *arg0, s32 arg1, s32 arg2);
void func_80032538(void *rec);
void func_8003346C(u8 *arg0);
s32 func_80048E6C(u8 *arg0);
s32 func_8004B414(u8 *rec);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_8010CEE0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *temp_s1;
    s16 temp_s2;
    s32 temp_v0;
    u16 var_v1;
    u8 temp_a1;
    u8 temp_a1_2;
    u16 *scr;
    s32 temp_a3;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f31E = rand();
    temp_s1 = (u8 *)arg0 + 0x308; /* PS1-layout */
    PS1_FN(StgFn2, D_8011B43C[arg0->f08])(arg0, (s32 *)temp_s1);
    if ((arg0->f31C & 0x80) || ((temp_a1 = arg0->fAC) == 1)) {
        temp_a1_2 = arg0->fAC;
        if (arg0->fAD != temp_a1_2) {
            func_800322A8((u8 *)arg0, temp_a1_2, 0);
        } else {
            func_80032488(arg0);
        }
    } else {
        scr = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
        if (arg0->fAD != temp_a1) {
            func_80032304((u8 *)arg0, temp_a1, 0);
        } else {
            func_80032538(arg0);
        }
        scr[0] = *(u16 *)&arg0->f54;
        var_v1 = 0;
        if (arg0->f54 == 0) {
            var_v1 = *(u16 *)&arg0->f58;
        }
        scr[2] = var_v1;
        func_8003346C((u8 *)arg0);
    }
    temp_s2 = func_80048E6C((u8 *)arg0);
    *(s32 *)(temp_s1 + 0x30) = 0;
    temp_v0 = func_8004B414((u8 *)arg0);
    *(s32 *)(temp_s1 + 0x2C) = temp_v0;
    if (!(temp_v0 & 0x1000) && arg0->pos.y == temp_s2) {
        *(s32 *)(temp_s1 + 0x30) = 1;
    }
    *(s32 *)(temp_s1 + 0x34) = (s32) (~temp_s2 != 0);
    temp_a3 = *(u16 *)(temp_s1 + 0x14) & 0x80;
    func_800341BC((u8 *)arg0 + 0x180, 0xC0, 0, 0x8000, arg0->f01, temp_s1 + 0x38, *(u16 *)(temp_s1 + 0x1E) | 0x05880000, 0x800000, temp_a3); /* PS1-layout: vector array at +0x180 */
    *(s32 *)(temp_s1 + 0x38) = 0;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010D118);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010D288);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010D494);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010D558);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010D6AC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010D8D0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010DA20);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010DB7C);

void func_8010DC28(StgRec *arg0, u8 *arg1) {
    s16 temp_v0;
    s32 temp_s2;
    u8 *pl = D_800B51B0;

    if (arg0->state == 0) {
        *(s16 *)(arg1 + 0x18) = (s16)((*(s16 *)(arg1 + 0x16) % 40) + 0x5A);
        arg0->state = (u8)(arg0->state + 1);
    }
    temp_s2 = func_8003648C(arg1 + 0x40, (u8 *)arg0);
    func_8002FEA4((u8 *)arg0, 0x300, 0, 0);
    temp_v0 = *(s16 *)(arg1 + 0x26);
    if (temp_v0 >= 0) {
        *(s16 *)(arg1 + 0x26) = (s16)(temp_v0 - 0x30);
    }
    if (temp_s2 != 0) {
        *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) | 0x20);
    } else {
        *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) & 0xFFDF);
        if ((arg0->f0C == 2) && (*(s16 *)(arg1 + 0x18) < 0) && ((s8)arg0->f0F == 0)) {
            if ((s32)((u32)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(pl + 0x14), arg0->f56, 0x800) << 16) > 0) {
                *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) | 0x11);
            } else {
                *(u16 *)(arg1 + 0x14) = (u16)(*(u16 *)(arg1 + 0x14) | 9);
            }
        }
    }
    if ((arg0->f0C == 1) && (*(s16 *)(arg1 + 0x26) < 0)) {
        *(u16 *)(arg1 + 0x14) = (u16)((*(u16 *)(arg1 + 0x14) & 0xFFDF) | 9);
    }
    *(s16 *)(arg1 + 0x18) = (s16)((u16)*(s16 *)(arg1 + 0x18) - 1);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010DDD8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010DEF4);

void func_8010E34C(StgRec *arg0, s32 *arg1) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010E36C);

void func_8010E574(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f0D = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f09 = (u8) (arg0->f09 + 1);
}

extern u8 D_800C4C48[];

void func_8010E5F0(StgRec *arg0) {
    u8 *scene = D_800C4C48;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        if (D_800C4C50 == 2) {
            arg0->f0D = (u8) (arg0->f0D + 1);
        } else {
            arg0->f0D = 0;
        }
        arg0->state = (u8) (arg0->state + 1);
    }
    if (scene[8] == 2 && *(s32 *)&scene[0x10] == 0xDE) {
        arg0->f0D = 0;
    }
}

extern s32 D_800C4C58;

void func_8010E698(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
    if (D_800C4C50 == 2) {
        if (D_800C4C58 == 0x64) {
            *(u8 *)&arg0->f0D = *(u8 *)&arg0->f0D + 1;
        } else if (D_800C4C58 == 0x17C) {
            arg0->f0D = 0;
        }
    }
}

void func_8010E72C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
    if (D_800C4C50 == 2) {
        if (D_800C4C58 == 0x64) {
            arg0->f0D++;
        } else if (D_800C4C58 == 0x118) {
            arg0->f0D = 0;
        }
    }
}

void func_8010E7C0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
    if (D_800C4C50 == 2) {
        if (D_800C4C58 == 0x1E) {
            arg0->f0D++;
        } else if (D_800C4C58 == 0x8C) {
            arg0->f0D = 0;
        }
    }
}

void func_8010E854(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
}

extern u32 D_8011B610[];

void func_8010E8A0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B610[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010E8DC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010EC84);

void func_8010F0FC(void) {}

void func_8010F104(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

void func_8010F128(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_8010F158(void) {}

void func_8010F160(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

void func_8010F1B4(void *arg0) {
    func_8010F34C(arg0);
}

void func_8010F1D4(void *arg0) {
    func_8010F34C(arg0);
}

extern u8 D_8011B4DB[];
extern u8 D_8011B4DD[];
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

void func_8010F1F4(StgRec *arg0) {
    func_800341BC((u8 *)arg0 + 0x14, D_8011B4DB[arg0->f03 * 0x2C], 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xC4,
                  D_8011B4DD[arg0->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    arg0->fC4 = 0;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010F29C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010F34C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010F3B8);

extern u32 D_8011B634[];
void func_8010F498(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8011B634[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010F534);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010F6F8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010F960);

void func_8010F9CC(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8010FA0C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_8011B658[];

void func_8010FA3C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B658[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010FA78);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010FB6C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8010FC18);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80110058);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011010C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801101EC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801102A4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80110540);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011083C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80110964);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80110B5C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80110DD0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80110EDC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80111170);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801112BC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80111558);

void func_8011164C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801116A4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_8011B76C[];

void func_801116E0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B76C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011171C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011180C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80111884);

extern u32 D_8011BB84[];

/* ObjCallR handler (objhdr.h): no result. */
void func_80111934(ObjHdr *h) {
    /* PS1-layout: the second argument is the record's bytes from +0xCC on */
    PS1_FN(StgFn2, D_8011BB84[((StgRec *)h)->f03])((StgRec *)h, (s32 *)((u8 *)(StgRec *)h + 0xCC));
}

extern u32 D_8011BB98[];
extern s32 D_80100284[4];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

void func_80111970(StgRec *arg0, s32 *arg1) {
    StgPos32 sp10;

    sp10 = *(StgPos32 *)D_80100284;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn2, D_8011BB98[arg0->f08])(arg0, arg1);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout: rotation at +0x54, matrix at +0x8C */
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)&sp10); /* PS1-layout: matrix at +0x8C */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80111A9C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80111BB4);

void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_8011250C(StgRec *, s32 *);
extern u32 D_8011BBA0[];

void func_80111D44(StgRec *arg0, s32 *arg1) {
    StgPos32 sp10;

    sp10 = *(StgPos32 *)D_80100284;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn2, D_8011BBA0[arg0->f08])(arg0, (s32 *)((u8 *)arg0 + 0xCC)); /* PS1-layout: sub-record at +0xCC */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout: rotation at +0x54, matrix at +0x8C */
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)&sp10); /* PS1-layout: matrix at +0x8C */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    func_80051B68((u8 *)arg0, 1, -1, 0);
    func_8011250C(arg0, (s32 *)((u8 *)arg0 + 0xCC)); /* PS1-layout: sub-record at +0xCC */
    *(u32 *)&arg0->fBC = 0; /* PS1-layout */
    arg0->fC4 = 0;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80111E90);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80112004);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801123C0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011250C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80112608);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801127A0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011285C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80112B00);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80112C18);

void func_80113120();
void func_801131F0(StgRec *);
extern u32 D_8011BC58[];

/* ObjCallR handler (objhdr.h): no result. */
void func_80112CA8(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        func_80113120();
    }
    PS1_FN(StgFn, D_8011BC58[((StgRec *)h)->f08])((StgRec *)h);
    func_801131F0((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80112D10);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80112F18);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113120);

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
extern u32 D_80098928;

void func_801131F0(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, 0x64, 0, 0x8000, arg0->f01, (u8 *)&arg0->fC4,
                  PS1_P(StgRec, PS1_P(u32, D_80098928)[arg0->f02])->f09 | 0x04000000, 0, 0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011325C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113324);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113410);

void func_8011349C(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_80113410(arg0);
}

void func_801134D0(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_8011BC60[];

void func_801134F0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BC60[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011352C);

/* An object-loop handler (D_80119260[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80113674(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_801134F0((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_8011352C((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801136D4);

extern u32 D_8011BC6C[];
extern u32 D_8011BC74[];

void func_801137DC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 fn;

    if (arg0->f0D == 0) {
        fn = D_8011BC74[arg0->f03];
    } else {
        fn = D_8011BC6C[arg0->f08];
    }
    PS1_FN(StgFn, fn)(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113848);

extern s32 D_8011BC7C[];

void func_8011396C(StgRec *arg0) {
    u8 temp_v0;

    switch (arg0->f03) {
    case 0:
        if (arg0->f0B < 0x3F) {
            if (arg0->f0B < 0x21) {
                *(s32 *)&arg0->pos.z -= D_8011BC7C[(s8)arg0->f0E] * 4; /* PS1-layout */
            }
        } else {
            *(s32 *)&arg0->pos.z += D_8011BC7C[(s8)arg0->f0E] * 8; /* PS1-layout */
        }
        break;
    case 1:
        if (arg0->f0B >= 0xE1) {
            *(s32 *)&arg0->pos.z += D_8011BC7C[(s8)arg0->f0E] * 8; /* PS1-layout */
        }
        break;
    }
    temp_v0 = arg0->f0B - 1;
    arg0->f0B = temp_v0;
    if (!(temp_v0 & 0xFF)) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

void func_80113A40(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

extern u32 D_8011BC9C[];
extern u32 D_8011BCAC[];

void func_80113A60(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 fn;

    if (arg0->f0D == 0) {
        fn = D_8011BC9C[arg0->f03];
    } else {
        fn = D_8011BCAC[arg0->f03];
    }
    PS1_FN(StgFn, fn)(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113ACC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113BC4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113D00);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113E24);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80113F64);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011408C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011413C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114268);

extern u32 D_8011BCBC[];

void func_80114324(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BCBC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114360);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801145F0);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114654);

void func_80114738(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011478C);

extern u32 D_8011BD50[];

void func_801147FC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BD50[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114838);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114A14);

void func_80114B24(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114B44);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114C94);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114DAC);

void func_80114E3C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114E5C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114F1C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114F54);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80114FB4);

void func_80115048(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115068);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115270);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115478);

extern u32 D_8011BE54[];

void func_801154F4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BE54[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115530);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115570);

void func_80115760(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115780);

extern u32 D_8011BE60[];

void func_801159EC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BE60[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115A28);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115BCC);

extern u32 D_8011BE6C[];

void func_80115E60(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BE6C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80115E9C);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011602C);

extern u32 D_8011BE94[];

void func_80116134(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BE94[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116170);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116228);

extern u32 D_8011C164[];

void func_80116304(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C164[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116340);

s32 func_80116638(void);
void func_80116444(StgRec *);
void func_801163DC(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80116638()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80116444(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116444);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116638);

extern u32 D_8011C16C[];

void func_801166EC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C16C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116728);

extern u32 D_8011C178[];

void func_80116A2C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C178[arg0->f09])(arg0);
}

void func_80116A68(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80116A88);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801170A8);

s32 func_80117B14(StgRec *, s32);
void func_80117DD8(StgRec *);
extern u8 D_800B526D[];

void func_80117220(StgRec *arg0) {
    s32 temp_v1_2;
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v1_2 = arg0->f1C;
        if ((u32) temp_v1_2 < 0x168U) {
            arg0->f1C = temp_v1_2 + 1;
        } else {
            func_80053A08(4, 3);
            arg0->f1C = 0;
            arg0->state += 1;
        }
        break;
    case 1:
        if (func_80117B14(arg0, 1) != 0) {
            D_800B526D[0] |= 0x40;
            arg0->f1C = 0;
            arg0->f09 = 3;
            arg0->state = 0;
            arg0->f0C = (u8) arg0->f0C + 1;
        }
        break;
    }
    if ((u8) arg0->state < 2U) {
        func_80117DD8(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117300);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011754C);

void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(s16, s32, s32);
void func_8001D854(u8);
void func_800423A0(u8 *);
void func_80053AA4();
extern s8 D_800B5325;
extern s8 D_800B55F9;
extern s8 D_800C1B11;

void func_80117830(StgRec *h) {
    switch (h->state) {
    case 0:
        func_800423A0(D_800B51B0);
        D_800B55F9 = 1;
        D_800B5325 = 0;
        func_8001D854(0x10);
        if (D_80098A58 & 0x8000000) {
            func_80053AA4(0);
            Cd_enqueue_2(0, 1, 0);
        }
        func_80053A08(0, 0x12);
        h->state = h->state + 1;
        break;
    case 1:
        if ((D_80098A58 & 0x8000000) == 0) {
            func_8001A008(0x101, 0, 0);
            D_800C1B10 = 10;
            D_800C1B11 = 0;
            h->f08 = 2;
            h->f09 = 0;
            h->state = 0;
        }
        break;
    }
}

u8 *func_80031518(void);
extern u32 D_80120364;

void func_80117938(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x12;
        if (arg0->f03 == 0) {
            ((StgMove *)temp_v0)->pos.x = 0x3200;
            temp_v0[3] = 1;
            ((StgMove *)temp_v0)->pos.z = 0x400;
            ((StgMove *)temp_v0)->rot.y = 0x400;
        } else {
            temp_v0[3] = 2;
            ((StgMove *)temp_v0)->pos.x = 0xA00;
            ((StgMove *)temp_v0)->pos.z = -0x2000;
            ((StgMove *)temp_v0)->rot.y = 0x600;
            temp_v0[6] |= 0x20;
        }
        ((StgMove *)temp_v0)->pos.y = -1;
        ((StgMove *)temp_v0)->rot.z = 0;
        ((StgMove *)temp_v0)->rot.x = 0;
        *(u16 *)(temp_v0 + 0x44) = 0; /* PS1-layout: ang.x low half */
        *(u16 *)(temp_v0 + 0x46) = 0; /* PS1-layout: ang.x high half */
        *(u16 *)(temp_v0 + 0x48) = 0; /* PS1-layout: ang.y low half */
        ((StgMove *)temp_v0)->fix.x = (s32)((u32)((StgMove *)temp_v0)->pos.x << 0x10);
        ((StgMove *)temp_v0)->fix.y = (s32)((u32)((StgMove *)temp_v0)->pos.y << 0x10);
        ((StgMove *)temp_v0)->fix.z = (s32)((u32)((StgMove *)temp_v0)->pos.z << 0x10);
        ((StgMove *)temp_v0)->pos2 = ((StgMove *)temp_v0)->pos;
        ((StgMove *)temp_v0)->fix2 = ((StgMove *)temp_v0)->fix;
        ((StgMove *)temp_v0)->rot2 = ((StgMove *)temp_v0)->rot;
        D_80120364 = PS1_A(temp_v0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117A74);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117B14);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117C50);

extern s16 D_800C1B6C;

void func_80117DD8(StgRec *arg0) {
    if (D_800C1B6C == 0) {
        arg0->f09 = 5;
        arg0->state = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117DFC);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117E2C);

extern u32 D_8011C404[];

void func_80117ED0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C404[arg0->f08])(arg0);
}

void func_80117F0C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f08 = (u8) (arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80117F30);

void func_801183FC(void) {}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118404);

void func_80118448(void) {}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118450);

extern u32 D_8011C40C[];

void func_8011847C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C40C[arg0->f09])(arg0);
}

void func_801184B8(void) {}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801184C0);

void func_80118504(void) {}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_8011850C);

extern u32 D_8011C41C[];

void func_8011853C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C41C[arg0->f09])(arg0);
}

void func_80118578(void) {}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118580);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118594);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801185D4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801186E8);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118730);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118758);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801187D4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118824);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118854);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_801188B4);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118978);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118A74);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118B38);

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118C34);

void func_80118D00(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text", func_80118D40);
