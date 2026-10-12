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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80103438);

extern u32 D_801239E8[];

void func_80103710(StgRec *arg0) {
    PS1_FN(StgFn, D_801239E8[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_8010374C);

void func_80017C30(u32 arg0);
void func_8001EC0C(void);

void func_80103904(StgRec *r) {
    u32 var_a0;

    if (r->f08 == 0xFF) {
        var_a0 = 0x14;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])((StgHdlRec *)r);
        if (func_8001DE84() == 0 && r->state != 1) {
            goto skip_reset;
        }
        var_a0 = 8;
    }
    func_80017C30(var_a0);
    r->f05 = 0;
    r->f04 = (u8) (r->f04 + 1);
skip_reset:
    func_8001EC0C();
    func_8001F070();
}

extern s16 D_80098A72;
extern s8 D_800C356C;
extern u8 D_800BBA90[];
void func_80103ED0(s8 arg0);

void func_80103998(StgRec *arg0) {
    u8 temp_v1;

    if (D_80098A72 == 0) {
        temp_v1 = arg0->f05;
        switch (temp_v1) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            func_8002EE90(0x7E, 0x80);
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            func_80103ED0(2);
            D_800C356C = 2;
            arg0->f05 = arg0->f05 + 1;
            break;
        case 1:
            D_800BBA90[0] |= 3;
            arg0->f00 = 0;
            break;
        }
    }
    if (arg0->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

void func_80103A84(StgHdlRec *arg0) {}

u8 *func_8001EAE8(u8 *rec);
void func_80031824(u8 *arg0);
void func_80103ED0(s8 arg0);
extern u8 D_800BBA90[];
extern u8 D_80123A08[];

void func_80103A8C(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        D_800BBA90[0] = 0;
        func_80031824(PS1_P(u8, ((StgRec *)h)->f24));
        func_8001EAE8(D_80123A08);
        func_80103ED0(3);
    }
    if (((StgRec *)h)->f10 == 1) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
    }
}

void func_80103B0C(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        ((StgRec *)h)->f05 = 0;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x32) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x78) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 3;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x1C2) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 4;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80103B98);

void func_80103BDC(StgHdlRec *arg0) {}

void func_80103BE4(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 6;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 7;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
}

extern u8 D_800BBAB0[0x38 * 5]; /* the title records at D_800BBA90 + 0x20 (0x38-byte stride, PS1-layout): the walk writes halfwords at +0 and +2 of records 1..4 */
extern u8 D_800BBAB2[0x38 * 5]; /* the same records at +0x22 */
extern u8 D_80123A1C;
extern u8 D_80123EF6[6]; /* byte, halfword at +2, halfword at +4 */

void func_80103C34(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 idx;
    s32 n;
    u8 *src;
    StgRec *obj;

    if (arg0->f10 == 0) {
        func_8001EAE8(&D_80123A1C);
        n = 1;
        src = D_80123EF6;
        idx = 0x38;
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 8;
        obj->state = 0;
        do {
            D_800BBA90[idx] = src[0];
            *(u16 *)(D_800BBAB0 + idx) = *(u16 *)(src + 2);
            n += 1;
            *(u16 *)(D_800BBAB2 + idx) = *(u16 *)(src + 4);
            idx += 0x38;
        } while (n < 5);
    }
}

void func_80103CD8(StgHdlRec *h) {
    s32 i;
    s32 off;
    StgRec *t;

    if (((StgRec *)h)->f10 == 0) {
        func_80031824(PS1_P(u8, ((StgRec *)h)->f2C));
        i = 1;
        off = 0x38;
        do {
            D_800BBA90[off] = 0;
            i += 1;
            off += 0x38;
        } while (i < 5);
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f09 = 9;
        t->state = 0;
        *(u8 *)&t->f0D = *(u8 *)&t->f0D + 1;
    }
    if (((StgRec *)h)->f10 == 0x6E) {
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0xBE) {
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f09 = 0xA;
        t->state = 0;
        t->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0xFA) {
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f09 = 0xB;
        t->state = 0;
        t->f0D = 0;
    }
}

void func_80103DC0(StgHdlRec *arg0) {}

void func_80103DC8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj;

    if (arg0->f10 == 0) {
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 0xC;
        obj->state = 0;
        obj->f0D = 0;
    }
}

void func_80103DF4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj;

    if (arg0->f10 == 0) {
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 0xD;
        obj->state = 0;
        obj->f0D = 0;
    }
}

void func_80103E20(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s8 var_v0;
    StgRec *temp_a0;

    switch (arg0->f10) {
    case 0x0:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0xE;
        break;
    case 0x168:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0xF;
        break;
    case 0x190:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0x10;
        break;
    case 0x1E0:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0x11;
        break;
    default:
        return;
    }
    temp_a0->f09 = var_v0;
    temp_a0->state = 0;
    temp_a0->f0D = 0;
}

void func_80103EA4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj;

    if (arg0->f10 == 0x50) {
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 0x12;
        obj->state = 0;
        obj->f0D = 0;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80103ED0(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 6;
    D_800C356F = arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

void func_80103F34(StgHdlRec *arg0) {}

extern u8 D_800B55F8;
extern u32 D_80098A58;

void func_80103F3C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 1) {
        func_80053A08(0, 1);
        D_800B55F8 = 0x35;
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80103F98(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        func_80053A08(0, 5);
    }
    if (((StgRec *)h)->f10 == 0x29) {
        D_800B55F8 = 0x2D;
    }
    if (((StgRec *)h)->f10 >= 0x34) {
        func_8001F158();
    }
}

extern u8 D_80123EFC[];

void func_8010400C(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 0x1E) {
        func_8001EAE8(D_80123EFC);
        PS1_P(StgRec, r->f24)->f03 = 0;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80104084);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_801041FC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80104344);

void func_801043F4(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_801043FC);

void func_801045AC(StgHdlRec *arg0) {}

void func_801045B4(StgHdlRec *arg0) {
    StgRec *temp_a0;
    u8 *temp_v1;
    s32 mask = ~2;

    temp_a0 = PS1_P(StgRec, ((StgRec *)arg0)->f28);
    if (temp_a0->f08 == 1) {
        temp_a0->f08 = 2;
        PS1_P(StgRec, ((StgRec *)arg0)->f2C)->f08 = 2;
        PS1_P(StgRec, ((StgRec *)arg0)->f30)->f08 = 2;
    }
    if (((StgRec *)arg0)->f10 == 0x3D) {
        func_8001F158();
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        temp_v1 = PS1_P(u8, ((StgRec *)arg0)->f24);
        *temp_v1 &= mask;
    }
}

void func_80104654(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0x1F) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0E = 8;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 1;
        func_80053A08(0, 0x37);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_801046DC(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 1) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8) (temp_v1->f00 | 2);
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_80053A08(0, 0x38);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_8001F158(void);

void func_8010478C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        D_800B51B0[0] |= 2;
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x39U);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_8010483C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 1;
        func_80053A08(0, 0x3AU);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_801048C4(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgInitA, ((StgRec *)h)->f2C)->fE = 8;
        PS1_P(StgInitA, ((StgRec *)h)->f2C)->fD = 1;
        func_80053A08(0, 0x3BU);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_8010494C);

void func_80104AAC(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0x3C;
        func_80053A08(0, 0x3D);
    }
    if (((StgRec *)h)->f10 >= 0x56) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0;
    }
    if ((((StgRec *)h)->f10 >= 0x57) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80104B74(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x3E);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80104BFC);

void func_80104C98(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x40);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80104D20(StgHdlRec *arg0) {}

void func_80104D28(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 1) {
        D_800B55F8 = 0x82;
        func_80053A08(0, 2);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80104D84(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        func_80053A08(0, 7);
    }
    if (((StgRec *)h)->f10 == 0x29) {
        D_800B55F8 = 0x2D;
    }
    if (((StgRec *)h)->f10 >= 0x34) {
        func_8001F158();
    }
}

void func_80104DF8(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 0x1E) {
        func_8001EAE8(D_80123EFC);
        PS1_P(StgRec, r->f24)->f03 = 0;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80104E70);

void func_80104FE8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        PS1_P(StgInitA, ((StgRec *)h)->f24)->fE = 8;
        PS1_P(StgInitA, ((StgRec *)h)->f24)->fD = 1;
        func_80053A08(0, 8U);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80105070(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0x1F) {
        D_800B55F8 = 0x32;
        func_80053A08(0, 9U);
    }
    if ((arg0->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_801050EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80105234);

void func_801052E8(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_801052F0);

void func_801054A0(void) {}

void func_801054A8(StgHdlRec *arg0) {
    StgRec *temp_a0;
    u8 *temp_v1;
    s32 mask = ~2;

    temp_a0 = PS1_P(StgRec, ((StgRec *)arg0)->f28);
    if (temp_a0->f08 == 1) {
        temp_a0->f08 = 2;
        PS1_P(StgRec, ((StgRec *)arg0)->f2C)->f08 = 2;
        PS1_P(StgRec, ((StgRec *)arg0)->f30)->f08 = 2;
    }
    if (((StgRec *)arg0)->f10 == 0x3D) {
        func_8001F158();
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        temp_v1 = PS1_P(u8, ((StgRec *)arg0)->f24);
        *temp_v1 &= mask;
    }
}

void func_80105548(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0x1F) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0E = 8;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 1;
        func_80053A08(0, 0x37);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_801055D0(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 1) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8) (temp_v1->f00 | 2);
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_80053A08(0, 0x38);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80105680(StgRec *arg0) {
    if (arg0->f10 == 1) {
        D_800B51B0[0] |= 2;
    }
    if (arg0->f10 == 0x10) {
        PS1_P(StgRec, arg0->f2C)->f0E = 8;
        PS1_P(StgRec, arg0->f2C)->f0D = 1;
        func_80053A08(0, 0x41U);
    }
    if ((arg0->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80105730(StgRec *arg0) {
    if (arg0->f10 == 0x10) {
        PS1_P(StgInitA, arg0->f28)->fE = 8;
        PS1_P(StgInitA, arg0->f28)->fD = 1;
        func_80053A08(0, 0x42U);
    }
    if ((arg0->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_801057B8(StgRec *arg0) {
    if (arg0->f10 == 0x10) {
        PS1_P(StgInitA, arg0->f2C)->fE = 8;
        PS1_P(StgInitA, arg0->f2C)->fD = 1;
        func_80053A08(0, 0x43U);
    }
    if ((arg0->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80105840);

void func_801059A0(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0x3C;
        func_80053A08(0, 0x3D);
    }
    if (((StgRec *)h)->f10 >= 0x56) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0;
    }
    if ((((StgRec *)h)->f10 >= 0x57) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80105A68(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x3E);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80105AF0);

void func_80105B8C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x40);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

void func_80105C14(void) {
    func_8001F158();
}

void func_80105C34(void) {}

void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
void func_8001E390(s32 arg0);
extern u32 D_800BC7F0;
extern s32 D_80123F74;
extern s32 D_8012411C;
extern s32 D_801242C4;
extern s32 D_80124374;

void func_80105C3C(StgRec *arg0) {
    func_8001E6C0(0, 0, 0);
    if (func_8001DA58(0x629U) != 0) {
        D_800BC7F0 = PS1_A(&D_8012411C);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80124374);
        func_8001E390(0x2E1);
    } else {
        D_800BC7F0 = PS1_A(&D_80123F74);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_801242C4);
    }
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout */
    arg0->f0B = 0;
    arg0->state = 0;
    func_8001DA8C(0x52CU);
}

void func_80105CE0(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
