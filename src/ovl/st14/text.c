#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"

s32 func_8003648C(void *, void *);

void func_80109E1C(u8 *);

s32 func_8001DA58(u32 arg0);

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

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100D00);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100EF0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80100F7C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80101024);

void func_801010A0(void) {}

void func_801010A8(StgRec *arg0) {
    StgRec *temp_a0;

    switch (arg0->f10) {
    case 0x0:
        temp_a0 = PS1_P(StgRec, arg0->f24);
        temp_a0->f09 = 3;
        temp_a0->f0E = 0;
        return;
    case 0x64:
        temp_a0 = PS1_P(StgRec, arg0->f24);
        temp_a0->f09 = 4;
        temp_a0->f0D = 0;
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801010F4);

extern u32 D_80115414[];

void func_80101198(StgRec *arg0) {
    PS1_FN(StgFn, D_80115414[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801011D4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801012CC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010178C);

extern u32 D_801154B0[];

void func_80101C28(StgRec *arg0) {
    PS1_FN(StgFn, D_801154B0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80101C64);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80101DCC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80101E40);

extern u32 D_801154E0[];

void func_80101EB4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801154E0[arg0->f3])(arg0);
}

extern u32 D_80115500[];

void func_80101EF0(StgRec *arg0) {
    PS1_FN(StgFn, D_80115500[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80101F2C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102368);

void func_801023C4(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801023E4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102718);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801028D8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102B7C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102D04);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102D5C);

extern u32 D_80115524[];

void func_80102DB4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115524[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102DF0);

extern u32 D_80115530[];

void func_80102E88(StgRec *arg0) {
    PS1_FN(StgFn, D_80115530[arg0->f09])(arg0);
}

void func_80102EC4(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102EE4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80102F6C);

extern u32 D_80115524[];

void func_801032A4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115524[arg0->f08])(arg0);
}

void func_801032E0(void) {}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801032E8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010335C);

extern u32 D_80115544[];

void func_8010343C(StgRec *arg0) {
    PS1_FN(StgFn, D_80115544[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103478);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801035A8);

void func_801035DC(void) {}

void func_801035E4(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80103604(void) {}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010360C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103694);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103718);

void func_801037E8(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80103808(void) {}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103810);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801038E0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103950);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801039DC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103B10);

void func_80103D84(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80103DA4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104058);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104314);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801044F8);

void func_801047EC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104808);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010487C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104940);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104A6C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104B0C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104B38);

extern u32 D_801159E0[];

void func_80104EDC(StgRec *arg0) {
    PS1_FN(StgFn, D_801159E0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80104F18);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801051A8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010520C);

void func_801052F0(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80105344);

extern u32 D_80115A58[];

void func_801053B4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115A58[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801053F0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80105578);

void func_8010583C(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80115A74[];

void func_8010585C(StgRec *arg0) {
    PS1_FN(StgFn, D_80115A74[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80105898);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801059A8);

void func_80105D08(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80105D28);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80105E20);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80105FC4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801061B4);

void func_80106418(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80106438);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80106568);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80106694);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80106850);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80106B74);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80106E00);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80107108);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80107208);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80107440);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010770C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801079B0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80107B60);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80107C2C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80107D64);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108028);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801080F4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108290);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801086C8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801087E0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108940);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801089B0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108A8C);

void func_80108B04(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108B24);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108B70);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108C08);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108C70);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108D50);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80108E68);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109040);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801091D8);

void func_80109AEC(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109B0C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109BC8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109CB4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109E1C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109EA4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109F08);

void func_80109F60(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80109F90);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A02C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A138);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A248);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A298);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A360);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A4D0);

void func_8010A5C4(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A5F8);

extern u32 D_80115B98[];

void func_8010A74C(StgRec *arg0) {
    PS1_FN(StgFn, D_80115B98[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A788);

void func_8010A830(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_8010A84C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_8010A874(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A8AC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010A948);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010AA10);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010AAFC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010AC08);

void func_8010ADEC(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010AE34);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010AED0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010AF40);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B214);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B29C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B39C);

void func_8010B450(u8 *arg0) {
    func_80109E1C(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B490);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B4F8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B5B0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B650);

extern u32 D_80115BD4[];

void func_8010B6D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80115BD4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B714);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B840);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010B98C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BBBC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BC50);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BCD8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BDD0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BE08);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BE54);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BEE4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010BF48);

extern u32 D_80115C10[];

void func_8010C02C(StgRec *arg0) {
    PS1_FN(StgFn, D_80115C10[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C068);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C148);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C280);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C2BC);

void func_8010C39C(StgRec *);
void func_8010C41C(StgRec *);

void func_8010C35C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010C39C(arg0);
    } else {
        func_8010C41C(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C39C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C41C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C490);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C4B4);

void func_8010C504(void) {}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C50C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C524);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C550);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C584);

void func_8010C5B4(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C5D4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C70C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C830);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010C9CC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010CAA4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010CAAC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010CB98);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010CDB0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D1E4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D374);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D6C0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D7D8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D834);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D890);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D8FC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D984);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010D9F8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010DA30);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010DB28);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010DCCC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010DDD0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010DEF8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E03C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E0B0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E1AC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E28C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E304);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E3EC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E454);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E594);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E5DC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E728);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E800);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E8A0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E8C8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E934);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010E95C);

extern u32 D_80115DB0[];

void func_8010E9DC(StgRec *arg0) {
    PS1_FN(StgFn, D_80115DB0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010EA18);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010EB70);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010ED0C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010EE98);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010EFF8);

void func_8010F0F0(void *arg0) {
    func_8010F888(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F110);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F268);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F424);

void func_8010F4C4(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_8010F888(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F4F4);

extern u32 D_80115E10[];

void func_8010F5AC(StgRec *arg0) {
    PS1_FN(StgFn, D_80115E10[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F5E8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F660);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F6C8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F7BC);

void func_8010F888(StgRec *arg0) {
    arg0->fAC = 1;
    arg0->f44 = 0x68;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f568 = 0x72;
    arg0->f570 = 0;
    arg0->f09 = 1;
    arg0->state = 0;
}

void func_8010F8B8(StgRec *arg0) {
    arg0->fAC = 2;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f09 = 2;
    arg0->state = 0;
}

void func_8010F8E4(StgRec *arg0) {
    arg0->fAC = 3;
    arg0->f56A = 0x39;
    arg0->f09 = 3;
    arg0->state = 0;
}

void func_8010F900(StgRec *arg0) {
    arg0->fAC = 6;
    arg0->f570 = 1;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f09 = 6;
    arg0->state = 0;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F934);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F9AC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010F9F8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010FA90);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010FBB8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8010FDB0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80110024);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80110130);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801103C4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80110510);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801107AC);

void func_801108A0(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801108F8(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_80115E74[];

void func_80110934(StgRec *arg0) {
    PS1_FN(StgFn, D_80115E74[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80110970);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80110C3C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80110E98);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801110B0);

void func_801112C8(u8 *arg0) {
    func_800318D8(arg0);
}

s32 func_801112E8(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_8011130C(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111330);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111430);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801115E0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801118E4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801119D0);

void func_80111AE0(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111B00);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111C7C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111D48);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111E10);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111E7C);

extern u32 D_80115ED8[];

void func_80111FB8(StgRec *arg0) {
    PS1_FN(StgFn, D_80115ED8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80111FF4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801121D0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801123AC);

extern u32 D_801161A8[];

void func_80112428(StgRec *arg0) {
    PS1_FN(StgFn, D_801161A8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80112464);

s32 func_8011275C(void);
void func_80112568(StgRec *);
void func_80112500(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8011275C()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80112568(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80112568);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8011275C);

extern u32 D_801161EC[];

void func_80112810(StgRec *arg0) {
    PS1_FN(StgFn, D_801161EC[arg0->f08])(arg0);
}

void func_8011284C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80112868);

extern u32 D_801161F4[];

void func_80112C00(StgRec *arg0) {
    PS1_FN(StgFn, D_801161F4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80112C3C);

extern u32 D_80116200[];

void func_80112D70(StgRec *arg0) {
    PS1_FN(StgFn, D_80116200[arg0->f09])(arg0);
}

void func_80112DAC(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80112DCC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80112ECC);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80113084);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80113110);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80113148);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801131A4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801131F0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_8011323C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80113290);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_801132F4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80113330);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text", func_80113338);
