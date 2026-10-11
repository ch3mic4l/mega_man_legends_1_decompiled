#include "common.h"
#include "psyq/libc.h"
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
void func_801052F8(StgRec *arg0);
void func_8010532C(u8 *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80105A0C);

void func_80105CF8(StgRec *arg0, s32 arg1) {
    *(s16 *)((u8 *)arg0 + 0x94) = (s16)(arg1 & 0x3FF); /* PS1-layout */
}

extern u32 D_8011B4FC[];
void func_80105D04(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011B4FC[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80105D40);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80105EC8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80105F90);

void func_80106120(StgRec *arg0, s32 arg1, s32 arg2);

void func_80106058(StgRec *arg0, s32 *arg1) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim;
    u8 v;

    rec = (StgRec *)arg1;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                func_80106120(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 7);
    *(u16 *)((u8 *)rec + 0x12) /* PS1-layout */ = (u16)(*(u16 *)((u8 *)rec + 0x12) + 1);
}

extern u32 D_8011B50C[];
extern u32 D_8011B524[];

typedef void StgFnSub(void *, s32);

void func_80106120(StgRec *arg0, s32 arg1, s32 arg2) {
    s32 i;
    u8 *sub;

    i = arg1 & 0xFF;
    sub = (u8 *)arg0 + (((u32)i << 7) + 0x18) + ((arg2 & 0xFF) << 4); /* PS1-layout */
    PS1_FN(StgFn2, D_8011B50C[*(s8 *)arg0])(arg0, (s32 *)sub);
    if ((*(u16 *)((u8 *)arg0 + 0xC) /* PS1-layout */ >> i) & 1) {
        PS1_FN(StgFnSub, D_8011B524[*(s8 *)((u8 *)arg0 + 0xE) /* PS1-layout */])(sub, *(s32 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
    }
}

void func_801061CC(StgRec *arg0, s32 *arg1) {
    u32 temp_a0;
    u8 temp_v1;
    u8 *r;

    temp_a0 = rand();
    r = (u8 *)arg1;
    temp_v1 = *(u8 *)(r + 0x4) /* PS1-layout */;
    if (temp_v1 == 0) {
        *(u8 *)(r + 0x4) /* PS1-layout */ = temp_v1 + 1;
        *(u16 *)(r + 0x6) /* PS1-layout */ = 0x40 - (temp_a0 & 7);
        *(u8 *)(r + 0x5) /* PS1-layout */ = 0;
        *(u16 *)(r + 0x8) /* PS1-layout */ = 0x100 - ((temp_a0 >> 2) & 7);
        *(u16 *)(r + 0xA) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[0];
        *(u16 *)(r + 0xC) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[1];
        *(u16 *)(r + 0xE) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[2];
        return;
    }
    *(u8 *)(r + 0x5) /* PS1-layout */ = *(u8 *)(r + 0x5) /* PS1-layout */ + 1;
    *(s16 *)(r + 0x6) /* PS1-layout */ = *(s16 *)(r + 0x6) /* PS1-layout */ - 1;
    *(u16 *)(r + 0x8) /* PS1-layout */ = *(u16 *)(r + 0x8) /* PS1-layout */ + 3;
    if (*(s16 *)(r + 0x6) /* PS1-layout */ >= 0x35) {
        *(u16 *)(r + 0xC) /* PS1-layout */ = (u16)(*(u16 *)(r + 0xC) /* PS1-layout */ + 8) + ((temp_a0 >> 4) & 3);
    }
    *(u16 *)(r + 0xE) /* PS1-layout */ = (u16)(*(u16 *)(r + 0xE) /* PS1-layout */ + 0x10) + ((temp_a0 >> 6) & 7);
    if (*(s16 *)(r + 0x6) /* PS1-layout */ == 0) {
        *(u8 *)(r + 0x4) /* PS1-layout */ = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_801062CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_801063D8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_801064E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80106618);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80106760);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80106848);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_801068EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_801069BC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80106AA0);
