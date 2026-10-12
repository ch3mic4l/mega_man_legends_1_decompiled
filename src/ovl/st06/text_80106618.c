#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
void func_800322A8(u8 *, s32, s32);
s32 func_8001DE84(void);
void func_8001F070(void);
void func_80115E04(StgRec *);
s16 func_8010BC60(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
void func_8002F9C4(u8 *arg0, u8 *arg1);
extern s8 D_800C1B10;
void func_8011C060(void *arg0);
void func_8001F158(void);
void func_8001EC0C(void);
void func_800318D8(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_80121BD8[];
extern u8 D_80121D14[];
extern u8 D_80121D4C[];
extern u8 D_80121E0C[];
extern u8 D_80121E40[];
extern u8 D_80121E64[];
void func_801004B4(void);
extern TitleCtl D_800989F8;
typedef s32 TitleFnR(TitleCtl *);
extern s8 D_800C1B61[];
extern s8 D_800C1B62;
extern u32 D_80122610[];
extern u32 D_80122650[];
void func_80100764(void);
void func_801010E4(u8 *);
void func_8001DA8C(u32);
extern u8 D_8012271C[];
void func_80100928(TitleCtl *h);
void func_80100ADC(TitleCtl *h);
s32 func_80048E18();
void func_8010214C();
void func_80102288();
extern s32 D_80122668;
void func_80100B38(TitleCtl *h);
extern s32 D_80122678;
void func_80100CE8(TitleCtl *h);
void func_80100D78(TitleCtl *h);
extern s32 D_80122680;
void func_80100D94(TitleCtl *h);
void func_80100E24(TitleCtl *h);
void func_80100EB4(TitleCtl *h);
void func_80100F44(TitleCtl *h);
s32 func_80100FD4(TitleCtl *h);
void func_801011D8(s32 *arg0);
extern s32 D_80122688;
s32 func_80101084(TitleCtl *arg0);
s32 func_801010C4(TitleCtl *arg0);
u8 *func_80031418(void);
extern u32 D_8012BEC8;
extern u32 D_8012BECC;
void func_80101294(void);
void func_8010130C(void);
void func_80101470(void);
void func_801012CC(StgRec *arg0);
void func_80101A38(StgHdlRec *arg0);
void func_8001DCD0(u32);
extern u32 D_8012BE98;
void func_8010205C(StgRec *arg0);
void func_80102124(StgHdlRec *arg0);
extern s32 D_801228A4;
void func_80102238(void);
extern u8 D_8012B990[];
extern u32 D_80123188[];
void func_80102388(s32 arg0, s32 arg1);
void func_801023D0(s32 arg0);
extern u32 D_801231D4[];
void func_80102430(StgRec *arg0);
void func_8010263C(StgRec *arg0);
void func_80102878(StgHdlRec *arg0);
void func_80102898(StgHdlRec *arg0);
extern u16 D_800B52D4;
extern u16 D_800C0F96[];
void func_801028B8(StgHdlRec *h);
extern u32 D_80123490[];
void func_80102A34(StgRec *arg0);
s32 func_80042238(u8 *);
void func_80102A70(StgRec *r);
void func_80102C5C(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
extern s8 D_800A395C;
void func_80102CE8(StgRec *arg0);
void func_80102EB8(StgRec *arg0);
void func_8003A264(void);
s32 func_801188E4(StgRec *);
void func_80102F5C(StgRec *arg0);
void func_8010313C(StgRec *arg0);
void func_80103164(StgRec *arg0);
void func_801031C4(StgRec *arg0);
void func_80103238(StgHdlRec *arg0);
void func_80103240(StgHdlRec *h);
void func_80103280(StgHdlRec *h);
void func_80017C30(u32);
void func_80103304(StgHdlRec *h);
void func_80103384(void);
void func_8002EE90(s32 a, s32 b);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern u32 D_800BC7F0;
extern u8 D_80123944[], D_801239C0[];
void func_8010338C(StgRec *arg0);
void func_801033F8(StgHdlRec *arg0);
extern u32 D_801239E8[];
void func_80103710(StgRec *arg0);
void func_80017C30(u32 arg0);
void func_80103904(StgRec *r);
extern s16 D_80098A72;
extern s8 D_800C356C;
extern u8 D_800BBA90[];
void func_80103ED0(s8 arg0);
void func_80103998(StgRec *arg0);
void func_80103A84(StgHdlRec *arg0);
u8 *func_8001EAE8(u8 *rec);
extern u8 D_80123A08[];
void func_80103A8C(StgHdlRec *h);
void func_80103B0C(StgHdlRec *h);
void func_80103BDC(StgHdlRec *arg0);
void func_80103BE4(StgHdlRec *h);
extern u8 D_800BBAB0[0x38 * 5]; /* the title records at D_800BBA90 + 0x20 (0x38-byte stride, PS1-layout): the walk writes halfwords at +0 and +2 of records 1..4 */
extern u8 D_800BBAB2[0x38 * 5]; /* the same records at +0x22 */
extern u8 D_80123A1C;
extern u8 D_80123EF6[6]; /* byte, halfword at +2, halfword at +4 */
void func_80103C34(StgHdlRec *h);
void func_80103CD8(StgHdlRec *h);
void func_80103DC0(StgHdlRec *arg0);
void func_80103DC8(StgHdlRec *h);
void func_80103DF4(StgHdlRec *h);
void func_80103E20(StgHdlRec *h);
void func_80103EA4(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_80103F34(StgHdlRec *arg0);
extern u8 D_800B55F8;
extern u32 D_80098A58;
void func_80103F3C(StgHdlRec *h);
void func_80103F98(StgHdlRec *h);
void func_801043F4(StgHdlRec *arg0);
void func_801045AC(StgHdlRec *arg0);
void func_8010478C(StgHdlRec *h);
void func_8010483C(StgHdlRec *h);
void func_801048C4(StgHdlRec *h);
void func_80104D20(StgHdlRec *arg0);
void func_80104D28(StgHdlRec *h);
void func_80104D84(StgHdlRec *h);
void func_80104FE8(StgHdlRec *h);
void func_80105070(StgHdlRec *h);
void func_801052E8(StgHdlRec *arg0);
void func_801054A0(void);
void func_80105680(StgRec *arg0);
void func_80105730(StgRec *arg0);
void func_801057B8(StgRec *arg0);
void func_80105C14(void);
void func_80105C34(void);
void func_8001E390(s32 arg0);
extern s32 D_80123F74;
extern s32 D_8012411C;
extern s32 D_801242C4;
extern s32 D_80124374;
void func_80105C3C(StgRec *arg0);
void func_80105CE0(StgHdlRec *arg0);
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_80106618);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_80106720);

extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F2;

void func_80106780(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E0 = 0xFE3E0000;
        D_800B55D8 = 0;
        D_800B55DC = 0;
        D_800B55F2 = 0x800;
    }
}

void func_801067BC(StgHdlRec *arg0) {}

void func_801067C4(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_801067CC);

void func_8010687C(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

void func_8001D974(void);
void func_8001E3F0(s16);
void func_80053AA4(s32);
void func_80106720(u8 *);
void func_801067CC(StgHdlRec *);
extern s8 D_800989FD;

void func_801068BC(StgHdlRec *arg0) {
    switch (arg0->pad0[4]) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_801067CC(arg0);
            func_8001EC0C();
            arg0->pad0[4] += 1;
        }
        break;
    case 1:
    case 2:
        arg0->pad0[4] += 1;
        break;
    case 3:
        if (*PS1_P(u8, arg0->fA4) == 0xFF) {
            arg0->pad0[4] += 1;
        }
        if (func_8001DE84() != 0) {
            arg0->pad0[4] = 0xA;
        }
        /* fallthrough */
    case 4:
        func_8010687C(arg0);
        func_80106720(D_800B51B0);
        func_8001EC0C();
        func_8001F070();
        if (arg0->pad0[4] == 4) {
            arg0->pad0[4] = 0xB;
        }
        break;
    case 10:
        func_80053AA4(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        func_80039820();
        func_8001DA8C(0x52BU);
        arg0->pad0[4] += 1;
        break;
    case 11:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        func_8003A264();
        D_800989FD = 1;
        arg0->pad0[0] = 0;
        func_8001E3F0(0x16);
        func_8001D974();
        break;
    }
}

void func_80106A44(s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
    D_800C356C = 1;
    D_800C356E = 6;
    D_800C3571 = 0xA;
    D_800C356F = 0;
    D_800C3560 = arg0;
    D_800C3562 = arg1;
    D_800C3564 = arg2;
    D_800C356A = arg3;
    D_800C356D = 0;
    D_800C3570 = 2;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_80106AAC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_80106B98);

void func_80039E50();
extern u8 D_8012BA00;

void func_80039E50(void);
extern u8 D_8012BA00;

void func_80107418(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    s8 *temp_s0;

    switch (arg0[5]) {
    case 0:
        func_80106A44(0x1A9, -0x301, 0x1940, 0x800);
        arg0[5] = arg0[5] + 1;
        break;
    case 1:
        temp_s0 = &D_800C356C;
        if (*temp_s0 == 2) {
            if (D_8012BA00 != 0) {
                func_80039E50();
            }
            *temp_s0 = *temp_s0 + 1;
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            arg0[0] = 0;
        }
        break;
    }
}

extern u32 D_801245F0[];

void func_801074F0(StgRec *arg0) {
    PS1_FN(StgFn, D_801245F0[arg0->f04])(arg0);
}

void func_8010752C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8001DCD0(((StgRec *)h)->f06 + 0x243);
        func_80053A08(0, 0x49);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_801075A0);

void func_8010772C(StgHdlRec *h) {
    if (D_80098A72 == 0) {
        ((StgRec *)h)->state = 1;
        func_8001F158();
    }
}

void func_8010775C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        func_80053A08(0, 0x4A);
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0E = 8; /* PS1-layout */
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0D = 1; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
    }
}

extern u32 D_80098A58;

void func_801077EC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (arg0->f10 >= 0xB6)) {
        func_8001F158();
    }
}

s32 func_80107DB0(void);

void func_80107834(StgHdlRec *h) {
    u8 *rec;

    rec = (u8 *)(StgRec *)h; /* PS1-layout: rec[6] indexes the word table at 0x24 */
    if (((StgRec *)h)->f10 == 1) {
        if ((s8)func_80107DB0() != -1) {
            func_80053A08(0, 0x4B);
            PS1_P(StgRec, *(u32 *)((rec[6] * 4) + rec + 0x24))->f0E = 8;
            PS1_P(StgRec, *(u32 *)((rec[6] * 4) + rec + 0x24))->f0D = 1;
            return;
        }
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        ((StgRec *)h)->f04 = 4;
        return;
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

void func_8001F1DC(void);
u8 *func_8001EAE8(u8 *rec);
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F2;
extern u8 D_801245FC[];
extern u8 D_80124600[];
extern u8 D_80124604[];
extern u8 D_80124608[];
extern u8 D_80124634[];
extern u32 D_801247D8[];
extern u8 D_801247F4[];

void func_80107908(StgHdlRec *arg0) {
    u8 temp_v0;

    if (D_80098A72 == 0) {
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + ((StgRec *)arg0)->f06 * 4))); /* PS1-layout */
        temp_v0 = func_80107DB0();
        ((StgRec *)arg0)->f06 = temp_v0;
        func_8001EAE8(D_80124634 + (temp_v0 & 0xFF) * 0x14);
        D_800B55E8 = (s16) *(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4));
        D_800B55EA = (s16) *(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4));
        D_800B55EC = (s16) *(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4));
        D_800B55D8 = (s32)((u32)*(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55DC = (s32)((u32)*(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55E0 = (s32)((u32)*(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55F2 = (s16) *(s32 *)(D_80124608 + (((StgRec *)arg0)->f06 << 4));
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = D_801247D8[((StgRec *)arg0)->f06];
        func_80017C30(1U);
        ((StgRec *)arg0)->f04 = 3;
        ((StgRec *)arg0)->f08 = 1;
        ((StgRec *)arg0)->f10 = 0;
        ((StgRec *)arg0)->f09 = 0;
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801247F4);
        func_8001DCD0(((StgRec *)arg0)->f06 + 0x243);
    }
}

void func_80107AE8(void) {}

s32 func_80107DB0(void);
void func_80107E08(StgRec *arg0);
extern u32 D_801247E4[];

void func_80107AF0(StgRec *arg0) {
    ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801247E4);
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)&arg0->f0C = 0; /* PS1-layout: a word over f0C..f0F */
    arg0->f07 = 0;
    arg0->state = 0;
    func_8002EE90(0x56, 5);
    arg0->f06 = func_80107DB0();
    func_80107E08(arg0);
}

void func_80107B54(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
