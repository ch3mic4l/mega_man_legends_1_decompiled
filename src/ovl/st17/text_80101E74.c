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
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80101E74);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102038);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_801021F4);

typedef void StgTextFnA(u8 *, u8 *);
typedef void StgTextFnB(u8 *, s32);
extern u32 D_8011AF24[];
extern u32 D_8011AF38[];

void func_801022BC(u8 *arg0, s32 arg1, s32 arg2) {
    s32 temp_s0;
    u8 *temp_s2;

    temp_s0 = arg1 & 0xFF;
    temp_s2 = arg0 + (((u32)temp_s0 << 7) + 0x14) + ((arg2 & 0xFF) << 4); /* PS1-layout */
    PS1_FN(StgTextFnA, D_8011AF24[*(s8 *)arg0])(arg0, temp_s2);
    if ((arg0[1] >> temp_s0) & 1) {
        PS1_FN(StgTextFnB, D_8011AF38[*(s8 *)(arg0 + 0xB)])(temp_s2, *(s32 *)(arg0 + 0x10)); /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102368);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102470);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102598);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_801026C0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_801027B0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_801028D0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102974);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102A44);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_80102B28);
