#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"

void func_8010D718(u8 *);

s32 func_8001DA58(u32 arg0);

void func_80031988(u8 *arg0);

s16 func_8010B82C(StgRec *, s32);

void func_80053A30(void);
void func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_80101B84(void *arg0);


void func_800319F4(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

extern u8 D_8011607C[];
extern u8 D_8011621C[];
extern u8 D_80116264[];
extern u8 D_801162B4[];
extern u8 D_80116304[];
extern u8 D_8011638C[];
void func_801002E8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011607C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011621C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80116264);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801162B4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80116304);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011638C);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100350);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801004D8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010051C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801005BC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100664);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801006DC);

void func_801007D0(void) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100800(void) {}

void func_8001DF10(void *);
extern u8 D_80117294[];

void func_80100808(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80117294);
        arg0->f04 = 0xFF;
    }
}

void func_80100988(void);
void func_8001DF10(void *);

extern s32 D_8011729C;

void func_80100854(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(&D_8011729C);
        func_80100988();
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801008A8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100920);

s32 func_80100968(void) {
    func_8001DA8C(0x1FF);
    return 0;
}

void func_8001DCD0(u32 arg0);

void func_80100988(void) {
    s32 var_s0;

    var_s0 = 0x621;
    do {
        func_8001DCD0(var_s0 & 0xFFFF);
        var_s0 += 1;
    } while ((u32) (var_s0 & 0xFFFF) < 0x63BU);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801009C8);

extern u32 D_80117500[];

void func_80100B70(StgRec *arg0) {
    PS1_FN(StgFn, D_80117500[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100BAC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100CA0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100DDC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80100FA4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010103C);

void func_80101174(StgRec *);
void func_801011FC(StgRec *);

void func_80101134(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80101174(arg0);
    } else {
        func_801011FC(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101174);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801011FC);

void func_8010127C(StgRec *);
void func_801012E8(StgRec *);

void func_8010123C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010127C(arg0);
    } else {
        func_801012E8(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010127C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801012E8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010150C);

void func_8010160C(void) {}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101614);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101704);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801017DC);

void func_8010185C(StgRec *);
void func_801018E4(StgRec *);

void func_8010181C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010185C(arg0);
    } else {
        func_801018E4(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010185C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801018E4);

extern u32 D_80117534[];

void func_80101938(StgRec *arg0) {
    PS1_FN(StgFn, D_80117534[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101974);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101A84);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101ADC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101B28);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101B84);

void func_80101BD8(u8 *arg0) {
    /* PS1-layout: halfword at +0x516 of an unidentified record */
    *(s16 *)(arg0 + 0x516) = 0;
    func_80101B84(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101BF8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101C4C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101C94);

void func_80101D1C(u8 *arg0) {
    func_8003187C(arg0);
}

extern u32 D_80117540[];

void func_80101D3C(StgRec *arg0) {
    PS1_FN(StgFn, D_80117540[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101D78);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101E4C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101F30);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101F60);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102088);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102280);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801024F4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102600);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102894);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801029E0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102C7C);

void func_80102D70(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_80102DC8(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_80117590[];

void func_80102E04(StgRec *arg0) {
    PS1_FN(StgFn, D_80117590[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102E40);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010310C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103368);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103580);

void func_80103798(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_801175AC[];

void func_801037B8(StgRec *arg0) {
    PS1_FN(StgFn, D_801175AC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801037F4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801038A0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103A4C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103AFC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103B44);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103C20);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103D2C);

void func_80103DF4(StgRec *);
void func_80103E30(StgRec *);

void func_80103DB4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80103DF4(arg0);
    } else {
        func_80103E30(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103DF4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103E30);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103EFC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103F4C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103FAC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010405C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104104);

void func_801041CC(StgRec *);
void func_80104240(StgRec *);

void func_8010418C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_801041CC(arg0);
    } else {
        func_80104240(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801041CC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104240);

void func_801043A8(StgRec *);
void func_80104470(StgRec *);

void func_80104368(StgRec *arg0) {
    if (arg0->state == 0) {
        func_801043A8(arg0);
    } else {
        func_80104470(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801043A8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104470);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801044F8);

void func_801045F8(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_80117630[];

void func_80104618(StgRec *arg0) {
    PS1_FN(StgFn, D_80117630[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104654);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801048E4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104948);

void func_80104A2C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104A80);

extern u32 D_80117660[];

void func_80104AF0(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80117660[arg0->f3])(arg0);
}

extern u32 D_80117664[];

void func_80104B2C(StgRec *arg0) {
    PS1_FN(StgFn, D_80117664[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104B68);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104C9C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104F10);

extern u32 D_80117670[];

void func_80104F54(StgRec *arg0) {
    PS1_FN(StgFn, D_80117670[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80104F90);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80105088);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80105548);

extern u32 D_80117720[];

void func_801059E4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80117720[arg0->f3])(arg0);
}

extern u32 D_80117740[];

void func_80105A20(StgRec *arg0) {
    PS1_FN(StgFn, D_80117740[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80105A5C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80105E98);

void func_80105EF4(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80105F14);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106248);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106408);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801066AC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106834);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010688C);

extern u32 D_80117764[];

void func_801068E4(StgRec *arg0) {
    PS1_FN(StgFn, D_80117764[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106920);

extern u32 D_80117770[];

void func_801069B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80117770[arg0->f09])(arg0);
}

void func_801069F4(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106A14);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106A9C);

extern u32 D_80117764[];

void func_80106DD4(StgRec *arg0) {
    PS1_FN(StgFn, D_80117764[arg0->f08])(arg0);
}

void func_80106E10(void) {}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106E18);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106E8C);

extern u32 D_80117784[];

void func_80106F6C(StgRec *arg0) {
    PS1_FN(StgFn, D_80117784[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80106FA8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801070D8);

void func_8010710C(void) {}

void func_80107114(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80107134(void) {}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010713C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801071C4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107248);

void func_80107318(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80107338(void) {}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107340);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107410);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107480);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010750C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107640);

void func_801078B4(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801078D4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801079DC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107A38);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107B1C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107C48);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107D40);

extern u32 D_80117838[];

void func_80107DA0(StgRec *arg0) {
    PS1_FN(StgFn, D_80117838[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80107DDC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108090);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010834C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108530);

void func_80108824(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108840);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801088B4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108978);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108AA4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108B44);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108B70);

extern u32 D_80118208[];

void func_80108F14(StgRec *arg0) {
    PS1_FN(StgFn, D_80118208[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80108F50);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80109110);

void func_801092CC(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80118238[];

void func_801092EC(StgRec *arg0) {
    PS1_FN(StgFn, D_80118238[arg0->state])(arg0);
}

extern u8 D_80118248[][16];
s32 func_8010B7DC(s32);
void func_80109328(StgRec *arg0) {
    u8 *row = D_80118248[arg0->f0E & 3];

    arg0->fAC = func_8010B7DC(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010B73C(s32);

void func_80109398(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010B73C(arg0->f02);
        arg0->state++;
    }
}

void func_8010940C(StgRec *arg0) {
    if (arg0->f350 == 0 || --arg0->f350 == 0) {
        if (arg0->fA7 < 0) {
            if (arg0->f02 == 0x49) {
                arg0->fAC = 9;
                arg0->state++;
            } else {
                arg0->state = 0;
            }
        }
    }
}

void func_80109474(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80118288[];

void func_80109490(StgRec *arg0) {
    PS1_FN(StgFn, D_80118288[arg0->state])(arg0);
}

s16 func_8010B82C(StgRec *, s32);

void func_801094CC(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010B82C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_801182F4[][16];
extern u8 D_801182B4[];
s32 func_8010B7EC(u8);
extern u8 D_80118314[];
void func_80109524(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_801182F4[0];
    u8 *idx = D_801182B4 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010B7EC(arg0->f02);
        arg0->f44 = func_8010B82C(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010B7DC(arg0->f02);
        row = D_801182F4[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010B7EC(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80118314;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
u8 func_8010B87C(StgRec *, s32, s32);
void func_80109688(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_8010B87C(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010B7DC(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_8010976C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80109794(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80109810(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010B7DC(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010B73C(s32);

void func_8010988C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010B73C(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010B7EC(u8);
void func_801098F0(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010B7DC(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010B7EC(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_801099D8(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    if (delta == 0) {
        arg0->state = 1;
        if (arg0->f35C != 0) {
            arg0->pos = arg0->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            arg0->f56 = arg0->f352;
        }
        arg0->f35C = 1 - arg0->f35C;
    }
}

u8 func_8010B87C(StgRec *, s32, s32);
s32 func_8010B7EC(u8);
void func_80109A94(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010B87C(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010B7EC(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010B7EC(u8);

void func_80109B38(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010B7EC(arg0->f02);
    }
}

extern u32 D_80118324[];

void func_80109B7C(StgRec *arg0) {
    PS1_FN(StgFn, D_80118324[arg0->state])(arg0);
}

void func_80109BB8(StgRec *arg0) {
    u8 state = arg0->state;
    u8 e = arg0->f0E;
    s16 v;
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f362 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    state++;
    v = e << 3;
    arg0->f366 = v;
    arg0->f360 = v;
    arg0->state = state;
}

extern u8 D_80118350[][16];
extern u8 D_80118340[];
void func_80109BEC(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80118350[0];
    u8 sel = D_80118340[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_8010B82C(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_8010B82C(arg0, 1);
            arg0->fAC = func_8010B7EC(arg0->f02);
        }
        row = D_80118350[0];
        break;
    case 1:
        arg0->fAC = func_8010B7DC(arg0->f02);
        row = D_80118350[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010B7EC(arg0->f02);
        row = D_80118350[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80109D58);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80109F2C);

void func_8010A05C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010A084(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if (delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

u8 func_8010B87C(StgRec *, s32, s32);
void func_8010A12C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010B87C(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010B7EC(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80118380[];

void func_8010A1B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80118380[arg0->state])(arg0);
}

void func_8010A1F4(StgRec *arg0) {
    arg0->f44 = func_8010B82C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010A250);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010A478);

void func_8010A618(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
void func_8010A640(StgRec *arg0) {
    if (func_8010B87C(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010B7DC(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_8010A6E8(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_8010A74C(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010B7EC(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_801183EC[];

void func_8010A79C(StgRec *arg0) {
    PS1_FN(StgFn, D_801183EC[arg0->sub.cnt])(arg0);
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
void func_80063BC8(s32, s32, s32, s32);
void func_8010A7D8(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010B7DC(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51B0[];
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_8010A8C4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010B73C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010B7DC(arg0->f02);
    }
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern s8 D_800987B0;
void func_8010A998(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010B7DC(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010B7DC(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010AA3C);

u8 func_8010AA3C(StgRec *);
void func_8010AAC0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010AA3C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801183FC[];

void func_8010AB84(StgRec *arg0) {
    PS1_FN(StgFn, D_801183FC[arg0->sub.cnt])(arg0);
}

void func_8010ABC0(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010B7DC(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010ACAC(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010B73C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010B7DC(arg0->f02);
    }
}

void func_8010AD80(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010AA3C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80118408[];

void func_8010AE44(StgRec *arg0) {
    PS1_FN(StgFn, D_80118408[arg0->sub.cnt])(arg0);
}

void func_8010AE80(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_8010B87C(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010B7DC(arg0->f02);
        sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0;

void func_8010AFD4(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0 == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            arg0->fAC = 5;
        } else {
            arg0->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_8010B7DC(s32);

void func_8010B024(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010B7DC(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80118420[];

void func_8010B088(StgRec *arg0) {
    PS1_FN(StgFn, D_80118420[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010B0C4);

extern u8 D_800B51B0[];
u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_8010B224(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010B2AC(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010B7DC(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_8010B364(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B3BC(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl[0] |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_80118434[];

void func_8010B490(StgRec *arg0) {
    PS1_FN(StgFn, D_80118434[arg0->sub.cnt])(arg0);
}

void func_8010B4CC(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
void func_8010B5B4(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_8010B634(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010B7DC(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_8010B6D4(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &arg0->sub;
    if (obj == arg0) {
        if (obj->f02 == 0x34) {
            obj->f09 = 6;
        } else if (obj->f02 == 0x11) {
            obj->f09 = 7;
        } else if (obj->f02 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

s32 func_8010B73C(s32 arg0) {
    switch (arg0 & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

s32 func_8010B7DC(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010B7EC(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8011818C[];

s16 func_8010B82C(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8011818C[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010B87C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010B924);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010B9F0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010BB8C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010BFC4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C0DC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C23C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C2AC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C388);

void func_8010C400(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C420);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C46C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C504);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C56C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C64C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C764);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010C93C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010CAD4);

void func_8010D3E8(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D408);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D4C4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D5B0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D718);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D7A0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D804);

void func_8010D85C(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D88C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D928);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010D9F8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010DA34);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010DB44);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010DB94);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010DC5C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010DDCC);

void func_8010DEC0(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010DEF4);

extern u32 D_801184E4[];

void func_8010E048(StgRec *arg0) {
    PS1_FN(StgFn, D_801184E4[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E084);

void func_8010E12C(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_8010E148(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_8010E170(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E1A8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E244);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E30C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E3F8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E504);

void func_8010E6E8(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E730);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E7CC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010E83C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EB10);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EB98);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EC98);

void func_8010ED4C(u8 *arg0) {
    func_8010D718(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010ED8C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EDF4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EEAC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EF4C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010EFD4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F310);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F4A0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F588);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F61C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F658);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F6E8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F7B8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F8BC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F8E4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F928);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010F9D0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FA04);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FA48);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FA74);

extern u32 D_80118570[];

void func_8010FB74(StgRec *arg0) {
    PS1_FN(StgFn, D_80118570[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FBB0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FBF8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FD0C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FE28);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FEF4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010FFF8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80110070);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801102D4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801103DC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80110408);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011043C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801105BC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011070C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80110870);

void func_801109F0(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80110A10);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80110D6C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80110E1C);

void func_80110FF4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111004);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111230);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111474);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801114F0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801115A8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111634);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801116A4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111814);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801119CC);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111B50);

void func_80111E70(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111E90);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80111F88);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112180);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112348);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112638);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112850);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112A54);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112B64);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112D7C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80112F78);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011305C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801131F8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011341C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801134E4);

extern u8 D_80118D42;
extern u8 D_80118D40;
extern s8 D_80118D41;
extern u32 D_801186E0[];
extern u32 D_80118D38;
void func_80113758(s32 arg0) {
    u32 *p = &D_801186E0[arg0];

    D_80118D42 = 0;
    D_80118D40 = 0;
    D_80118D41 = -1;
    D_80118D38 = *p;
}

extern u8 D_80118D45;
extern u8 D_80118D43;
extern s8 D_80118D44;
extern u32 D_801186F0[];
extern u32 D_80118D3C;
void func_80113794(s32 arg0) {
    u32 *p = &D_801186F0[arg0];

    D_80118D45 = 0;
    D_80118D43 = 0;
    D_80118D44 = -1;
    D_80118D3C = *p;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801137D0);

void func_801138B8(void) {}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801138C0);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80113910);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80113958);

void func_801139A8(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801139E8);

extern u32 D_801189D4[];

void func_80113C58(StgRec *arg0) {
    PS1_FN(StgFn, D_801189D4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80113C94);

s32 func_80113F8C(void);
void func_80113D98(StgRec *);
void func_80113D30(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80113F8C()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80113D98(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80113D98);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80113F8C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114040);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114088);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114138);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011417C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801142D4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801144F4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011459C);

extern u32 D_80118C34[];

void func_80114620(StgRec *arg0) {
    PS1_FN(StgFn, D_80118C34[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8011465C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114748);

extern u32 D_80118C3C[];

void func_80114960(StgRec *arg0) {
    PS1_FN(StgFn, D_80118C3C[arg0->f08])(arg0);
}

void func_8011499C(StgRec *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801149A8);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801149E4);

extern u32 D_80118C48[];

void func_80114B8C(StgRec *arg0) {
    PS1_FN(StgFn, D_80118C48[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114BC8);

extern u32 D_80118C60[];

void func_80114CF0(StgRec *arg0) {
    PS1_FN(StgFn, D_80118C60[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114D2C);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114E98);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80114F98);

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);

extern u8 D_80098788;

void func_80115060(StgRec *arg0) {
    if (D_80098788 == 0) {
        func_8001A008(0x31, 0, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}


void func_801150B0(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f08 = 2;
    }
}

void func_801150D4(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_801150F4);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80115268);
