#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "actorhelpers.h"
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
void func_801001E8(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114FB8[];
extern u8 D_800989F8[];
void func_801003F4(void);
void func_801004B4(StgRec *arg0);
void func_801004E4(StgRec *arg0);
extern u32 D_80115088[];
void func_80100748(StgRec *arg0);
void func_80100C94(void);
extern u32 D_80115244[];
void func_80100CC4(StgRec *arg0);
void func_801010A0(void);
void func_801010A8(StgRec *arg0);
extern u32 D_80115414[];
void func_80101198(StgRec *arg0);
extern u32 D_801154B0[];
void func_80101C28(StgRec *arg0);
extern u32 D_801154E0[];
void func_80101EB4(StgFx *arg0);
extern u32 D_80115500[];
void func_80101EF0(StgRec *arg0);
void func_801023C4(u8 *arg0);
extern u32 D_80115524[];
void func_80102DB4(StgRec *arg0);
extern u32 D_80115530[];
void func_80102E88(StgRec *arg0);
void func_80102EC4(u8 *arg0);
void func_801032A4(StgRec *arg0);
void func_801032E0(void);
extern u32 D_80115544[];
void func_8010343C(StgRec *arg0);
void func_801035DC(void);
void func_801035E4(u8 *arg0);
void func_80103604(void);
void func_801037E8(u8 *arg0);
void func_80103808(void);
void func_80103D84(u8 *arg0);
void func_801047EC(StgRec *arg0);
extern u32 D_801159E0[];
void func_80104EDC(StgRec *arg0);
void func_801052F0(StgFx *arg0);
extern u32 D_80115A58[];
void func_801053B4(StgRec *arg0);
void func_8010583C(u8 *arg0);
extern u32 D_80115A74[];
void func_8010585C(StgRec *arg0);
void func_80105D08(u8 *arg0);
void func_80106418(u8 *arg0);
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80106850);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80106B74);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80106E00);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80107108);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80107208);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80107440);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_8010770C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_801079B0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80107B60);

u8 *func_80031518(void);
void func_80107C2C(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u8 *o = func_80031518();

    *(u32 *)((u8 *)arg0 + 0x374) = PS1_A(o);
    if (o != 0) {
        PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[0] = 1;
        if (*(s16 *)((u8 *)arg0 + 0x32E) == 0) {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 6;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 0;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFC40000;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x9C) = 0x20;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0xA0) = 0x10;
            func_8001A050(0xB2, &arg0->pos);
        } else {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 9;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 3;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFB00000;
        }
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C) = *(s32 *)((u8 *)arg0 + 0x1C);
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x24) = *(s32 *)((u8 *)arg0 + 0x24);
        *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64) = arg0->f56;
        func_80030150((s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), (s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14)); /* PS1-layout */
        func_8002FFC4((s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14), (s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64), 0x6E0, 0, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80107D64);

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_80115AF4[];

void func_80108028(ObjHdr *h) {
    u32 temp_a1;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    *(u32 *)((u8 *)h + 0x34) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x1C) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x38) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x20) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x3C) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x24) /* PS1-layout */;
    temp_a1 = *(u32 *)((u8 *)h + 0x28) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x40) /* PS1-layout */ = temp_a1;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn2, D_80115AF4[((StgRec *)h)->f03])((StgRec *)h, PS1_P(s32, temp_a1));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_801080F4);
