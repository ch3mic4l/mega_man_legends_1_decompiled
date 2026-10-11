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
void Cd_enqueue_4_id(u32);
s32 func_8001D878(void);
u8 *func_8001EAE8(u8 *);
void func_8001F1DC(void);
extern s16 D_800AD146;
extern u8 D_801231E0[];
extern u8 D_801231F4[];
extern u8 D_80123240[];
extern u8 D_80123250[];
extern u8 D_80123468[];

s32 func_80042238(u8 *);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern u32 D_800BC7F0;
extern u16 D_800C0F96[];

void func_8010246C(StgRec *arg0) {
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->f05) {
    case 0:
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(&D_801231F4);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80123240);
        *(u32 *)&arg0->f0C = 0; /* PS1-layout: a word over f0C..f0F */
        arg0->state = 0;
        arg0->f05 += 1;
        /* fall through */
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.y = -1;
            pl->savedPos.z = -0x2580;
            pl->savedRot.y = 0x800;
            pl->savedPos.x = 0;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            func_8001EAE8((u8 *)&D_801231E0);
            arg0->f05 += 1;
        }
        break;
    case 2:
        pl->f09 += 1;
        arg0->f05 += 1;
        break;
    case 3:
        D_800AD146 = 0x6E;
        pl->fBD |= 0x20;
        Cd_enqueue_4_id(0xB000A);
        arg0->f05 += 1;
        break;
    case 4:
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(&D_80123250);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80123468);
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

void func_8010263C(StgRec *arg0) {
    if (arg0->f08 != 0xFF) {
        if (func_8001DE84() != 0) {
            arg0->state = 1;
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])((StgHdlRec *)arg0);
    } else {
        arg0->f05 = 1;
        arg0->f04 += 1;
    }
    func_8001F070();
}

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
void Cd_enqueue_2(s32, s32, s32);
extern u8 D_80098788;
extern u32 D_80098A58;
extern u8 D_800B51B8;
extern u8 D_800B51B9;
extern u8 D_800B526D;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 D_800B55F0;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800A395C;

void func_801026CC(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8003697C();
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        D_800B55E8 = -0x72D;
        D_800B55EA = -0x301;
        D_800B55EC = 0x9D;
        D_800B55D8 = 0xF8D30000;
        D_800B55DC = 0xFCFF0000;
        D_800B55E0 = 0x9D0000;
        D_800B55F0 = 0;
        D_800B55F2 = 0xA08;
        D_800B55F4 = 0;
        D_800B55F8 = 0;
        D_800B526D |= 0x10;
        arg0->f05 += 1;
        return;
    case 1:
        Cd_enqueue_2(0, 1, 0);
        func_80031824(PS1_P(u8, arg0->f24));
        func_80042314(D_800B51B0);
        if (arg0->state != 0) {
            D_800A395C = 1;
            func_80039820();
        }
        arg0->f05 += 1;
        return;
    case 2:
        if (D_80098788 == 0) {
            func_80053A08(0, 0xB);
            arg0->f05 += 1;
        }
        return;
    default:
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001A008(9, 0, 0);
            arg0->f05 += 1;
        }
        break;
    case 4:
        arg0->f00 = 0;
        break;
    }
}

void func_80102878(StgHdlRec *arg0) {
    func_8001EC0C();
}

void func_80102898(StgHdlRec *arg0) {
    func_8001EC0C();
}

extern u16 D_800B52D4;
extern u16 D_800C0F96[];

void func_801028B8(StgHdlRec *h) {
    D_800C0F96[0] = 0;
    if (((StgRec *)h)->f10 >= 0x131) {
        D_800C0F96[0] = D_800B52D4;
    }
    func_8001EC0C();
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010246C", func_80102908);

extern u32 D_80123490[];

void func_80102A34(StgRec *arg0) {
    PS1_FN(StgFn, D_80123490[arg0->f04])(arg0);
}

s32 func_80042238(u8 *);

void func_80102A70(StgRec *r) {
    if (func_80042238(D_800B51B0) != 0) {
        if (func_8001DA58(0x626U) != 0) {
            r->f0B = 4;
            r->f04 = 4;
        } else {
            if ((func_8001DA58(0x622U) != 0) && (func_8001DA58(0x62AU) == 0)) {
                func_8001DA8C(0x62AU);
                r->f0B = 0;
            } else {
                if (func_8001DA58(0x623U) != 0) {
                    r->f0B = 1;
                }
                if (func_8001DA58(0x624U) != 0) {
                    r->f0B = 2;
                }
                if (func_8001DA58(0x625U) != 0) {
                    r->f0B = 3;
                }
            }
            r->f04 = 1;
        }
        r->f05 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010246C", func_80102B3C);

void func_80102C5C(StgRec *arg0) {
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    if ((arg0->f08 == 0xFF) || (((arg0->state & 1) != 0) && !(arg0->state & 0x80))) {
        arg0->f05 = 0;
        arg0->f04 += 1;
    }
    func_8001EC0C();
    func_8001F070();
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001DCD0(u32);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
extern s8 D_800A395C;

void func_80102CE8(StgRec *arg0) {
    Cd_enqueue_2(0, 1, 0);
    func_8003697C();
    func_80042314(D_800B51B0);
    D_800A395C = 1;
    func_80039820();
    func_8001DCD0(0x621);
    arg0->f00 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010246C", func_80102D54);

void func_80102EB8(StgRec *arg0) {
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    if (arg0->f08 == 0xFF) {
        arg0->f05 = 0;
        arg0->f04 += 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])((StgHdlRec *)arg0);
        if ((arg0->state & 1) != 0 && (arg0->state & 0x80) == 0) {
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
    }
    func_8001EC0C();
    func_8001F070();
}

void func_8003A264(void);
s32 func_801188E4(StgRec *);

void func_80102F5C(StgRec *arg0) {
    StgRec *temp_s0;

    temp_s0 = PS1_P(StgRec, arg0->f24);
    Cd_enqueue_2(0, 1, 0);
    func_8003697C();
    D_800A395C = 1;
    if (arg0->state & 1) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
        temp_s0->pos.x = 0x200;
        temp_s0->pos.y = -0x4B0;
        temp_s0->pos.z = 0x800;
        temp_s0->f56 = 0;
        temp_s0->f1C = (s32)((u32)temp_s0->pos.x << 0x10);
        temp_s0->f20 = (s32)((u32)temp_s0->pos.y << 0x10);
        temp_s0->f24 = (s32)((u32)temp_s0->pos.z << 0x10);
        func_80039820();
    } else {
        func_8003A264();
    }
    func_80042314(D_800B51B0);
    func_8001DCD0(0x621U);
    func_801188E4(temp_s0);
    func_8003187C(&temp_s0->f00);
    arg0->f00 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010246C", func_8010305C);

void func_8010313C(StgRec *arg0) {
    if (arg0->f10 == 2) {
        arg0->state = (u8) (arg0->state & 0x7F);
    }
}

void func_80103164(StgRec *arg0) {
    StgMove *c;

    if (arg0->f10 == 0) {
        c = PS1_P(StgMove, arg0->f24);
        c->pos.x = -0x6E0;
        c->pos.y = -0x640;
        c->pos.z = 0x20D0;
        c->rot.y = 0xF80;
        c->fix.x = (s32)((u32)c->pos.x << 16);
        c->fix.y = (s32)((u32)c->pos.y << 16);
        c->fix.z = (s32)((u32)c->pos.z << 16);
    }
}

void func_801031C4(StgRec *arg0) {
    StgMove *c;

    if (arg0->f10 == 0) {
        D_800B51B0[0] |= 2;
        c = PS1_P(StgMove, arg0->f24);
        c->pos.x = 0x200;
        c->pos.y = -0x708;
        c->pos.z = 0x800;
        c->rot.y = 0;
        c->fix.x = (s32)((u32)c->pos.x << 16);
        c->fix.y = (s32)((u32)c->pos.y << 16);
        c->fix.z = (s32)((u32)c->pos.z << 16);
    }
}

void func_80103238(StgHdlRec *arg0) {}

void func_80103240(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x59) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 1;
    }
}

void func_80103280(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0xF) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 5;
    }
    if (((StgRec *)h)->f10 == 0x37) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 3;
    }
    if (((StgRec *)h)->f10 == 0x3B) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 1;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 4;
    }
}

void func_80017C30(u32);

void func_80103304(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 4;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x3B) {
        func_80017C30(0xA);
    }
    if (((StgRec *)h)->f10 == 0x59) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 1;
    }
}

void func_80103384(void) {}

void func_8002EE90(s32 a, s32 b);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern u32 D_800BC7F0;
extern u8 D_80123944[], D_801239C0[];

void func_8010338C(StgRec *arg0) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80123944);
    ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801239C0);
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)&arg0->f0C = 0; /* PS1-layout: a word over f0C..f0F */
    arg0->state = 0;
    func_8002EE90(0x56, 0x80);
}

void func_801033F8(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
