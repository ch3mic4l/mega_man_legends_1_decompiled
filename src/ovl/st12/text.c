#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"

#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "scene.h"

void func_80105560(StgRec *);

extern u8 D_801087A0[];

void func_8001DF10(void *);
extern u8 D_80108798[];

s16 func_80104420(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80031988(u8 *arg0);

extern u8 D_80107E38[];
extern u8 D_80107FC4[];
extern u8 D_80107FE0[];
extern u8 D_80108034[];
extern u8 D_8010804C[];
extern u8 D_80108050[];
void func_801001D4(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80107E38);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80107FC4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80107FE0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80108034);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010804C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80108050);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010023C);

extern u32 D_800989FC;
void func_801003B8(void) {
    D_800989FC = 0;
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801003C8);

void func_80100468(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80108798);
        arg0->f04++;
    }
}

void func_801004BC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801087A0);
        arg0->f04++;
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100510);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801005BC);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100664);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010070C);

s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 arg0);
void func_8001EB98(u8 *);
extern s8 D_800C1B62[];
extern u8 D_801087F0[];

s32 func_801007B4(void) {
    if (((func_8001DA58(0x21) == 0) || (func_8001DA58(0x6A) != 0) || (D_800C1B62[0] != 7)) && (func_8001DA58(0x238) == 0)) {
        func_8001EB98(D_801087F0);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern s8 D_800C356E[];
extern s8 D_800C356F[];

void func_80100828(s8 arg0) {
    D_800C356C[0] = -1;
    D_800C356E[0] = 0xC;
    D_800C356F[0] = arg0;
    D_800C3564[0] = 0;
    D_800C3562[0] = 0;
    D_800C3560[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
}

void func_80100878(StgHdlRec *arg0) {}

void func_80100880(StgHdlRec *arg0) {
    StgFx *temp_v0;

    if (((StgRec *)arg0)->f10 == 0) {
        func_80100828(1);
    }
    if (((StgRec *)arg0)->f10 == 0xB) {
        temp_v0 = (StgFx *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->kind = 1;
            temp_v0->f2 = 5;
            temp_v0->f0C = 5;
            temp_v0->f0E = 2;
            temp_v0->f1E = -0x14D;
            temp_v0->f0D = 0;
            temp_v0->f1C = 0;
            temp_v0->f20 = -0x370;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100910);

void func_80100A74(void) {}

void func_80100A7C(void) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100A84);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100B60);

void func_80100BF8(StgHdlRec *arg0) {
    StgRec *r = (StgRec *)arg0;
    u8 *temp_v1;

    if (r->f10 == 0) {
        func_80100828(4);
        temp_v1 = PS1_P(u8, *(u32 *)&r->f48);
        *temp_v1 |= 6;
        temp_v1 = PS1_P(u8, *(u32 *)&r->f4C);
        *temp_v1 |= 6;
        temp_v1 = PS1_P(u8, *(u32 *)&r->f50);
        *temp_v1 |= 6;
    }
}

void func_80100C7C(StgHdlRec *arg0) {
    u8 *p;

    if (*(u32 *)((u8 *)arg0 + 0x10) == 0xA) { /* PS1-layout */
        p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48)); /* PS1-layout */
        p[9] = 1;
        p[10] = 0x14;
        p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x4C)); /* PS1-layout */
        p[9] = 1;
        p[10] = 0x15;
        p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x50)); /* PS1-layout */
        p[9] = 1;
        p[10] = 0x16;
    }
}

void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *arg0);
extern u32 D_800BC7F0;
extern u8 D_80108804[];
extern u8 D_801088F4[];
extern u8 D_80108AF0[];

void func_80100CC4(StgHdlRec *arg0) {
    u8 *var_s1;
    s32 var_s2;

    func_8001E6C0(0, 0, 0);
    var_s2 = 0;
    var_s1 = D_80108804;
    D_800BC7F0 = PS1_A(D_801088F4);
    arg0->fA4 = PS1_A(D_80108AF0);
    do {
        func_8001EAE8(var_s1);
        var_s2 += 1;
        var_s1 += 0x14;
    } while (var_s2 < 0xC);
}

void func_80100D48(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100D88);

extern u32 D_80108B38[];
extern u32 D_80108B40[];

typedef void Fn8(u8 *);

void func_80101034(ObjHdr *arg0) {
    u32 fn;

    if (*(s8 *)((u8 *)arg0 + 0xD) == 0) { /* PS1-layout */
        fn = D_80108B40[*(u8 *)((u8 *)arg0 + 0x3)]; /* PS1-layout */
    } else {
        fn = D_80108B38[*(u8 *)((u8 *)arg0 + 0x8)]; /* PS1-layout */
    }
    PS1_FN(Fn8, fn)((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801010A0);

extern s32 D_80108B48[];

void func_801011C4(u8 *arg0) {
    StgFx *fx = (StgFx *)arg0;
    u8 temp_v0;

    switch (fx->f3) {
    case 0:
        if (fx->f0B < 0x3FU) {
            if (fx->f0B < 0x21U) {
                fx->f18 -= D_80108B48[(s8)fx->f0E] * 4;
            }
        } else {
            fx->f18 += D_80108B48[(s8)fx->f0E] * 8;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1U) {
            fx->f18 += D_80108B48[(s8)fx->f0E] * 8;
        }
        break;
    }
    temp_v0 = fx->f0B - 1;
    fx->f0B = temp_v0;
    if (temp_v0 == 0) {
        fx->f08 = (u8)(fx->f08 + 1);
    }
}

void func_80101298(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80108B68[];

void func_801012B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80108B68[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801012F4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801015AC);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101618);

s32 func_80048C60(s16 *arg0);
void func_80101740(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = func_80048C60((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == func_80048C60(D_800B51C4)) && (func_8001DA58(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801017AC);

void func_801018D0(void) {}

void func_801018D8(void) {}

void func_801018E0(void) {}
