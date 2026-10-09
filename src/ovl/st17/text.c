#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"

extern u8 D_80122060[];

extern u8 D_80122074[];

extern u8 D_80121AA8[];

void func_800334C4(u8 *arg0);
void func_80032538(u8 *arg0);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100F10);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101130);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010130C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010147C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101534);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101630);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801016B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801017A0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101808);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101870);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801018BC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101990);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101A14);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101B58);

void func_80101D04(StgRec89 *arg0, s32 arg1) {
    arg0->f89 = arg1 & 0x3F;
}

extern u32 D_8011AF14[];
void func_80101D10(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011AF14[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101D4C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80101E74);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102038);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801021F4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801022BC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102368);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102470);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102598);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801026C0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801027B0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801028D0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102974);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102A44);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102B28);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80102D3C);

extern u32 D_8011B028[];

void func_80102FD8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B028[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80103014);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80103084);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80103108);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801033E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80103520);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801036B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801036EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801037B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801039E0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80103E6C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010421C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104498);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010483C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104900);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104B34);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104BBC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104D78);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104F38);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80104F98);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801050C8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010526C);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105388);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105530);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105638);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105830);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105A0C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105CF8);

extern u32 D_8011B4FC[];
void func_80105D04(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011B4FC[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105D40);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105EC8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80105F90);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106058);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106120);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801061CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801062CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801063D8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801064E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106618);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106760);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106848);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801068EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801069BC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106AA0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106B70);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80106EE4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010702C);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107330);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107478);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107498);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801074B8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010761C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010787C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801078F0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107970);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107AA4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107AEC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107C38);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80107EF8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108040);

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

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010837C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801084C4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801084E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108504);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108668);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108864);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108998);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108A28);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108B28);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80108BD4);

extern u32 D_8011B954[];
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B954[arg2];
}

extern u32 D_8011B978[];
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B978[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801091EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109334);

extern u32 D_8011BA68[];
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011BA68[arg2];
}

extern u32 D_8011BA90[];
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011BA90[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010976C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801098B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801098D4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801098F4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109A58);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109CA4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109D18);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109E5C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109F28);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80109FD4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A04C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A168);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A1B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A364);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A3A8);

extern u32 D_8011BCD4[];

void func_8010A4F4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BCD4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A530);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A6D0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A7E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A884);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010A9CC);

extern u32 D_8011BD08[];

void func_8010AB3C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BD08[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010AB78);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010AC6C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010AE0C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010AF08);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B094);

extern u32 D_8011BD1C[];

void func_8010B0F4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011BD1C[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B130);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B190);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B224);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B290);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B300);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B3B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B420);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B458);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B520);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B58C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B5DC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B68C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B7A4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010B968);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010BA40);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010BC00);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010BC84);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010BE04);

void func_8010BEF0(u8 *arg0) {
    func_8010B7A4(arg0);
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010BF20);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C014);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C0C0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C1C4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C30C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C36C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C6A0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C6DC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C880);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010C994);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010CC54);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010CE88);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010D04C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010D2CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010D534);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010D6EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010D908);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010DA94);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010DD10);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010E164);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010E514);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010E660);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010E7F8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010E924);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010EA58);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010EBC0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010ECD4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010EE0C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010EFC8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F0D8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F23C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F35C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F41C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F4D4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F520);

void func_8010F5D0(u8 *arg0) {
    func_80032538(arg0);
    func_800334C4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F600);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F724);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F7DC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F944);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010F9C8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010FA14);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010FAA0);

extern u32 D_8011C0E0[];

void func_8010FAE0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C0E0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010FB1C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8010FEC4);

void func_8011033C(void) {}

void func_80110344(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

void func_80110368(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_80110398(void) {}

void func_801103A0(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

void func_801103F4(void *arg0) {
    func_8011058C(arg0);
}

void func_80110414(void *arg0) {
    func_8011058C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110434);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801104DC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011058C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801105F8);

extern u32 D_8011C104[];
void func_801106D8(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8011C104[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110774);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110938);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110BA0);

void func_80110C0C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_80110C4C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_8011C128[];

void func_80110C7C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C128[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110CB8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110DAC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80110E58);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111298);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011134C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011142C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801114E4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111780);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111A7C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111AB8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111D54);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111E80);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111F2C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80111FCC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801121CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80112748);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80112874);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801128C4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80112CCC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80112E44);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80112F88);

extern u32 D_8011C250[];

void func_80113088(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011C250[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801130C4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113234);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011338C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113528);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801136C4);

extern u32 D_8011C288[];

void func_8011381C(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011C288[arg0->f3])(arg0);
}

extern u32 D_8011C290[];

void func_80113858(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C290[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113894);

void func_80113A70(StgRec *arg0) {
    u32 temp_v0;

    temp_v0 = arg0->f28 - 1;
    arg0->f28 = temp_v0;
    if (temp_v0 == 0) {
        arg0->f08 = 2;
        arg0->f28 = 4;
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113A9C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113AF4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113BA4);

extern u32 D_8011C2B0[];

void func_80113BE0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C2B0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113C1C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113C84);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113EC8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80113FBC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114060);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114250);

extern u32 D_8011C588[];

void func_80114374(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C588[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801143B0);

s32 func_801146A8(void);
void func_801144B4(StgRec *);
void func_8011444C(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801146A8()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_801144B4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801144B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801146A8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011475C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114854);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801148E0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801149C0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114AA0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114B80);

void func_80114D30(void) {}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114D38);

extern u32 D_8011C620[];

void func_80114D94(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C620[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114DD0);

extern u32 D_8011C63C[];

void func_80114EC4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011C63C[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80114F00);

void func_80115014(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80115034);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80115274);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801153D0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011552C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80115780);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80115A24);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80115C24);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011606C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801161C8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80116510);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801166C8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80116900);

extern u32 D_8011C648[];

void func_80116930(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011C648[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011696C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80116A64);

extern u32 D_80121230[];

void func_80116AC8(StgRec *arg0) {
    PS1_FN(StgFn, D_80121230[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80116B04);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80116D94);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80116E28);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117058);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801170D4);

u8 *func_8001EAE8(u8 *arg0);

void func_80117A40(s32 arg0, s32 arg1);

extern u8 D_800BBA90;
extern u8 D_800B51B0[];
extern u8 D_80121278[];

void func_80117264(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_800BBA90 = 0;
        D_800B51B0[0] &= 0xFD;
        func_8001EAE8(D_80121278);
        func_80117A40(0, 2);
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801172C0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801172F4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117370);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801173C4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117420);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011748C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801175B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117648);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801176A8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117740);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801177F0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117830);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801178EC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117948);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801179C0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117A40);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117AA4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117B08);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117BEC);

extern u32 D_80121A38[];

void func_80117CB0(StgRec *arg0) {
    PS1_FN(StgFn, D_80121A38[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117CEC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80117EFC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801180B4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118310);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118340);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801184CC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118578);

void func_8011864C(void) {}

void func_80118654(void) {}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011865C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118818);

void func_801188B0(void) {}

void func_801188B8(void) {}

void func_801188C0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8001EAE8(D_80121AA8);
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801188F8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011892C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011896C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801189F0);

extern u8 D_80122B82;
extern u8 D_80122B81;
extern u8 D_80122B80;
extern u32 D_80121FBC[];
extern u32 D_80122B78;
void func_80118B44(s32 arg0) {
    u32 *p = &D_80121FBC[arg0];

    D_80122B82 = 0;
    D_80122B81 = 0;
    D_80122B80 = 0;
    D_80122B78 = *p;
}

extern u8 D_80122B85;
extern u8 D_80122B84;
extern u8 D_80122B83;
extern u32 D_80121FCC[];
extern u32 D_80122B7C;
void func_80118B7C(s32 arg0) {
    u32 *p = &D_80121FCC[arg0];

    D_80122B85 = 0;
    D_80122B84 = 0;
    D_80122B83 = 0;
    D_80122B7C = *p;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118BB4);

extern u32 D_80121FDC[];

void func_80118C94(StgRec *arg0) {
    PS1_FN(StgFn, D_80121FDC[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118CD0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80118EC0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119068);

void func_801192B4(void) {}

void func_801192BC(void) {}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801192C4);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119398);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119444);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119474);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011961C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_801196A8);

void func_80119700(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8001EAE8(D_80122074);
    }
}

void func_80119738(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8001EAE8(D_80122060);
    }
}

void func_80119770(void) {}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119778);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119838);

extern u8 D_80122B8A;
extern u8 D_80122B89;
extern u8 D_80122B88;
extern u32 D_801226AC[];
extern u32 D_80122B90;
void func_801198BC(s32 arg0) {
    u32 *p = &D_801226AC[arg0];

    D_80122B8A = 0;
    D_80122B89 = 0;
    D_80122B88 = 0;
    D_80122B90 = *p;
}

extern u8 D_80122B8D;
extern u8 D_80122B8C;
extern u8 D_80122B8B;
extern u32 D_801226D0[];
extern u32 D_80122B94;
void func_801198F4(s32 arg0) {
    u32 *p = &D_801226D0[arg0];

    D_80122B8D = 0;
    D_80122B8C = 0;
    D_80122B8B = 0;
    D_80122B94 = *p;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011992C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119A14);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119A78);

void func_80119BD4(void) {}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119BDC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119D28);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119DE8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80119EB8);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011A030);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011A210);

void func_8011A2F4(void) {}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011A2FC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011A44C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_8011A574);

extern u32 D_80122A7C[];

void func_8011A710(StgRec *arg0) {
    PS1_FN(StgFn, D_80122A7C[arg0->f04])(arg0);
}
