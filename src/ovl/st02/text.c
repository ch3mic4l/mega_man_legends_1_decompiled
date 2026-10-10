#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "memmap.h"
#include "stgmove.h"
#include "actoranim.h"

void func_80105250(StgRec *);
void func_80104F9C(StgRec *);

void func_80104F1C(StgRec *);

void func_801048C0(StgRec *);

void func_80104264(StgRec *);
void func_801042A0(StgRec *);

void func_80104184(StgRec *);

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_801067A4[];
extern u8 D_80106844[];
extern u8 D_80106864[];
extern u8 D_80106868[];
extern u8 D_8010688C[];
extern u8 D_801068A8[];
void func_80100048(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801067A4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80106844);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80106864);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80106868);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010688C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801068A8);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801000B0);

void func_8001DA8C(u32 arg0);
extern u8 D_800989FC;

void func_80100204(void) {
    u8 *p;

    func_8001DA8C(0x600);
    p = &D_800989FC;
    *p += 1;
}

s32 func_8001DA58(u32 arg0);
void func_8001DDE4(s32 arg0);
void func_80100204(void);
extern u8 D_80106C28[];

void func_80100238(void) {
    u8 *p;
    u16 v;

    if (D_800989FC == 0) {
        func_80100204();
    }
    p = D_80106C28;
    v = *(u16 *)p;
    if (v != 0xFFFF) {
        do {
            if (func_8001DA58(v) != 0) {
                func_8001DDE4(p[2]);
                return;
            }
            p += 4;
            v = *(u16 *)p;
        } while (v != 0xFFFF);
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

void func_801002C8(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 2;
    D_800C356F = arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010032C);

extern u32 D_8010A5D4;
extern s8 D_800BBB00;
extern s8 D_800BBAC8;
extern s8 D_800BBA90;
extern s8 D_8010A5E4;
extern s8 D_8010A5E8;
extern s8 D_8010A5EC;
extern s8 D_8010A5F0;
extern s8 D_8010A5F4;

void func_80100450(StgHdlRec *h) {
    StgRec *temp_a1;

    if (((StgRec *)h)->f10 == 0) {
        D_800BBB00 = 3;
        D_8010A5F0 = 0x60;
        D_8010A5EC = 0x60;
        D_8010A5E8 = 0x60;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_8010A5E4 = 1;
        D_8010A5F4 = 1;
    }
    if (((StgRec *)h)->f10 == 0xBF) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f30);
        temp_a1->f24 = 0x06500000;
        temp_a1->f1C = 0;
        temp_a1->f20 = 0;
        temp_a1->f09 = 2;
        temp_a1->state = 0;
        temp_a1->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 0x15D) {
        PS1_P(StgRec, D_8010A5D4)->f0D = 0;
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f30);
        D_8010A5E4 = 0;
        temp_a1->f15E = 0x1884;
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100524);

void func_8010068C(void) {}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100694);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100728);

void func_80100828(void) {}

void func_80100830(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f24 = 0xF7000000;
        temp_v1->f20 = 0xFE8D0000;
        temp_v1->f24 = 0xFFA80000;
        temp_v1->f09 = 0;
        temp_v1->state = 0;
    }
}

void func_8010086C(void) {}

void func_80100874(StgHdlRec *h) {
    StgRec *var_a1;

    var_a1 = PS1_P(StgRec, ((StgRec *)h)->f24);
    if (((StgRec *)h)->f10 == 0) {
        var_a1->f1C = 0xF6C10000;
        var_a1->f20 = 0xFF9F0000;
        var_a1->f24 = 0xFEA00000;
        var_a1->f09 = 1;
        var_a1->state = 0;
        var_a1->f56 = 0;
        var_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        var_a1->f09 = 3;
        var_a1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x6C) {
        var_a1->f09 = 2;
        var_a1->state = 0;
    }
}

void func_801008D8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a1;

    temp_a1 = PS1_P(StgRec, arg0->f24);
    if (arg0->f10 == 0x32) {
        temp_a1->f09 = 3;
        temp_a1->state = 0;
    }
    temp_a1 = PS1_P(StgRec, arg0->f28);
    if (arg0->f10 == 0) {
        temp_a1->f09 = 0;
        temp_a1->state = 0;
    }
}

void func_80100914(StgHdlRec *h) {
    StgRec *temp_a1;

    temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
    if (((StgRec *)h)->f10 == 0x1E) {
        temp_a1->f09 = 3;
        temp_a1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xB4) {
        temp_a1->f09 = 4;
        temp_a1->state = 0;
    }
}

void func_80100950(StgRec *arg0) {
    StgRec *temp;

    temp = PS1_P(StgRec, arg0->f24);
    if (arg0->f10 == 0) {
        temp->f09 = 4;
        temp->state = 0;
    }
}

extern s16 D_800BBAB0;

void func_80100970(StgHdlRec *h) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (((StgRec *)h)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f09 = 5;
        temp_v1->state = 0;
        temp_v1->f0D = 1;
        temp_v1_2 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1_2->f09 = 3;
        temp_v1_2->state = 0;
        D_800BBAB0 = 0;
    }
    if (((StgRec *)h)->f10 == 0x4F) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f0D = 0;
    }
}

extern s16 D_800BBAB0;

void func_801009D4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800BBAB0 = -0x50;
    }
}

void func_801009F4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f28);
        temp->f09 = 5;
        temp->state = 0;
        D_800BBAB0 = 0x50;
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100A28);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100B6C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100C90);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100D78);

void func_80100E74(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f24);
        temp->f56 = 0x400;
        temp->f09 = 6;
        temp->state = 0;
    }
}

extern s8 D_800BBA90;
extern s8 D_800BBAC8;
extern s8 D_800BBB00;
extern s8 D_800BBB38;
extern s8 D_800BBC18;

void func_80100EA4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800BBC18 = 0;
        D_800BBB00 = 0;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBB38 = 3;
    }
}

void func_80105724(u32, s32, s32, s32, s32);

void func_80100EE4(StgHdlRec *h) {
    StgRec *rec;

    if (((StgRec *)h)->f10 == 0) {
        *PS1_P(u8, ((StgRec *)h)->f24) &= 0xFD;
        rec = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec->f09 = 2;
        rec->state = 0;
        D_800BBB38 = 0;
        D_800BBAC8 = 3;
        D_800BBA90 = 3;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

void func_80100F80(void) {}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100F88);

extern s16 D_800BBC02;

void func_801010D4(StgHdlRec *h) {
    StgRec *rec;

    if (((StgRec *)h)->f10 == 0) {
        rec = PS1_P(StgRec, ((StgRec *)h)->f30);
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->f09 = 3;
        rec->state = 0;
        D_800BBC02 = -0x80;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80101154);

extern u16 D_800BBC00;
void func_80105724(u32, s32, s32, s32, s32);

void func_80101240(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a3;
    u16 *temp_a0;

    temp_a3 = arg0;
    temp_a0 = &D_800BBC00;
    *temp_a0 = (u16)(*temp_a0 + 0x16);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x02)) & 7) == 7) {
        func_80105724(temp_a3->f30, 0x190, -0x64, 0x12C, 1);
    }
}

void func_80105724(u32, s32, s32, s32, s32);

void func_801012A0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x02)) & 7) == 7) {
        func_80105724(arg0->f30, 0x190, -0x64, 0x12C, 1);
    }
}

void func_8002EE90(s32 a, s32 b);
void func_80104448(s16 *, s32, s32, s32, s32, s32);

void func_801012E8(StgHdlRec *h) {
    s16 sp18[3];
    u8 *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(1);
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f2C);
        *temp_v1 |= 2;
        func_8002EE90(0x40, 0x80);
        sp18[0] = -0x7DA;
        sp18[1] = -0x17;
        sp18[2] = 0x82A;
        func_80104448(sp18, 0x18, 0, 0x1E, -3, 1);
        sp18[0] = -0x7BC;
        sp18[1] = -0x64;
        sp18[2] = 0x88E;
        func_80104448(sp18, 0x18, 0, 0x1E, -3, 1);
        sp18[0] = -0x794;
        sp18[1] = -0x14;
        sp18[2] = 0x834;
        func_80104448(sp18, 0x18, 0, 0x1E, -3, 1);
    }
    D_8010A5E4 = 1;
    D_8010A5F0 = 0x20;
    D_8010A5EC = 0x20;
    D_8010A5E8 = 0x20;
    D_8010A5F4 = 2;
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80101420);

void func_801014BC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 7;
        temp_v1->f1C = 0xF6C00000;
        temp_v1->f20 = 0xFF9F0000;
        temp_v1->state = 0;
        temp_v1->f24 = 0xFE620000;
        temp_v1->f56 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80101500);

extern s8 D_800BBC50;
extern s8 D_800BBC88;

void func_80101588(StgHdlRec *h) {
    if (*(u32 *)&((StgRec *)h)->f0C == 0) { /* PS1-layout */
        D_800BBC88 = 0;
        D_800BBC50 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801015B0);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010176C);

extern s8 D_8010A5E0;

void func_80101800(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a0;

    if (arg0->f10 == 0) {
        func_801002C8(1);
        temp_a0 = PS1_P(StgRec, arg0->f24);
        temp_a0->f00 |= 2;
        temp_a0->f09 = 8;
        temp_a0->state = 0;
        temp_a0 = PS1_P(StgRec, arg0->f28);
        temp_a0->f00 |= 2;
        temp_a0->f09 = 8;
        temp_a0->state = 0;
        *PS1_P(u8, arg0->f34) |= 2;
        D_8010A5E0 = 1;
    }
}

extern s8 D_8010A5E0;

void func_8010189C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f24);
        temp->f09 = 9;
        temp->state = 0;
        temp = PS1_P(StgRec, arg0->f28);
        temp->f09 = 9;
        temp->state = 0;
        D_8010A5E0 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801018DC);

void func_80104448(s16 *, s32, s32, s32, s32, s32);

void func_801019DC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 sp18[3];
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        func_801002C8(1);
        temp_v0 = PS1_P(StgRec, arg0->f2C);
        temp_v0->f09 = 2;
        temp_v0->f1C = 0xF8680000;
        temp_v0->f24 = 0x08000000;
        temp_v0->state = 0;
        temp_v0->f20 = 0;
        temp_v0->f56 = 0x130;
        temp_v0->f00 |= 2;
        sp18[0] = -0x7EE;
        sp18[1] = -0x17;
        sp18[2] = 0x802;
        func_80104448(sp18, 0x10, 0, 0x1E, -2, 1);
        sp18[0] = -0x76C;
        sp18[1] = -0xA;
        sp18[2] = 0x7EE;
        func_80104448(sp18, 0x10, 0, 0x1E, -2, 1);
        sp18[0] = -0x7C6;
        sp18[1] = 0;
        sp18[2] = 0x866;
        func_80104448(sp18, 0x10, 0, 0x1E, -2, 1);
    }
    D_8010A5E4 = 1;
    D_8010A5F0 = 0x20;
    D_8010A5EC = 0x20;
    D_8010A5E8 = 0x20;
    D_8010A5F4 = 2;
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80101B2C);

void func_80101C80(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80101CC0);

void func_8002F9C4(u8 *arg0, u8 *arg1);

void func_80101FD8(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, NULL);
    *(u32 *)((u8 *)arg0 + 0x158) = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x21080200;
    *(s32 *)((u8 *)arg0 + 0x78) = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_80030150(s32 *, s16 *);
void func_800334C4(s32);

void func_80102040(StgRec *arg0) {
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
    func_80032538(arg0);
    func_800334C4((s32)PS1_A(arg0));
}

void func_80102080(StgRec *r) {
    *(u32 *)&r->f44 = 0xFF9C0000;
    *(u32 *)&r->f48 = 0xF4000000;
    *(u32 *)&r->f4C = 0x01000000;
    r->f0C = -0x4C;
    r->state = (u8)(r->state + 1);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801020B0);

void func_801021D0(StgRec *arg0) {}

extern u32 D_801074C0[];

void func_801021D8(StgRec *arg0) {
    s32 x;
    s32 y;
    s32 z;

    PS1_FN(StgFn, D_801074C0[arg0->state])(arg0);
    x = arg0->f46;
    y = arg0->f4A;
    z = arg0->f4E;
    arg0->f54 = x;
    arg0->f56 = y;
    arg0->f58 = z;
    func_80030150((s32 *)&arg0->f1C, &arg0->pos.x);
}

void func_80102244(StgRec *arg0) {
    arg0->state = (u8) (arg0->state + 1);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102258);

void func_80102270(StgRec *arg0) {}

extern u32 D_801074CC[];

void func_80102278(StgRec *arg0) {
    PS1_FN(StgFn, D_801074CC[arg0->state])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
}

void func_801022CC(StgRec *arg0) {
    arg0->f0C = 0x4B;
    arg0->f58 = 0;
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->state = arg0->state + 1;
}

void func_801022F0(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f0C - 1;
    arg0->f0C = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->state = (u8) (arg0->state + 1);
    }
    arg0->f56 = (s16) (arg0->f56 + 5);
}

void func_80102330(StgRec *arg0) {}

extern u32 D_801074D8[];

void func_80102338(StgRec *arg0) {
    PS1_FN(StgFn, D_801074D8[arg0->state])(arg0);
    func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
}

void func_80102394(StgRec *arg0) {
    *(u32 *)&arg0->f48 = 0x04000000; /* PS1-layout */
    *(u32 *)&arg0->f4C = (u32)-0x1000000; /* PS1-layout */
    *(u32 *)&arg0->f44 = 0; /* PS1-layout */
    arg0->f0C = 1;
    arg0->state = arg0->state + 1;
}

void func_801023C0(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f0C - 1;
    arg0->f0C = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->f0C = 0x2D;
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_801023F4(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = ((u8 *)arg0)[0xC] - 1;
    ((u8 *)arg0)[0xC] = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        ((u8 *)arg0)[0xC] = 0x2D;
        arg0->state = (u8)(arg0->state + 1);
    }
    *(s32 *)((u8 *)arg0 + 0x48) = *(s32 *)((u8 *)arg0 + 0x48) + 0xFFE82223;
    *(s32 *)((u8 *)arg0 + 0x4C) = *(s32 *)((u8 *)arg0 + 0x4C) + 0x111111;
}

void func_80102450(void) {}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102458);

void func_80102514(StgRec *arg0) {
    *(u32 *)&arg0->f44 = 0; /* PS1-layout */
    *(u32 *)&arg0->f48 = 0x08000000; /* PS1-layout */
    *(u32 *)&arg0->f4C = 0; /* PS1-layout */
    arg0->f0C = 0;
    arg0->state = arg0->state + 1;
}

void func_80105C28();

void func_80102538(StgRec *arg0) {
    u8 t;

    t = *(u8 *)&arg0->f0C + 1;
    *(u8 *)&arg0->f0C = t;
    if ((s8)t >= 0x46) {
        if (t & 1) {
            func_80105724(PS1_A(arg0), 0, 0x1F4, 0x190, 0);
            func_80105724(PS1_A(arg0), -0x64, 0x1F4, 0x190, 0);
            func_80105724(PS1_A(arg0), 0x64, 0x1F4, 0x190, 0);
        }
    }
    if ((s8)arg0->f0C == 0x5A) {
        func_80105C28((u8 *)arg0, 0, 0x1F4, 0x258);
    }
    if ((s8)arg0->f0C == 0x64) {
        arg0->f0C = 0x32;
        arg0->state = arg0->state + 1;
    }
    arg0->f24 = arg0->f24 + 0xA00000;
    arg0->f20 = arg0->f20 + 0xA0000;
}

void func_80105724(u32, s32, s32, s32, s32);

void func_8010262C(StgRec *arg0) {
    arg0->f0C--;
    if (arg0->f0C == 0) {
        arg0->state++;
    }
    arg0->f24 += 0xA00000;
    if (arg0->f0C & 1) {
        func_80105724(PS1_A(arg0), 0, 0x1F4, 0x12C, 0);
        func_80105724(PS1_A(arg0), -0x64, 0x1F4, 0x12C, 0);
        func_80105724(PS1_A(arg0), 0x64, 0x1F4, 0x12C, 0);
    }
}

void func_801026E0(StgRec *arg0) {}

extern u32 D_801074F4[];

void func_801026E8(StgRec *arg0) {
    s32 t0;
    s32 t1;
    s32 t2;

    PS1_FN(StgFn, D_801074F4[arg0->state])(arg0);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) == 3) {
        func_80105724(PS1_A(arg0), 0x190, -0x64, 0, 1);
        func_80105724(PS1_A(arg0), -0x190, -0x64, 0xC8, 1);
    }
    t0 = arg0->f46;
    t1 = arg0->f4A;
    t2 = arg0->f4E;
    arg0->f54 = t0;
    arg0->f56 = t1;
    arg0->f58 = t2;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
}

s32 rsin(s32);

void func_801027A8(StgRec *arg0) {
    u8 temp_v0;

    if (arg0->state == 0) {
        arg0->f0C = 0;
        arg0->state = (u8) (arg0->state + 1);
    } else {
        temp_v0 = arg0->f0C + 1;
        arg0->f0C = temp_v0;
        arg0->f20 = (s32) (rsin((s32) ((u32) temp_v0 << 0x18) >> 0x12) * 0x320);
    }
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *) &arg0->pos); /* PS1-layout: three words from 0x1C */
}

extern u32 D_80107504[];

void func_80102830(StgRec *arg0) {
    PS1_FN(StgFn, D_80107504[arg0->f09])(arg0);
    func_80032538(arg0);
    func_800334C4((s32)PS1_A(arg0));
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102888);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801028C8);

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

void func_80102914(StgRec *arg0) {
    if (arg0->f0C != arg0->f0D) {
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 0xC);
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f0D = (s8)(u8)arg0->f0C;
}

void func_80102970(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

extern u32 D_80107520[];

void func_80102990(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80107520[arg0->f08])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
    func_80032538(arg0);
    func_800334C4((s32)PS1_A(arg0));
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801029F4);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102A68);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102ADC);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102C44);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102D54);

void func_80102DDC(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 0x10, 0);
    arg0->f0B = 0;
    arg0->state += 1;
}

void func_80102E1C(StgRec *arg0) {
    arg0->f20 = arg0->f20 + 0x23333;
    if (*PS1_P(u8, arg0->f98) == 0x1B) {
        arg0->f0B = (u8) (arg0->f0B + 1);
    }
    if (arg0->f0B == 4) {
        func_800322A8((u8 *) arg0, 0x11, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80102EA4(StgRec *arg0) {
    u8 *temp;

    temp = PS1_P(u8, arg0->f98);
    if (*temp == 7) {
        arg0->state++;
    }
}

void func_80102ED4(StgRec *r) {
    u8 *p;

    r->f20 += 0x30000;
    p = PS1_P(u8, r->f98);
    if (*p == 0x11) {
        r->state = (u8)(r->state + 1);
    }
}

void func_80102F14(void) {}

extern u32 D_801076FC[];

void func_80102F1C(StgRec *arg0) {
    PS1_FN(StgFn, D_801076FC[arg0->state])(arg0);
}

void func_80102F58(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

void func_80102FA4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

void func_80102FF0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

void func_8010303C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_80103088(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_801030D4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80103120(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

void func_8010316C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_801031B8(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 0x1A, 0);
    arg0->f0C = 0;
    arg0->state += 1;
}

void func_801031F8(StgRec *arg0) {
    arg0->f0C = (s8) (arg0->f0C + 1);
    if (*PS1_P(u8, arg0->f98) == 0x10) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103230(StgRec *arg0) {
    u8 *temp_v1;

    arg0->f24 += 0x268000;
    temp_v1 = PS1_P(u8, arg0->f98);
    if (*temp_v1 == 0x18) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103274(void) {}

extern u32 D_80107710[];

void func_8010327C(StgRec *arg0) {
    PS1_FN(StgFn, D_80107710[arg0->state])(arg0);
}

extern u32 D_80107720[];

void func_801032B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80107720[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        func_80032488(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103320);

void func_80102C44(StgRec *);
void func_80103320(void);

void func_80103360(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f03 == 0) {
        func_80103320();
        func_80102C44(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801033A4);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103418);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010348C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801035F4);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103704);

void func_80103788(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_801037D4(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 7, 0);
    arg0->f0C = 0x5A;
    arg0->state = (u8) (arg0->state + 1);
}

void func_80103818(StgRec *arg0) {
    arg0->f0C = (s8) (arg0->f0C - 1);
    if (*PS1_P(u8, arg0->f98) == 0x1C) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103850(StgRec *arg0) {
    u8 temp_v0;
    StgRec *temp_v1;

    temp_v0 = *(u8 *)&arg0->f0C - 1; /* PS1-layout */
    *(u8 *)&arg0->f0C = temp_v0; /* PS1-layout */
    if (((u32)temp_v0 << 0x18) == 0) {
        temp_v1 = PS1_P(StgRec, *(u32 *)&arg0->f44); /* PS1-layout */
        temp_v1->f08 = temp_v1->f08 + 1;
    }
}

void func_8010388C(void) {}

void func_80103894(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

void func_801038E0(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103934(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x22) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103988(void) {}

extern u32 D_80107994[];

void func_80103990(StgRec *arg0) {
    PS1_FN(StgFn, D_80107994[arg0->state])(arg0);
}

void func_801039CC(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103A20);

void func_80103A74(void) {}

extern u32 D_801079A0[];

void func_80103A7C(StgRec *arg0) {
    PS1_FN(StgFn, D_801079A0[arg0->state])(arg0);
}

void func_80103AB8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

void func_80103B04(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

void func_80103B50(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

void func_80103B9C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state++;
    }
}

void func_80103BE8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800322A8(arg0, 9, 0);
    arg0[0xA] = (u8) (arg0[0xA] + 1);
}

void func_80103C28(StgRec *arg0) {
    u8 *temp;

    temp = PS1_P(u8, arg0->f98);
    if (*temp == 0x12) {
        arg0->state++;
    }
}

void func_80103C58(StgRec *arg0) {
    u8 *temp_a0;

    arg0->f24 += 0x2C0000;
    temp_a0 = PS1_P(u8, arg0->f98);
    if (*temp_a0 == 0x17) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103C98(void) {}

extern u32 D_801079AC[];

void func_80103CA0(StgRec *arg0) {
    PS1_FN(StgFn, D_801079AC[arg0->state])(arg0);
}

extern u32 D_801079BC[];

void func_80103CDC(StgRec *arg0) {
    PS1_FN(StgFn, D_801079BC[arg0->f09])(arg0);
}

void func_80032488(void *rec);
void func_801035F4(StgRec *);
void func_80103704();
void func_80103D8C(StgRec *);

void func_80103D18(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80103704();
    }
    func_80103CDC((StgRec *)h);
    if (((StgRec *)h)->f0C == 0) {
        func_80030150((s32 *)((u8 *)h + 0x1C), (s16 *)((u8 *)h + 0x14)); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        func_80032488((u8 *)(StgRec *)h);
    }
    func_801035F4((StgRec *)h);
    func_80103D8C((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103D8C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103F08);

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80030150(s32 *fix, s16 *pos);

void func_80103F5C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f0C = 0;
        arg0->state++;
    } else {
        arg0->f0C++;
        if (arg0->f0C == 0x1E) {
            arg0->f09 = 1;
            arg0->state = 0;
        }
        func_80032488(arg0);
    }
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80103FEC);

void func_80104070(StgRec *arg0) {
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->f0C = 0;
        arg0->state += 1;
        return;
    }
    func_80032488(arg0);
}

extern u32 D_80107AAC[];

void func_801040D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80107AAC[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104114);

void func_80104114(StgRec *);

void func_80104154(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f03 == 0) {
        func_80104114(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104184);

void func_80104210(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_80104184(arg0);
}

void func_80104244(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80107AB8[];

void func_80104264(StgRec *arg0) {
    PS1_FN(StgFn, D_80107AB8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801042A0);

/* An object-loop handler (D_80106868[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801043E8(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_80104264((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_801042A0((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104448);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104550);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010469C);

void func_80104550(StgRec *);
void func_8010469C(StgRec *);

void func_80104870(ObjHdr *h) {
    if (((StgRec *)h)->f0D != 0) {
        if (((StgRec *)h)->f08 == 0) {
            func_80104550((StgRec *)h);
        } else {
            func_8010469C((StgRec *)h);
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801048C0);

void func_80104A04(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_801048C0(arg0);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104A4C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104AB8);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104CCC);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104D30);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104D88);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104EC8);

extern s32 D_80107AE4[];

void func_80104F1C(StgRec *arg0) {
    s32 idx;

    ((StgFx *)arg0)->f0F = ((StgFx *)arg0)->f0F + 1;
    idx = ((StgFx *)arg0)->f0F;
    if (idx == 8) {
        func_80031988((u8 *)arg0);
    } else {
        ((StgFx *)arg0)->f18 = D_80107AE4[idx];
        ((StgFx *)arg0)->f24 = ((StgFx *)arg0)->f24 + 0x10;
        if ((u16)((StgFx *)arg0)->f24 >= 0x121) {
            ((StgFx *)arg0)->f24 = 0x120;
        }
    }
}

void func_80104F9C(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_80104F1C(arg0);
}

void func_80104FE4(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80104FF8);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801051EC);

void func_80105250(StgRec *arg0) {}

void func_80105258(StgRec *arg0) {
    if (arg0->f0D == 0) {
        func_80105250(arg0);
        return;
    }
    func_80104F9C(arg0);
}

extern u32 D_80107B04[];

void func_80105298(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 2) {
        func_80031988((u8 *)(StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80107B04[((StgRec *)h)->f03])((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801052F4);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105380);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105464);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010554C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105618);

extern u32 D_80107B44[];

void func_801056E8(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80107B44[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105724);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105884);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010592C);

u8 *func_80031618(void);

void func_80105A48(s16 arg0, s16 arg1, s16 arg2) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 1;
        temp_v0->f2 = 7;
        temp_v0->f3 = 3;
        temp_v0->f0C = 7;
        temp_v0->f1C = arg0;
        temp_v0->f1E = arg1;
        temp_v0->f26 = arg2;
    }
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105AB8);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105C28);

extern u32 D_80107E1C[];

void func_80105D20(StgRec *arg0) {
    PS1_FN(StgFn, D_80107E1C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105D5C);

s32 func_80106054(void);
void func_800319F4(u8 *);
void func_80105E60(StgRec *);
void func_80105DF8(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80106054()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80105E60(arg0);
}

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80105E60);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80106054);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80106108);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80106200);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010628C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010636C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010644C);

INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010652C);

void func_801066DC(void) {}

void func_80106108(StgRec *arg0);
extern u32 D_80107EA0[];

void func_801066E4(ObjHdr *h) {
    if (*(s8 *)((u8 *)(StgRec *)h + 0xF) == 0) {
        func_80106108((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80107EA0[((StgRec *)h)->f03])((StgRec *)h);
}
