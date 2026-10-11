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
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80102D3C", func_80102D3C);

extern u32 D_8011B028[];

void func_80102FD8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B028[arg0->f09])(arg0);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

void func_80103014(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f00 = arg0->f00 | 2;
    func_8002F9C4((u8 *)arg0, 0);
    func_800322A8((u8 *)arg0, 1, 0);
    arg0->f09 = arg0->f09 + 1;
}

extern s32 D_800C4C58;

void func_80103084(StgRec *arg0) {
    switch (D_800C4C58) {
    case 0x14:
    case 0x50:
        func_800322A8((u8 *)arg0, 2, 0);
        break;
    case 0x64:
        func_800322A8((u8 *)arg0, 3, 0);
        break;
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80102D3C", func_80103108);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80102D3C", func_801033E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80102D3C", func_80103520);

void func_80031824(u8 *arg0);

void func_801036B4(StgRec *arg0, StgRec **arg1) {
    StgRec *temp_a2;
    s32 temp_a1;

    temp_a2 = *arg1;
    temp_a1 = arg0->f0C;
    temp_a2->f0C = (s8) (temp_a2->f0C | (1 << temp_a1));
    func_80031824((u8 *) arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80102D3C", func_801036EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80102D3C", func_801037B4);
