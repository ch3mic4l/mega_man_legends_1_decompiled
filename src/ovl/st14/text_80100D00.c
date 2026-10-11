#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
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
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80100D00", func_80100D00);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80100D00", func_80100EF0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80100D00", func_80100F7C);

void func_80101024(StgRec *arg0) {
    StgRec *temp_a0;

    temp_a0 = PS1_P(StgRec, arg0->f24);
    switch (arg0->f10) {
    case 0xEB:
        temp_a0->f09 = 1;
        temp_a0->f0D = 0;
        temp_a0->f0E = 0;
        return;
    case 0x14F:
        temp_a0->f0D++;
        temp_a0->f0E++;
        return;
    case 0x163:
        temp_a0->f09 = 2;
        temp_a0->state = 0;
        return;
    }
}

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

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80100D00", func_801010F4);

extern u32 D_80115414[];

void func_80101198(StgRec *arg0) {
    PS1_FN(StgFn, D_80115414[arg0->f08])(arg0);
}
