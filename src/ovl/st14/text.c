#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"

s32 func_8003648C(void *, void *);

void func_80109E1C(u8 *);


void func_8010F888(StgRec *arg0);

void func_800319F4(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031A4C(u8 *arg0);

extern u8 D_801144F4[];
extern u8 D_80114634[];
extern u8 D_80114694[];
extern u8 D_80114754[];
extern u8 D_801147D4[];
extern u8 D_8011485C[];
void func_801001E8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801144F4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80114634);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80114694);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80114754);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_801147D4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011485C);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100250);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801003B0);

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114FB8[];
extern u8 D_800989F8[];
void func_801003F4(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80114FB8[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100448);

void func_801004B4(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_801004E4(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100514);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100580);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801006DC);

extern u32 D_80115088[];

void func_80100748(StgRec *arg0) {
    PS1_FN(StgFn, D_80115088[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100784);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010098C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100A54);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100B88);

void func_80100C94(void) {}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100C9C);

extern u32 D_80115244[];

void func_80100CC4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115244[arg0->f04])(arg0);
}
