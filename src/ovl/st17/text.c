#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"

extern u8 D_80122060[];

extern u8 D_80122074[];

extern u8 D_80121AA8[];

void func_800334C4(u8 *arg0);

void func_8010B7A4(u8 *arg0);

void func_8010534C(StgRec *);
void func_80105388(StgRec *);

void func_8010526C(StgRec *);

void func_8011058C(void *arg0);

void func_800319F4(u8 *arg0);

void func_80031988(u8 *arg0);

extern s8 D_800B5320[];
extern u8 D_8011A82C[];
extern u8 D_8011A9CC[];
extern u8 D_8011AA18[];
extern u8 D_8011AAD8[];
extern u8 D_8011AB44[];
extern u8 D_8011ABB4[];

void func_8010052C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_8011A82C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_8011A9CC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_8011AA18);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_8011AAD8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_8011AB44);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_8011ABB4);
    D_800B5320[0] = 0;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010059C);

void func_80100704(void) {}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8011AEA4[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_80100760(StgRec *arg0) {}

void func_80100768(StgRec *arg0) {}

void func_80100770(StgRec *arg0) {}

s32 func_8001DA58(u32 n);
void func_8001DDE4(s32 arg0);

void func_80100778(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DDE4(0x34);
        arg0->f04++;
        break;
    case 1:
        if (func_8001DA58(0x605) != 0) {
            func_8001DDE4(0x35);
            arg0->f04++;
        }
        break;
    case 2:
        if (func_8001DA58(0x606) != 0) {
            func_8001DDE4(0x36);
            arg0->f04++;
        }
        break;
    case 3:
        if (func_8001DA58(0x607) != 0) {
            func_8001DDE4(0x37);
            arg0->f04++;
        }
        break;
    case 4:
        break;
    }
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

void func_80100828(ObjHdr *arg0) {
    u8 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgRec *)arg0)->f34 = (u32)((StgRec *)arg0)->f1C;
    *(u32 *)&((StgRec *)arg0)->f38 = ((StgRec *)arg0)->f20;
    *(u32 *)((u8 *)arg0 + 0x3C) /* PS1-layout */ = ((StgRec *)arg0)->f24;
    ((StgRec *)arg0)->f40 = ((StgRec *)arg0)->f28;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    ((StgRec *)arg0)->fAD = (u8)((StgRec *)arg0)->fAC;
    if (((StgRec *)arg0)->f08 == 0) {
        ((StgRec *)arg0)->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        ((StgRec *)arg0)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)arg0)->f15C = 0x200;
        ((StgRec *)arg0)->f15E = 0x4210;
        ((StgRec *)arg0)->f78 = 0;
        ((StgRec *)arg0)->fAC = 0;
        ((StgRec *)arg0)->fAD = 0xFF;
        ((StgRec *)arg0)->f08++;
    }
    temp_a1 = (u8)((StgRec *)arg0)->fAC;
    if (temp_a1 != ((StgRec *)arg0)->fAD) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
        return;
    }
    func_80032488(arg0);
}

extern u32 D_8011AEE4[];

void func_8010093C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011AEE4[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100978);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100ACC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100BD0);

void func_80100D2C(void);
void func_80100E5C(s32 arg0, s32 arg1);

void func_80100CEC(s32 arg0, s32 arg1) {
    func_80100D2C();
    func_80100E5C(arg0, arg1);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100D2C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100E5C);
