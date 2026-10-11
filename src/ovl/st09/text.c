#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "playerpos.h"

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_8010BCC8(u8 *);

void func_8001EC0C(void);
void func_8001F070(void);


void func_80031988(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_8011CCBC[];
extern u8 D_8011CDCC[];
extern u8 D_8011CDD8[];
extern u8 D_8011CE28[];
extern u8 D_8011CE68[];
extern u8 D_8011CEF0[];
void func_80100330(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011CCBC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011CDCC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8011CDD8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8011CE28);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8011CE68);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011CEF0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100398);

extern s32 D_800989FC;

void func_801005F4(void) {
    func_8001DA8C(0x16U);
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8011DD20[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100670);

void func_8010071C(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

extern u32 D_8011DD64[];

void func_8010074C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011DD64[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100788);

void func_80100AF8(void) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100B20);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100BF0);

s32 func_8002FE74(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];

void func_80100D14(s8 arg0) {
    s32 temp_v0;
    StgRec *temp_s0;
    u32 *disp;
    u32 *tab;

    if (D_8011DD60 & ((1U << 31) >> arg0)) {
        temp_s0 = PS1_P(StgRec, D_8011EA60[arg0]);
        temp_v0 = func_8002FE74(temp_s0->f01);
        if ((temp_v0 == 0x20) || (temp_v0 == 0x60)) {
            temp_s0->f08 = 2;
            disp = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)));
            tab = PS1_P(u32, disp[temp_s0->f02]);
            PS1_FN(ObjCall, tab[temp_s0->f04])((ObjHdr *)temp_s0);
        }
        D_8011DD60 &= ~((1U << 31) >> arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100DF4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010116C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801012B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101580);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101740);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101780);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801017F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101C3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101E84);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101EA8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101FC8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102050);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102288);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801024C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010265C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102844);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801029F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102B4C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102F30);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103170);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801031E8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103450);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801035F4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801037E4);

void func_80103A48(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103A68);

void func_80103B98(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        *(s16 *)(s + 4) = 8;
        *(s16 *)(s + 8) = 0;
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103CC4);
