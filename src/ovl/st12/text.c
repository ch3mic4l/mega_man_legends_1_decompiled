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

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801007B4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100828);

void func_80100878(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100880);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100910);

void func_80100A74(void) {}

void func_80100A7C(void) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100A84);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100B60);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100BF8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100C7C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100CC4);

void func_80100D48(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100D88);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101034);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801010A0);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801011C4);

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

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101740);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801017AC);

void func_801018D0(void) {}

void func_801018D8(void) {}

void func_801018E0(void) {}
