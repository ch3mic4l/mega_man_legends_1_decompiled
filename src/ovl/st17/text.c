#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010052C);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100778);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100828);

extern u32 D_8011AEE4[];

void func_8010093C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011AEE4[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100978);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100ACC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100BD0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100CEC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100D2C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100E5C);
