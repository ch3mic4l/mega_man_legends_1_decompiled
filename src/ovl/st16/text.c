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

void func_801003D8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *temp_v1;
    u8 temp_v0;
    s32 mask;

    if (arg0->f10 == 0) {
        mask = -3;
        temp_v1 = PS1_P(u8, arg0->f28);
        temp_v0 = *temp_v1 & mask;
        *temp_v1 = temp_v0;
        arg0 = PS1_P(StgRec, arg0->f24);
        *temp_v1 = temp_v0 & mask;
        arg0->f09 = 1;
        arg0->state = 0;
    }
}

void func_80100424(StgHdlRec *h) {
    StgRec *temp_v1;
    StgRec *temp_v0;

    if (((StgRec *)h)->f10 == 0) {
        func_80100374(1);
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8)(temp_v1->f00 & 0xFC);
        temp_v0 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v0->f09 = 1;
        temp_v0->state = 1;
        temp_v0->f00 = (u8)(temp_v0->f00 | 2);
    }
}

void func_80100498(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a0;

    if (arg0->f10 == 8) {
        temp_a0 = PS1_P(StgRec, arg0->f28);
        temp_a0->f09 = 2;
        temp_a0->state = 1;
        temp_a0->f00 = (u8)(temp_a0->f00 | 2);
    }
}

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

void func_801009D4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->f09 = 1;
        temp_v0->state = 0;
        temp_v0->f00 = (u8)(temp_v0->f00 | 3);
    }
}

void func_80100A08(StgHdlRec *h) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (((StgRec *)h)->f10 == 0) {
        func_80100970(1);
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8)(temp_v1->f00 & 0xFC);
        temp_v1_2 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1_2->f00 = (u8)(temp_v1_2->f00 | 2);
    }
}

void func_80100A74(void) {}

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100A7C);

INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100B24);

u8 *func_8001EAE8(u8 *rec);

extern u32 D_800BC7F0;
extern u8 D_801038F8[];
extern u8 D_80103934[];
extern u8 D_80103AD4[];

void func_80100BDC(StgHdlRec *arg0) {
    s32 i;
    u8 *p;

    i = 0;
    p = D_801038F8;
    D_800BC7F0 = PS1_A(D_80103934);
    arg0->fA4 = PS1_A(D_80103AD4);
    do {
        func_8001EAE8(p);
        i++;
        p += 0x14;
    } while (i < 3);
}

void func_80100C44(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
