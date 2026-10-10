#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

void func_80102C50(StgRec *);
void func_8010299C(StgRec *);

void func_8010291C(StgRec *);

void func_801022C0(StgRec *);

void func_80031824(u8 *arg0);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010009C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010010C);

extern s32 D_800989FC;

void func_80100270(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_801036BC[];
extern u8 D_800989F8[];
void func_80100280(void) {
    PS1_FN(StgFn, PS1_P(u32, D_801036BC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001DDE4(s32 arg0);

void func_801002D4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x31);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

void func_80100320(StgRec *arg0) {}

void func_80100328(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x32);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D, D_800C356E, D_800C356F;
extern u8 D_800C3570, D_800C3571;

void func_80100374(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 0x10;
    D_800C356F = arg0;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801003D8);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100424);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100498);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801004D0);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100560);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801005E4);

void func_80100668(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801006A8);

void func_80100970(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 0xA;
    D_800C356F = arg0;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801009D4);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100A08);

void func_80100A74(void) {}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100A7C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100B24);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100BDC);

void func_80100C44(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100C84);

void func_80100F60(void) {}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100F68);

void func_801010CC(void) {}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801010D4);

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);

void func_801011B4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80033A28((u8 *)arg0);
    func_8003346C((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101210);

extern u32 D_80103BAC[];

void func_80101264(StgRec *arg0) {
    PS1_FN(StgFn, D_80103BAC[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801012A0);

extern u32 D_80103B8C[];
void func_801014A4(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80103B8C[arg2];
}

extern u32 D_80103B9C[];
void func_801014CC(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80103B9C[arg2];
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801014F4);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010163C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801016B0);

void func_80101770(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101790);

void func_801017F4(void) {}

void func_801017FC(void) {}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101804);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101B20);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101B88);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101C4C);

void func_80101CE0(void) {}

extern u32 D_80103C5C[];

void func_80101CE8(StgRec *arg0) {
    PS1_FN(StgFn, D_80103C5C[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101D24);

extern u32 D_80103C3C[];
void func_80101F34(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80103C3C[arg2];
}

extern u32 D_80103C4C[];
void func_80101F5C(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80103C4C[arg2];
}

extern u32 D_80103C44[];
void func_80101F84(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80103C44[arg2];
}

extern u32 D_80103C54[];
void func_80101FAC(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80103C54[arg2];
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80101FD4);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010211C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102190);

void func_8010223C(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010225C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801022C0);

void func_80102404(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_801022C0(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010244C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801024B8);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801026CC);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102730);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102788);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801028C8);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_8010291C);

void func_8010299C(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_8010291C(arg0);
}

void func_801029E4(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801029F8);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102BEC);

void func_80102C50(StgRec *arg0) {}

void func_80102C58(StgRec *arg0) {
    if (arg0->f0D == 0) {
        func_80102C50(arg0);
        return;
    }
    func_8010299C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102C98);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102CF4);

extern u32 D_80103F88[];

void func_80102D80(StgRec *arg0) {
    PS1_FN(StgFn, D_80103F88[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102DBC);

s32 func_801030B4(void);
void func_800319F4(u8 *);
void func_80102EC0(StgRec *);
void func_80102E58(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801030B4()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80102EC0(arg0);
}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80102EC0);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801030B4);
