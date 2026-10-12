#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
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
void func_801052F8(StgRec *arg0);
void func_8010532C(u8 *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(StgRec *arg0);
extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_8010702C);

extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B5F8[arg2];
}

extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B600[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107330);

extern u32 D_8011B618[];

void func_80107478(u8 *arg0, s32 arg1) {
    u32 word;

    arg0[4] = 0;
    word = D_8011B618[arg1];
    arg0[5] = 0;
    *(u32 *)(arg0 + 8) = word; /* PS1-layout */
}

extern u32 D_8011B63C[];

void func_80107498(u8 *arg0, s32 arg1) {
    u32 word;

    arg0[6] = 0;
    word = D_8011B63C[arg1];
    arg0[7] = 0;
    *(u32 *)(arg0 + 0xC) = word; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_801074B8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_8010761C);

void func_80107AEC(void *arg0, void *arg1);
extern u32 D_8011B648[];

void func_8010787C(ObjHdr *h) {
    u8 *sub = (u8 *)h + 0x4E0; /* PS1-layout */

    PS1_FN(StgFn, D_8011B648[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80107AEC((StgRec *)h, sub);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *, s32, s32);
void func_80107AA4(StgRec *unused, StgTabRec *t, s32 arg2);

void func_801078F0(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout */
    arg0->f00 |= 0x2;
    func_8002F9C4((u8 *)arg0, 0);
    func_800322A8((u8 *)arg0, 1, 0);
    func_80107AA4(arg0, (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */, 6);
    arg0->f0D = 0;
    arg0->f09 += 1;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107970);

extern u32 D_8011B700[];
extern u32 D_8011B71C[];

void func_80107AA4(StgRec *unused, StgTabRec *t, s32 arg2) {
    t->f04 = 0;
    t->f00 = 0;
    t->f0A = 0;
    t->f06 = 0;
    t->f08 = -1;
    t->f02 = -1;
    t->f0C = D_8011B700[arg2];
    t->f10 = D_8011B71C[arg2];
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
void func_80107AEC(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f08 = (s16)t->f06;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107C38);

extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B774[arg2];
}

extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B780[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107EF8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108040);

extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B7F4[arg2];
}

extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B804[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_8010837C);

extern u32 D_8011B820[];

void func_801084C4(u8 *arg0, s32 arg1) {
    u32 word;

    arg0[4] = 0;
    word = D_8011B820[arg1];
    arg0[5] = 0;
    *(u32 *)(arg0 + 8) = word; /* PS1-layout */
}

extern u32 D_8011B83C[];

void func_801084E4(StgRec *r, s32 arg1) {
    u32 word;

    r->f06 = 0;
    word = D_8011B83C[arg1];
    r->f07 = 0;
    *(u32 *)&r->f0C = word; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108504);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108668);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108864);

void func_80108998(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 0x2;
        func_8002F9C4((u8 *)h, NULL);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        ((StgRec *)h)->f78 = 0;
        func_800322A8((u8 *)h, 0, 0);
        ((StgRec *)h)->f08 += 1;
    } else {
        func_80032488((StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108A28);

void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);

void func_80108B28(StgRec *arg0, void *unused, void *arg2) {
    arg0->f00 |= 0x2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->fAC = 9;
    arg0->f78 = 0;
    arg0->fAD = 0xFF;
    *(u16 *)arg2 = 0;
    *(u16 *)((u8 *)arg2 + 2) = 0; /* PS1-layout */
    func_8010919C(arg0, (StgInitA *)arg2, 6);
    func_801091C4(arg0, (StgInitB *)arg2, 9);
    arg0->f09 = 0;
    arg0->f08 += 1;
}
