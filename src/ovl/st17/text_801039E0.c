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
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(StgRec *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(StgRec *arg0);
extern u32 D_8011B028[];
void func_80102FD8(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801039E0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80103E6C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_8010421C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104498);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_8010483C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104900);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104B34);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104BBC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104D78);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104F38);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104F98);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801050C8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_8010526C);

void func_801052F8(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_8010526C(arg0);
}

void func_8010532C(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_8011B0AC[];

void func_8010534C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B0AC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105388);

/* An object-loop handler (D_8011AAD8[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801054D0(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_8010534C((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_80105388((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105530);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105638);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105830);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105A0C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105CF8);

extern u32 D_8011B4FC[];
void func_80105D04(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011B4FC[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105D40);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105EC8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105F90);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106058);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106120);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801061CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801062CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801063D8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801064E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106618);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106760);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106848);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801068EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801069BC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106AA0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106B70);

extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B5A4[arg2];
}

extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B5B4[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80106EE4);
