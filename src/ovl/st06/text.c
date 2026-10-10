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
void func_801004B4(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80121BD8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80121D14);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80121D4C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80121E0C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80121E40);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80121E64);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010051C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801006B8);

extern TitleCtl D_800989F8;
typedef s32 TitleFnR(TitleCtl *);
extern s8 D_800C1B61[];
extern s8 D_800C1B62;
extern u32 D_80122610[];
extern u32 D_80122650[];

void func_80100764(void) {
    if (func_8001DA58(0x1FFU) == 0) {
        PS1_FN(TitleFnR, D_80122650[D_800C1B61[0]])(&D_800989F8);
    }
    if (func_8001DA58(0x1FFU) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_80122610[D_800C1B62])[D_800C1B61[0]])(&D_800989F8);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80100804);

void func_801010E4(u8 *);
void func_8001DA8C(u32);
extern u8 D_8012271C[];

void func_80100928(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        if (func_8001DA58(0x2CU) == 0) {
            if (func_8001DA58(2U) != 0) {
                func_801010E4(D_8012271C);
            } else {
                func_8001DA8C(2U);
                func_8001DDE4(0xB);
            }
        }
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801009AC);

void func_80100ADC(TitleCtl *h) {
    if (((StgRec *)h)->f04 == 0) {
        if (func_8001DA58(0x630) == 0) {
            func_8001DA8C(0x630);
            func_8001DDE4(0x12);
        }
        ((StgRec *)h)->f04 = 0xFF;
    }
}

s32 func_80048E18();
void func_8010214C();
void func_80102288();
extern s32 D_80122668;

void func_80100B38(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_8010214C(2);
        arg0->f04 = 0xFF;
        func_80102288(func_80048E18(&D_80122668) == 0x4B ? 3 : 2);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80100BA0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80100C44);

extern s32 D_80122678;

void func_80100CE8(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_8010214C(3);
        if (func_80048E18(&D_80122668) == 0x4B) {
            func_80102288(3);
        } else {
            func_80102288(2);
        }
        if (func_80048E18(&D_80122678) != 0x4B) {
            func_80102288(5);
        }
        arg0->f04 = 0xFFU;
    }
}

void func_80100D78(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        arg0->f04 = 0xFF;
    }
}

extern s32 D_80122680;

void func_80100D94(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_8010214C(4);
        if (func_80048E18(&D_80122668) == 0x4B) {
            func_80102288(5);
        } else {
            func_80102288(1);
        }
        if (func_80048E18(&D_80122680) != 0x4B) {
            func_80102288(3);
        }
        arg0->f04 = 0xFFU;
    }
}

void func_80100E24(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_8010214C(5);
        if (func_80048E18(&D_80122668) == 0x4B) {
            func_80102288(5);
        } else {
            func_80102288(1);
        }
        if (func_80048E18(&D_80122680) != 0x4B) {
            func_80102288(3);
        }
        arg0->f04 = 0xFFU;
    }
}

void func_80100EB4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_8010214C(6);
        if (func_80048E18(&D_80122668) == 0x4B) {
            func_80102288(5);
        } else {
            func_80102288(1);
        }
        if (func_80048E18(&D_80122680) != 0x4B) {
            func_80102288(3);
        }
        arg0->f04 = 0xFFU;
    }
}

void func_80100F44(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_8010214C(7);
        if (func_80048E18(&D_80122668) == 0x4B) {
            func_80102288(5);
        } else {
            func_80102288(1);
        }
        if (func_80048E18(&D_80122680) != 0x4B) {
            func_80102288(3);
        }
        arg0->f04 = 0xFFU;
    }
}

s32 func_80100FD4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        if (func_8001DA58(0x236U) != 0) {
            func_8001DA8C(0x7E1U);
            func_8001DA8C(0x7E3U);
            func_8001DA8C(0x7E4U);
            func_8001DA8C(0x7E5U);
        }
        if (((func_8001DA58(0x245U) != 0) || (func_8001DA58(0x243U) != 0) || (func_8001DA58(0x244U) != 0)) && (D_800C1B62 < 0xB)) {
            func_8001DDE4(0x59);
        }
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

void func_801011D8(s32 *arg0);
extern s8 D_800C1B62;
extern s32 D_80122688;

s32 func_80101084(TitleCtl *arg0) {
    if (D_800C1B62 >= 2) {
        func_801011D8(&D_80122688);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

s32 func_801010C4(TitleCtl *arg0) {
    func_8001DA8C(0x1FF);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801010E4);

u8 *func_80031418(void);

void func_801011D8(s32 *arg0) {
    StgRec *src;
    StgRec *d;
    StgMove *m;
    StgPos *p;

    src = (StgRec *)arg0;
    d = (StgRec *)func_80031418();
    if (d != NULL) {
        m = (StgMove *)d;
        p = (StgPos *)((u8 *)src + 0x0C); /* PS1-layout */
        d->f00 = 1;
        d->f02 = src->f01;
        d->f04 = src->f02;
        d->f03 = src->f04;
        *(u32 *)&d->pos.x = *(u32 *)&src->f0C; /* PS1-layout */
        *(u32 *)&d->f0C = *(u32 *)&src->f08; /* PS1-layout */
        d->pos.z = (u16)p->z;
        m->rot.y = (u16)p->w;
        m->fix.x = (s32)((u32)p->x << 16);
        m->fix.y = (s32)((u32)p->y << 16);
        m->fix.z = (s32)((u32)p->z << 16);
    }
}

extern u32 D_8012BEC8;
extern u32 D_8012BECC;

void func_80101294(void) {
    func_80031824(PS1_P(u8, D_8012BEC8));
    func_80031824(PS1_P(u8, D_8012BECC));
}

void func_8010130C(void);
void func_80101470(void);

void func_801012CC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8010130C();
        return;
    }
    func_80101470();
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010130C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80101470);

void func_80101A38(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80101A60);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80101AF4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80101DAC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80101F1C);

void func_8001DCD0(u32);
extern u32 D_8012BE98;

void func_8010205C(StgRec *arg0) {
    s32 temp_v1;
    u16 temp_v0;
    StgRec *d;

    d = PS1_P(StgRec, D_8012BE98);
    temp_v1 = (s8)arg0->f02;
    switch (temp_v1) {
    case 0:
        *(u16 *)&arg0->f08 = 0x258; /* PS1-layout: halfword at 0x08 */
        arg0->f02 = arg0->f02 + 1;
        /* fallthrough */
    case 1:
        temp_v0 = *(u16 *)&arg0->f08 - 1;
        *(u16 *)&arg0->f08 = temp_v0; /* PS1-layout */
        if ((s32)((u32)temp_v0 << 16) == 0) {
            d->f09 = 2;
            *(u16 *)&d->state = 0;
            arg0->f02 = arg0->f02 + 1;
        }
        break;
    case 2:
        if (func_8001DA58(0x609) != 0) {
            func_8001DCD0(0x609);
            arg0->f02 = arg0->f02 + 1;
        }
        break;
    }
}

void func_80102124(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010214C);

extern s32 D_801228A4;

void func_80102238(void) {
    s8 var_s0;

    var_s0 = 0;
    if (D_801228A4 != 0) {
        do {
            func_80102288(var_s0);
            var_s0 += 1;
        } while (D_801228A4 != 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80102288);

extern u8 D_8012B990[];
extern u32 D_80123188[];

void func_80102388(s32 arg0, s32 arg1) {
    u8 *ent = &D_8012B990[(arg0 & 0xFF) * 0xC];

    ent[0] = 1;
    ent[2] = 0;
    ent[3] = 0;
    *(u32 *)(ent + 4) = D_80123188[arg1 & 0xFF];
}

extern u8 D_8012B990[];

void func_801023D0(s32 arg0) {
    D_8012B990[(arg0 & 0xFF) * 0xC] = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801023F4);

extern u32 D_801231D4[];

void func_80102430(StgRec *arg0) {
    PS1_FN(StgFn, D_801231D4[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010246C);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801026CC);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80102908);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80102B3C);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80102D54);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010305C);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80103438);

extern u32 D_801239E8[];

void func_80103710(StgRec *arg0) {
    PS1_FN(StgFn, D_801239E8[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010374C);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80103B98);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010400C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104084);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801041FC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104344);

void func_801043F4(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801043FC);

void func_801045AC(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801045B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104654);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801046DC);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010494C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104AAC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104B74);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104BFC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104C98);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104DF8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80104E70);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801050EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105234);

void func_801052E8(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801052F0);

void func_801054A0(void) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801054A8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105548);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801055D0);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105840);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801059A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105A68);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105AF0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105B8C);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80105D20);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80106618);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80106720);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801067CC);

void func_8010687C(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801068BC);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80106AAC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80106B98);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801075A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010772C);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80107B94);

s32 func_80107DB0(void) {
    if (func_8001DA58(0x243) != 0) {
        return 0;
    }
    if (func_8001DA58(0x244) != 0) {
        return 1;
    }
    if (func_8001DA58(0x245) != 0) {
        return 2;
    }
    return -1;
}

void func_80107E08(StgRec *arg0) {
    if (func_8001DA58(0x243U) != 0) {
        arg0->f05 = (u8) (arg0->f05 | 1);
    }
    if (func_8001DA58(0x244U) != 0) {
        arg0->f05 = (u8) (arg0->f05 | 2);
    }
    if (func_8001DA58(0x245U) != 0) {
        arg0->f05 = (u8) (arg0->f05 | 4);
    }
}

void func_8001E3F0(s16);
extern s16 D_8012462C;
extern s16 D_8012462E;
extern s16 D_80124630;

void func_80107E8C(StgRec *arg0) {
    if (arg0->f05 & 1) {
        func_8001E3F0(D_8012462C);
    }
    if (arg0->f05 & 2) {
        func_8001E3F0(D_8012462E);
    }
    if (arg0->f05 & 4) {
        func_8001E3F0(D_80124630);
    }
}

void func_80107F1C(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80107F24);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108074);

void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_80124824[];
extern u8 D_801248E4[];
extern u8 D_80124934[];

void func_801080D4(StgHdlRec *arg0) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80124824);
    arg0->fA4 = PS1_A(D_80124934);
    func_8001EAE8(D_801248E4);
    func_8001EAE8(D_801248E4 + 0x14);
    func_8001EAE8(D_801248E4 + 0x28);
    func_8001EAE8(D_801248E4 + 0x3C);
    D_800B51B8 = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

void func_80108170(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801081B0);

extern u32 D_80124958[];

void func_80108348(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80124958[arg0->f08])(arg0);
    *(u32 *)&arg0->f35C = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108394);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108520);

void func_801087A4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801087C4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108830);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108A00);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108BF8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80108F6C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801090F0);

extern u32 D_80124EF8[];

void func_80109348(StgRec *arg0) {
    PS1_FN(StgFn, D_80124EF8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80109384);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80109544);

void func_80109700(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80124F28[];

void func_80109720(StgRec *arg0) {
    PS1_FN(StgFn, D_80124F28[arg0->state])(arg0);
}

extern u8 D_80124F38[][16];
s32 func_8010BC10(s32);
void func_8010975C(StgRec *arg0) {
    u8 *row = D_80124F38[arg0->f0E & 3];

    arg0->fAC = func_8010BC10(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010BB70(s32);

void func_801097CC(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010BB70(arg0->f02);
        arg0->state++;
    }
}

void func_80109840(StgRec *arg0) {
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

void func_801098A8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80124F78[];

void func_801098C4(StgRec *arg0) {
    PS1_FN(StgFn, D_80124F78[arg0->state])(arg0);
}

s16 func_8010BC60(StgRec *, s32);

void func_80109900(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010BC60(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80124FE4[][16];
extern u8 D_80124FA4[];
s32 func_8010BC20(u8);
extern u8 D_80125004[];
void func_80109958(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80124FE4[0];
    u8 *idx = D_80124FA4 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010BC20(arg0->f02);
        arg0->f44 = func_8010BC60(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010BC10(arg0->f02);
        row = D_80124FE4[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010BC20(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80125004;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_8010BCB0(StgRec *, s32, s32);
void func_80109ABC(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_8010BCB0(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010BC10(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80109BA0(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80109BC8(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80109C44(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010BC10(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010BB70(s32);

void func_80109CC0(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010BB70(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010BC20(u8);
void func_80109D24(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010BC10(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010BC20(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80109E0C(StgRec *arg0) {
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

u8 func_8010BCB0(StgRec *, s32, s32);
s32 func_8010BC20(u8);
void func_80109EC8(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010BCB0(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010BC20(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010BC20(u8);

void func_80109F6C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010BC20(arg0->f02);
    }
}

extern u32 D_80125014[];

void func_80109FB0(StgRec *arg0) {
    PS1_FN(StgFn, D_80125014[arg0->state])(arg0);
}

void func_80109FEC(StgRec *arg0) {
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

extern u8 D_80125040[][16];
extern u8 D_80125030[];
void func_8010A020(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80125040[0];
    u8 sel = D_80125030[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_8010BC60(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_8010BC60(arg0, 1);
            arg0->fAC = func_8010BC20(arg0->f02);
        }
        row = D_80125040[0];
        break;
    case 1:
        arg0->fAC = func_8010BC10(arg0->f02);
        row = D_80125040[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010BC20(arg0->f02);
        row = D_80125040[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010A18C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010A360);

void func_8010A490(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010A4B8(StgRec *arg0) {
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

u8 func_8010BCB0(StgRec *, s32, s32);
void func_8010A560(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010BCB0(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010BC20(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80125070[];

void func_8010A5EC(StgRec *arg0) {
    PS1_FN(StgFn, D_80125070[arg0->state])(arg0);
}

void func_8010A628(StgRec *arg0) {
    arg0->f44 = func_8010BC60(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010A684);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010A8AC);

void func_8010AA4C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010AA74(StgRec *arg0) {
    if (func_8010BCB0(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010BC10(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_8010AB1C(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_8010AB80(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010BC20(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_801250DC[];

void func_8010ABD0(StgRec *arg0) {
    PS1_FN(StgFn, D_801250DC[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_8010AC0C(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010BC10(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_8010ACF8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010BB70(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010BC10(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_8010ADCC(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010BC10(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010BC10(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010AE70);

u8 func_8010AE70(StgRec *);
void func_8010AEF4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010AE70(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801250EC[];

void func_8010AFB8(StgRec *arg0) {
    PS1_FN(StgFn, D_801250EC[arg0->sub.cnt])(arg0);
}

void func_8010AFF4(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010BC10(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010B0E0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010BB70(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010BC10(arg0->f02);
    }
}

void func_8010B1B4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010AE70(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801250F8[];

void func_8010B278(StgRec *arg0) {
    PS1_FN(StgFn, D_801250F8[arg0->sub.cnt])(arg0);
}

void func_8010B2B4(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_8010BCB0(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010BC10(arg0->f02);
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0;

void func_8010B408(StgRec *arg0) {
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

s32 func_8010BC10(s32);

void func_8010B458(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010BC10(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80125110[];

void func_8010B4BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80125110[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010B4F8);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_8010B658(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010B6E0(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010BC10(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_8010B798(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B7F0(StgRec *arg0) {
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

extern u32 D_80125124[];

void func_8010B8C4(StgRec *arg0) {
    PS1_FN(StgFn, D_80125124[arg0->sub.cnt])(arg0);
}

void func_8010B900(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010B9E8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_8010BA68(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010BC10(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_8010BB08(StgRec *arg0) {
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

s32 func_8010BB70(s32 arg0) {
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

s32 func_8010BC10(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010BC20(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80124E7C[];

s16 func_8010BC60(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80124E7C[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010BCB0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010BD58);

extern u32 D_80125130[];

void func_8010BDEC(StgRec *arg0) {
    PS1_FN(StgFn, D_80125130[arg0->f08])(arg0);
}

extern u32 D_8012513C[];

void func_8010BE28(StgRec *arg0) {
    PS1_FN(StgFn, D_8012513C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010BE64);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010BF78);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C090);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C0F4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C20C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C2B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C318);

extern u32 D_80125164[];

void func_8010C3CC(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80125164[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C408);

void func_8002C8CC(u8 *, s32, s32, s32);

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

typedef void StgFn3(StgRec *, s32);
extern u32 D_80125168[];

void func_8010C4F8(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgMove *m;
    s32 t;

    m = (StgMove *)r;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos; /* PS1-layout */
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    t = r->f28;
    m->fix2.w = t;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125168[r->f03])(r, t);
    if (r->f00 & 2) {
        func_8002C8CC((u8 *)r, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C5C4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010C698);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CAD8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CC40);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CCC8);

void func_8010CD90(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_8010CDB0(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CDD8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CF08);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CF7C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010CFEC);

extern u32 D_80125170[];
void func_8010D050(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80125170[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010D0EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010D180);


extern u32 D_80125184[];
typedef void StgFnArg(StgRec *, s32);

void func_8010D1F8(ObjHdr *h) {
    s32 temp_a1;
    u8 temp_v0;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    temp_a1 = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = temp_a1;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, D_80125184[((StgRec *)h)->f03])(((StgRec *)h), temp_a1);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)h)->f09;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = temp_v0 + 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010D2E8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010D680);

s32 func_80048E6C(u8 *arg0);
extern s32 D_8012518C;

void func_8010D7E8(StgRec *r) {
    s32 t;

    r->f56 = -0xC8;
    r->f54 = 0;
    r->f58 = 0;
    r->f64 = 0x80;
    r->f48 = 0;
    r->f46 = 0;
    r->f44 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    *(u32 *)&r->f15C = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    r->f78 = 0;
    t = func_80048E6C((u8 *)r);
    r->pos.y = t;
    r->f20 = (s32)((u32)t << 16);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = PS1_A(&D_8012518C);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010D8A4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010D9D4);

extern u32 D_80125198[];

void func_8010DA68(StgRec *arg0) {
    PS1_FN(StgFn, D_80125198[arg0->f08])(arg0);
}

extern u32 D_801251A4[];

void func_8010DAA4(StgRec *arg0) {
    PS1_FN(StgFn, D_801251A4[arg0->f08])(arg0);
}

void func_8010DAE0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    m->rot.x = 0;
    m->rot.z = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    arg0->f78 = 0;
    arg0->f10 = 0;
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = (u16)m->pos.y;
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    arg0->f48 = 0;
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
    arg0->f09 = 0;
    arg0->f64 = 0x80;
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010DBF4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010DD0C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010DD70);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010DE88);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010DF30);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010DF94);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010E048);

extern u32 D_801251CC[];

void func_8010E0E0(StgRec *arg0) {
    PS1_FN(StgFn, D_801251CC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010E11C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010E234);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010E34C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010E4C4);

extern u8 D_800B526D; /* scalar, as st00/st08/st19: an array access here shares the address and breaks the match */

void func_8010EA84(StgRec *r) {
    PL_WORK *pl;
    s16 temp_v0;

    temp_v0 = func_80031D5C(r->f5E, r->f56, r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)r, 0, 0);
        r->f0B = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        func_8001DCD0(0x23D);
        func_8001DCD0(0x23E);
        func_8001DCD0(0x23F);
        func_8001DCD0(0x240);
        func_8001DCD0(0x241);
        func_8001DCD0(0x242);
        r->f08 = 1;
        return;
    }
    func_80032488(r);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010EB68);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010ECE8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010EDEC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010EE38);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010EF94);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F024);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F154);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F35C);

void func_80051B68(void *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801107A0(void *arg0);
void func_80110AF0(void);
extern u32 D_80125218[];

void func_8010F490(StgRec *arg0) {
    u16 flags;

    if ((*(u16 *)((u8 *)arg0 + 0x32C) & 2) != 0) { /* PS1-layout */
        func_80110AF0();
    }
    PS1_FN(StgFn, D_80125218[arg0->f09])(arg0);
    if ((*(u16 *)((u8 *)arg0 + 0x32C) & 1) != 0) { /* PS1-layout */
        func_801107A0(arg0);
        flags = *(u16 *)((u8 *)arg0 + 0x32C); /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x32C) = flags & 0xFFFE; /* PS1-layout */
    }
    func_80051B68(arg0, 1, 0, 0x01000008);
    *(u32 *)((u8 *)arg0 + 0x340) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F53C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F618);

extern u32 D_80125234[];

void func_8010F7E8(StgRec *arg0) {
    if (arg0->f32C & 2) {
        func_80110AF0();
    }
    PS1_FN(StgFn, D_80125234[arg0->f09])(arg0);
    arg0->f340 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F850);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010F8B0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010FCB4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010FD0C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8010FF90);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110398);

void func_80110400(StgRec *arg0) {
    s32 temp_v0;

    if (arg0->state == 0) {
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f366 = 0x200;
        *(s16 *)&arg0->f368 = -0x301; /* PS1-layout */
        arg0->f36A = 0x1400;
        return;
    }
    temp_v0 = func_80031BEC((SVECTOR *)&((StgMove *)arg0)->pos, (SVECTOR *)((u8 *)arg0 + 0x366), /* PS1-layout */ arg0->f56, 0x10);
    arg0->f56 = (s16)(((u16)arg0->f56 + temp_v0) & 0xFFF);
    if (((u32)temp_v0 << 16) == 0) {
        arg0->f32C |= 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110498);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110514);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801106A4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110734);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801107A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110A54);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110AF0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110BA4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110CFC);

void func_80111A30(StgRec *);
void func_80111AFC(StgRec *);
void func_80111CF8(StgRec *);
s32 func_80111DF0(StgRec *);
extern u32 D_8012525C[];

void func_80110E20(StgRec *arg0) {
    u16 temp_a0;
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout */
    if (arg0->f32C & 2) {
        func_80111DF0(arg0);
    }
    PS1_FN(StgFn, D_8012525C[arg0->f09])(arg0);
    temp_a0 = arg0->f32C;
    if (!(temp_a0 & 0x200) && (arg0->f09 != 3)) {
        if ((temp_a0 & 0x80) && (*(u32 *)&arg0->f360 < 0x800U)) {
            func_80111A30(arg0);
        } else {
            func_80111AFC(arg0);
        }
    }
    if (*(u16 *)(temp_s1 + 4) & 1) {
        func_80111CF8(arg0);
        arg0->f0B = 0;
        *(u16 *)(temp_s1 + 4) &= 0xFFFE;
    }
    *(u32 *)(temp_s1 + 0x18) = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80110F18);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801110D8);

void func_80111250(StgRec *arg0) {
    arg0->f32C |= 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80111264);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011146C);

void func_800398F8(s32, s32, s32, u8 *);

void func_8011193C(StgRec *arg0) {
    StgFx *temp_v0;
    s16 temp_v0_2;

    if (arg0->f0B == 0) {
        arg0->f0B = 1;
        arg0->fAC = 9;
        temp_v0 = (StgFx *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->kind = 5;
            temp_v0->f2 = 0x80;
            temp_v0->f3 = 0x42;
            temp_v0->f38.x = arg0->f180[0].vx;
            temp_v0->f38.y = arg0->f180[0].vy;
            temp_v0->f38.z = arg0->f180[0].vz;
        }
    } else {
        temp_v0_2 = arg0->f46 + 0x18;
        arg0->f46 = temp_v0_2;
        func_8002FEA4((u8 *)arg0, arg0->f44, temp_v0_2, 0);
        if (func_80048E6C((u8 *)arg0) < (arg0->pos.y - 0x140)) {
            arg0->f46 = 0;
            arg0->f44 = 0;
            arg0->f08 = 2;
            arg0->f09 = 0;
            *(u16 *)&arg0->state = 0;
            func_800398F8(0x10, 0x400, 0x2000, (u8 *)arg0 + 0x14); /* PS1-layout: position at +0x14 */
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80111A30);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80111AFC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80111BE0);

u8 *func_80031518(void);

void func_80111C4C(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *m;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        temp_v0[0] = 1;
        temp_v0[2] = 6;
        temp_v0[3] = 0x80;
        *(u32 *)(temp_v0 + 0x8) = 0; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xC) = 0; /* PS1-layout */
        m->pos = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = 0; /* PS1-layout */
        *(u32 *)(temp_v0 + 0x9C) = 0; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0; /* PS1-layout */
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        func_8001A050(0xE8, &((StgMove *)arg0)->pos);
    }
}

void func_80111CF8(StgRec *arg0) {
    s32 t = arg0->f09;
    u8 v;

    if (t < 3) {
        if (t >= 0) {
            if (arg0->f32C & 0x80) {
                arg0->f32C &= 0xFDFF;
                v = 1;
            } else if (arg0->f32C & 0x100) {
                v = 2;
            } else {
                return;
            }
            arg0->f330 = 0;
            arg0->f09 = v;
            *(u16 *)&arg0->state = 0; /* PS1-layout: state and f0B as one halfword */
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80111D54);

s32 func_80111DF0(StgRec *arg0) {
    s32 temp_a0;
    s32 temp_a1;
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout: the sub-record at 0x328, its halfword at +4 is f32C */
    temp_a0 = arg0->f340;
    temp_a1 = temp_a0 & ((1 << 24) - 1);
    arg0->fB2 = arg0->f6E;
    if ((temp_a1 != 0) && (temp_a0 & 0x18000000)) {
        arg0->f15E = 0x7FFF;
        arg0->f6E = (s16)(arg0->f6E - temp_a1);
        func_8001A050(0xA0, &((StgMove *)arg0)->pos);
    }
    if (arg0->f6E <= 0) {
        *(u16 *)(temp_s1 + 4) = (u16)((*(u16 *)(temp_s1 + 4) & 0xFFFD) | 4);
        arg0->f09 = 3;
        *(u16 *)&arg0->state = 0; /* PS1-layout: state and f0B as one halfword */
        arg0->f0C = (s8)(arg0->f0C | 4);
    }
    return 1;
}

extern u32 D_80125368[];

void func_80111EA8(StgRec *arg0) {
    PS1_FN(StgFn, D_80125368[arg0->f08])(arg0);
}

void func_8011201C(u8 *);
extern s32 D_8012BA50[];
extern s32 D_80125384;
extern s32 D_80125390;

typedef struct {
    s32 a, b, c, d;
} Quad4;

void func_80111EE4(StgRec *r) {
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x021A021A;
    *(u32 *)&r->f15C = 0x21A; /* PS1-layout */
    r->f15E = 0x4210;
    r->sub.flags = 2;
    *(u32 *)&r->sub.f4 = 0; /* PS1-layout */
    *(Quad4 *)D_8012BA50 = *(Quad4 *)&r->f1C; /* PS1-layout */
    *(Bytes8 *)((u8 *)r + 0x354) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)r + 0x354), D_8012BA50, r->f56, 0x100, 0, 0); /* PS1-layout */
    r->f6E = 0x80;
    r->fB0 = 0x80;
    r->fB2 = 0x80;
    r->f78 = PS1_A(&D_80125384);
    r->f352 = 0;
    r->f54 = 0;
    r->f58 = 0;
    *(u32 *)&r->f44 = 0; /* PS1-layout */
    *(u32 *)&r->f48 = 0; /* PS1-layout */
    r->f10 = PS1_A(&D_80125390);
    if (r->f03 != 0) {
        r->f09 = 1;
    } else {
        r->f09 = 0;
    }
    r->f08 = 1;
    *(u16 *)&r->state = 0;
    func_800322A8((u8 *)r, 0, 0);
    func_8011201C((u8 *)r);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011201C);

void func_801121A8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801121C8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801121E8);

extern SVECTOR D_801253AC;

void func_8011227C(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v1;
    s32 base;
    u8 temp_a0;

    temp_a0 = arg0->state;
    temp_v1 = temp_a0 & 0xFF;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            return;
        }
        if (temp_v1 != 0) {
            return;
        }
        arg0->state = (u8)(temp_a0 + 1);
        arg0->fAC = 0;
        arg0->f64 = 0x20;
    }
    base = (s32)arg0->f56 + (s16)arg0->f352;
    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, &D_801253AC, base & 0xFFF, arg0->f64);
    arg0->f352 = (arg0->f352 + temp_v0) & 0xFFF;
    if ((s32)((u32)temp_v0 << 16) == 0) {
        arg0->fAC = 0;
        arg0->state = (u8)(arg0->state + 1);
        func_8001DA8C(0x609);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011232C);

extern u32 D_800B5334;
void func_8001DA8C(u32);

s32 func_80112488(s32 arg0) {
    if (D_800B5334 == arg0) {
        func_8001DA8C(0x605);
        D_800B5334 = 0;
    }
    return 1;
}

extern u32 D_801253BC[];

void func_801124BC(ObjHdr *h) {
    s32 temp_a1;
    u8 temp_v0;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    temp_a1 = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = temp_a1;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, D_801253BC[((StgRec *)h)->f03])(((StgRec *)h), temp_a1);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)h)->f09;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = temp_v0 + 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801125AC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011283C);

extern s32 D_801253C4;

void func_801129A4(StgRec *r) {
    s32 t;

    r->f56 = 0x12C;
    r->f54 = 0;
    r->f58 = 0;
    r->f64 = 0x80;
    r->f48 = 0;
    r->f46 = 0;
    r->f44 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    *(u32 *)&r->f15C = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    r->f78 = 0;
    t = func_80048E6C((u8 *)r);
    r->pos.y = t;
    r->f20 = (s32)((u32)t << 16);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = PS1_A(&D_801253C4);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80112A60);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80112B90);

extern u32 D_801253D0[];

void func_80112C24(StgRec *arg0) {
    PS1_FN(StgFn, D_801253D0[arg0->f08])(arg0);
}

extern u32 D_801253DC[];

void func_80112C60(StgRec *arg0) {
    PS1_FN(StgFn, D_801253DC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80112C9C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80112DB8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80112ED0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80112F34);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011304C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801130F4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113158);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011320C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113310);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011335C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801134B8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113548);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113678);

extern u32 D_80125418[];

void func_8011370C(StgRec *arg0) {
    PS1_FN(StgFn, D_80125418[arg0->f08])(arg0);
}

extern u32 D_80125424[];

void func_80113748(StgRec *arg0) {
    PS1_FN(StgFn, D_80125424[arg0->f08])(arg0);
}

extern u8 D_80125440[];

extern u8 D_80125440[];

extern u8 D_80125440[];

extern u8 D_80125440[];

void func_80113784(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f10 = PS1_A(D_80125440);
    arg0->f158 = 0x01D701D7;
    *(u32 *)&arg0->f15C = 0x1D7; /* PS1-layout */
    m->rot.x = 0;
    m->rot.z = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    arg0->f78 = 0;
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = (u16)m->pos.y;
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    arg0->f48 = 0;
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
    arg0->f09 = 0;
    arg0->f64 = 0x80;
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801138A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801139B8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113A1C);

extern s16 D_8012BA88;

void func_80113B34(StgRec *arg0) {
    s16 temp_v0;

    temp_v0 = func_80031D5C((s32) D_8012BA88, (s32) arg0->f56, (s32) arg0->f64);
    arg0->f56 = ((u16) arg0->f56 + temp_v0) & 0xFFF;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_80063BC8((s32)PS1_A((u8 *)arg0 + 0x14), 1, 0, (s32) arg0->f0C);
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->f09 = 1;
        arg0->f08 += 1;
        return;
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113BDC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113C40);


INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113CF4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113DE4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80113EA0);

void func_801140DC(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80125464[];

void func_801140FC(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 temp_a1;
    u8 temp_v0;

    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos; /* PS1-layout */
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    temp_a1 = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = temp_a1;
    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125464[((StgRec *)obj)->f08])(((StgRec *)obj), temp_a1);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)obj), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)obj)->state;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->state = (u8)(temp_v0 + 1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801141EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801142A8);

void func_80114430(StgRec *arg0, s32 arg1) {
    func_80031824((u8 *)arg0);
}

extern u32 D_8012547C[];

void func_80114450(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8012547C[arg0->f3])(arg0);
}

void func_80114880(StgRec *);
extern u32 D_80125480[];

void func_8011448C(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80125480[arg0->f08])(arg0);
    func_80114880(arg0);
}

extern u8 D_800C4C51;
extern u8 D_801254A4[];

void func_801144DC(StgRec *r) {
    u16 temp_v1;
    u8 *temp_v0;

    if (r->f09 == 0) {
        r->f00 |= 2;
        func_8002F9C4((u8 *)r, 0);
        r->f158 = 0x02000200;
        *(u32 *)&r->f15C = 0x200; /* PS1-layout */
        r->f15E = 0x4210;
        r->f78 = 0;
        temp_v1 = *(u16 *)((u8 *)r + 0x16) + func_80048E6C((u8 *)r);
        *(u16 *)((u8 *)r + 0x16) = temp_v1; /* PS1-layout */
        r->f20 = (s32)((u32)temp_v1 << 0x10);
        temp_v0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_v0[0], temp_v0[1]);
        *(u8 *)((u8 *)r + 0x0D) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x0E) = 1; /* PS1-layout */
        r->f0F = 0;
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)&r->f1C; /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        func_80032488((u8 *)r);
        if (D_800C4C51 == 1) {
            r->f09 = 0;
            r->f08 = (u8)(r->f08 + 1);
        }
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

extern u8 D_801254A4[];

void func_80114648(StgRec *r) {
    u8 *temp_s0;
    u8 temp_v0;

    if (r->f09 == 0) {
        temp_s0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_s0[0], temp_s0[1]);
        r->f0C = temp_s0[2];
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)&r->f1C; /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        if (r->f08 == 2 && *(u8 *)((u8 *)r + 0xA4) == 0x17) {
            r->f10C = 0xC;
        }
        if (*(s8 *)((u8 *)r + 0xA7) == -1) {
            temp_v0 = r->f0C;
            if (temp_v0 == 0) {
                r->f09 = 0;
                r->f08 = (u8)(r->f08 + 1);
            } else {
                r->f0C = (u8)(temp_v0 - 1);
            }
        }
        func_80032488((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

void func_80114798(StgRec *r) {
    u8 *temp_v0;

    if (r->f09 == 0) {
        temp_v0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_v0[0], temp_v0[1]);
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)((u8 *)r + 0x1C); /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        func_80032488((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80114880);

extern u32 D_8012551C[];

void func_8011494C(StgRec *arg0) {
    PS1_FN(StgFn, D_8012551C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80114988);

void func_80114AE8(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_80114AFC(StgRec *arg0) {
    arg0->f08++;
    func_8001A050(0xFF, &arg0->pos);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80114B30);

void func_80032304(u8 *, s32, s32);
void func_80032538(void *);
void func_800334C4(u8 *);
void func_80114F48(StgRec *);

void func_80114CFC(StgRec *r) {
    StgMove *m;

    m = (StgMove *)r;
    if (r->fA7 < 0) {
        r->state = (u8)(r->state - 1);
        if (r->state == 0) {
            func_8001A050(0x140, &r->pos);
            *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos; /* PS1-layout */
            r->f08 = (u8)(r->f08 + 1);
            func_80032304((u8 *)r, 2, 0);
            func_800334C4((u8 *)r);
            r->f0B = (u8)(r->f0B * 2);
            return;
        }
    }
    func_80032538(r);
    func_800334C4((u8 *)r);
    func_80114F48(r);
}

void func_8011505C(StgRec *, s32);

void func_80114DC4(StgRec *arg0) {
    StgSaved06 *base = &arg0->f2C8;
    s32 temp_v0;
    u8 temp_a0;

    if (arg0->fA7 < 0) {
        *(Bytes8 *)&((StgMove *)arg0)->pos2 = *(Bytes8 *)&((StgMove *)arg0)->pos; /* PS1-layout */
        func_8011505C(arg0, arg0->f0B >> 1);
        temp_a0 = arg0->f0B - 1;
        temp_v0 = temp_a0 * 0x32;
        arg0->f0B = temp_a0;
        arg0->pos.x = (u16)arg0->f2C8.pos.x + ((arg0->f44 * temp_v0) >> 0xC);
        arg0->pos.y = (u16)arg0->f2C8.pos.y + ((arg0->f46 * temp_v0) >> 0xC);
        arg0->pos.z = (u16)arg0->f2C8.pos.z + ((arg0->f48 * temp_v0) >> 0xC);
        if (arg0->f0B == 0) {
            arg0->f08 += 1;
        }
    }
    base->f14 = arg0->f0B;
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}

void func_8001B2F0(s16 arg0);

void func_80114EE4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    arg0[0xC] = 1;
    func_80031824(arg0);
    func_8001B2F0(0x12);
}

s32 func_80049C24(void);

s32 func_80114F10(StgRec *arg0) {
    if ((arg0->f2C8.f08 & (0xFFu << 24)) == 0) {
        return func_80049C24() != 0;
    }
    return 1;
}

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_80114F48(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->f180[4], 0x20, 0, 0xA000, arg0->f01, (u8 *)&arg0->f2C8 + 8 /* PS1-layout */, 0x64000010, 0, 0);
    arg0->f2C8.f08 = 0;
}

void func_80114FA8(StgRec *arg0, s32 arg1) {
    StgRec *c = (StgRec *)func_80031518();

    if (c != 0) {
        c->f00 = 1;
        c->f02 = 0x16;
        c->f03 = (u8)arg1;
        c->fB8 = PS1_A(arg0);
        *(Bytes8 *)((u8 *)c + 0xAC) = *(Bytes8 *)&arg0->pos; /* PS1-layout */
        *(Bytes8 *)&((StgMove *)c)->rot = *(Bytes8 *)&((StgMove *)arg0)->rot; /* PS1-layout */
        c->fB4 = 0x808080;
        arg0->f2C8.f10 |= 1 << arg1;
    }
}

void func_8011505C(StgRec *arg0, s32 arg1) {
    arg0->f2C8.f10 &= ~(1 << arg1);
}


INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115078);

void func_80115128(StgRec *r) {
    u8 v;

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    *(u32 *)&r->f15C = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f10 = 0;
    r->f44 = 0;
    r->f46 = 0;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    func_800322A8((u8 *)r, 0x10, 0);
    if (*(u8 *)&r->f0C != 0xFF) {
        v = r->f08 + 1;
    } else {
        v = 6;
        *(u32 *)&r->f08 = 0; /* PS1-layout */
    }
    r->f08 = v;
    *(u32 *)&r->f0C = 0; /* PS1-layout */
}

void func_80032488(void *rec);

void func_801151D8(StgRec *arg0) {
    u8 temp_v0;

    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, 0x61, 0, 0);
    temp_v0 = arg0->f0F;
    arg0->f0F = (u8) (temp_v0 + 1);
    if ((s8) temp_v0 == 0x2D) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

void func_80115248(void *arg0) {
    func_80032488(arg0);
}

void func_80030150(s32 *fix, s16 *pos);

void func_80115268(StgRec *arg0) {
    arg0->f20 += 0xFFC00000;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
    func_80032488(arg0);
}

extern u32 D_800C4C6C[];

void func_801152B0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgMove *src = PS1_P(StgMove, D_800C4C6C[0]);

    m->pos = src->pos;
    m->fix.x = src->fix.x;
    m->fix.y = src->fix.y + 0x02600000;
    m->fix.z = src->fix.z;
    func_80030150((s32 *)&m->fix, (s16 *)&m->pos);
    func_80032488((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115330);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801153B0);

extern u32 D_80125554[];

void func_801154E4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    arg0->f15E = 0x4210;
    PS1_FN(StgFn, D_80125554[arg0->f08])(arg0);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);

void func_80115524(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f56 = 0xC00;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f44 = 0x1640;
    arg0->f46 = -0x10B0;
    *(s16 *)((u8 *)arg0 + 0x4C) = -0x40; /* PS1-layout */
    arg0->f78 = 0;
    arg0->f10 = 0;
    arg0->f158 = 0x02000200;
    arg0->f48 = 0;
    arg0->f4E = 0x30;
    *(s16 *)((u8 *)arg0 + 0x50) = 0; /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 += 1;
}

void func_801155C8(StgRec *h) {
    void *arg0 = (void *)h;
    func_80032488(arg0);
}

void func_80032488(void *rec);

void func_80032488(void *rec);

void func_80032488(void *rec);

void func_801155E8(StgRec *arg0) {
    s32 t;

    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    t = (s32)arg0->f20 - (arg0->f46 << 12);
    arg0->f20 = t;
    arg0->pos.y = t >> 16;
    arg0->f44 = arg0->f44 + arg0->f4C;
    arg0->f46 = arg0->f46 + arg0->f4E;
    arg0->f48 = arg0->f48 + arg0->f50;
    func_80032488(arg0);
}

void func_80115670(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    *(s16 *)(arg0 + 0x4C) = -0x40;
    arg0[0x8] = 4;
    func_80032488(arg0);
}

extern u32 D_800C4C70;

void func_8011569C(StgRec *r) {
    StgMove *o;
    s32 t;

    *(u16 *)&r->f44 = (u16)(*(u16 *)&r->f44 + *(u16 *)&r->f4C);
    *(u16 *)&r->f46 = (u16)(*(u16 *)&r->f46 + *(u16 *)&r->f4E);
    *(u16 *)&r->f48 = (u16)(*(u16 *)&r->f48 + *(u16 *)&r->f50);
    func_8002FEA4((u8 *)r, (s32)(s16)((s32)*(u16 *)&r->f44 * -1), 0, 0);
    t = r->f20 - (s32)((u32)r->f46 << 12);
    r->f20 = t;
    r->pos.y = (s16)(t >> 16);
    func_80032488((u8 *)r);
    o = PS1_P(StgMove, D_800C4C70);
    o->fix.x = r->f1C;
    o->fix.y = (s32)(r->f20 + 0x02600000);
    o->fix.z = r->f24;
    func_80030150((s32 *)&o->fix, (s16 *)&o->pos);
}

extern u32 D_80125568[];

void func_80115764(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80125568[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801157A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801158B8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011594C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115A58);

extern u32 D_80125580[];

void func_80115ABC(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 temp_a1;
    u8 temp_v0;

    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos; /* PS1-layout */
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    temp_a1 = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = temp_a1;
    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125580[((StgRec *)obj)->f08])(((StgRec *)obj), temp_a1);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)obj), 0xC, 0x200, 0);
    }
    temp_v0 = ((StgRec *)obj)->f0B;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->f0B = (u8)(temp_v0 + 1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115BAC);

void func_80115CAC(StgRec *arg0, s32 arg1) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80115E04(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115D04);

void func_80115DE4(StgRec *arg0, s32 arg1) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115E04);

void func_80115EE0(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

void func_80116AD4(void *, void *);
extern u32 D_801255A0[];

void func_80115F34(ObjHdr *h) {
    u8 *temp_s1;

    temp_s1 = (u8 *)(StgRec *)h + 0x4E0;
    PS1_FN(StgFn, D_801255A0[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80116AD4((StgRec *)h, temp_s1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80115FA8);

void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);

void func_80116048(StgRec *arg0) {
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)arg0->f4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        func_80116A8C(arg0, temp_s1, 0);
        arg0->f10C = 0x14;
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801160B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011611C);

extern s32 D_800C4C58;

void func_8011620C(StgRec *arg0) {
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)arg0->f4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        func_80116A8C(arg0, temp_s1, 6);
        arg0->state++;
    }
    if (D_800C4C58 == 0x23A) {
        func_80116A8C(arg0, temp_s1, 7);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116294);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116304);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116394);

void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);

void func_80116424(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0;

    if (arg0->state == 0) {
        arg0->pos.x = -0x39;
        arg0->pos.y = 0x1D;
        arg0->pos.z = -0x352;
        func_80116A8C(arg0, t, 0xC);
        arg0->state++;
    }
}

void func_80116488(StgRec *arg0) {
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)arg0->f4E0;
    if (arg0->state == 0) {
        ((StgMove *)arg0)->pos.x = 0;
        ((StgMove *)arg0)->pos.y = 0;
        ((StgMove *)arg0)->pos.z = -0x32;
        func_800322A8((u8 *)arg0, 7, 0);
        func_80116A8C(arg0, temp_s1, 0xD);
        arg0->state++;
    }
    if (D_800C4C58 == 0x78) {
        func_80116A8C(arg0, temp_s1, 0xE);
    }
}

void func_80116520(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->pad115[3] = 8;
        arg0->state += 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116570);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011661C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116760);

extern s32 D_800C4C58;
void func_80032488(void *);
void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);

void func_8011680C(StgRec *h) {
    void *temp_s1;
    s32 temp_v1;

    temp_s1 = (u8 *)h + 0x4E0;
    if (((u8 *)h)[0x0A] == 0) {
        func_800322A8((u8 *)h, 0xC, 0);
        *(s16 *)((u8 *)h + 0x14) = 0x14;
        *(s16 *)((u8 *)h + 0x54) = 0;
        *(s16 *)((u8 *)h + 0x56) = 0;
        *(s16 *)((u8 *)h + 0x58) = 0;
        *(s16 *)((u8 *)h + 0x16) = 0;
        *(s16 *)((u8 *)h + 0x18) = -0x46;
        func_80116A8C((u8 *)h, (StgTabRec *)temp_s1, 0x17);
        func_80032488((u8 *)h);
        ((u8 *)h)[0x0A] = (u8)(((u8 *)h)[0x0A] + 1);
    }
    temp_v1 = D_800C4C58;
    if (temp_v1 == 0x8E) {
        func_80116A8C((u8 *)h, temp_s1, 0x1A);
        temp_v1 = D_800C4C58;
    }
    if (temp_v1 == 0xA5) {
        func_80116A8C((u8 *)h, (StgTabRec *)temp_s1, 0x17);
    }
}

void func_801168E0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xd, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011692C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116994);

void func_80116A40(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xf, 0);
        arg0->state++;
    }
}

extern s32 D_801257A4[];
extern s32 D_80125810[];

void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2) {
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f0C = D_801257A4[arg2];
    arg1->f10 = D_80125810[arg2];
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116AD4);

extern u8 D_800C4C48[];
extern u32 D_8012587C[];
typedef void StgFnScene(StgRec *, u8 *, u8 *);

void func_80116C20(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    PS1_FN(StgFnScene, D_8012587C[arg0->f08])(arg0, D_800C4C48, (u8 *)arg0 + 0x440); /* PS1-layout: dispatcher arg at +0x440 */
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032488((u8 *)arg0);
    }
    if (arg0->pos.y >= -0x7FF) {
        func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116D28);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80116DD4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011710C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80117160);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80117290);

void func_80117784(u8 *arg0) {
    func_8003187C(arg0);
}

void func_801177A4(u8 *arg0) {
    u8 cnt = arg0[0xA];

    if (cnt == 0) {
        arg0[0xA] = cnt + 1;
        arg0[0xAC] = 0;
        *(u16 *)(arg0 + 0x440) |= 0x20;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801177D0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80117BF0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80117DF4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80117F4C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801180F8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011837C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80118708);

s32 func_801187D4(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031618();
    if (temp_v0 != NULL) {
        temp_v0[0] = 5;
        temp_v0[2] = 0x80;
        temp_v0[3] = 0x42;
        temp_v0[0xC] = 1;
        temp_v0[0xD] = 1;
        if (arg0->fA6 == 1) {
            *(StgPos *)(temp_v0 + 0x38) = *(StgPos *)((u8 *)arg0 + 0x1A8); /* PS1-layout */
            return 0;
        }
        *(StgPos *)(temp_v0 + 0x38) = *(StgPos *)((u8 *)arg0 + 0x1D0); /* PS1-layout */
    }
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80118884);

u8 *func_80031498(void);
void func_8005D620(u8 *, s32, s32, s32, s32);

s32 func_801188E4(StgRec *arg0) {
    u8 *rec;
    u8 *temp_v0;
    u8 temp_a0;

    rec = (u8 *)arg0; /* PS1-layout: byte offsets into the record and the new object */
    temp_v0 = func_80031498();
    if (temp_v0 != NULL) {
        temp_v0[0x00] = 1;
        temp_v0[0x02] = 0xD;
        temp_v0[0x04] = 1;
        temp_v0[0x03] = 0;
        temp_a0 = rec[0xA4];
        temp_v0[0x0F] = 1;
        temp_v0[0x0C] = temp_a0;
        *(s32 *)(temp_v0 + 0x1C) = (s32)((u32)*(s16 *)(rec + 0x14) << 16);
        *(s32 *)(temp_v0 + 0x20) = (s32)((u32)*(s16 *)(rec + 0x16) << 16);
        *(s32 *)(temp_v0 + 0x24) = (s32)((u32)*(s16 *)(rec + 0x18) << 16);
        *(u16 *)(temp_v0 + 0x56) = *(u16 *)(rec + 0x56);
        func_80030150((s32 *)(temp_v0 + 0x1C), (s16 *)(temp_v0 + 0x14));
        *(u16 *)(temp_v0 + 0xB0) = 0;
        *(u16 *)(temp_v0 + 0x6E) = 0;
        func_8005D620(temp_v0, 0, 0, 0x50, 0x305880);
    } else {
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801189B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80118B2C);

extern u32 D_801258DC[];

void func_80118CE4(StgRec *arg0) {
    PS1_FN(StgFn, D_801258DC[arg0->f08])(arg0);
}

void func_80118D20(StgRec *r) {
    *(u32 *)&r->pos.z = 0x1000; /* PS1-layout */
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f40 = 0x02808080;
    r->f0C = 0;
    r->f0D = 0;
    r->f08 = (u8)(r->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80118D9C);

void func_80118E90(u8 *arg0) {
    func_80031A4C(arg0);
}

extern u32 D_801258E8[];

void func_80118EB0(StgRec *arg0) {
    PS1_FN(StgFn, D_801258E8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80118EEC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801191A4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80119210);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80119338);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801193A4);

void func_801194C8(void) {}

void func_801194D0(void) {}

extern u32 D_80125914[];

void func_801194D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80125914[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80119514);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801196E8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801197D0);

void func_8001D854(u8);
void func_8001DA8C(u32);
void func_80031A4C(u8 *arg0);
extern s16 D_800AD146;

void func_80119AF8(StgRec *arg0) {
    s32 temp_v0;

    if (arg0->f09 == 0) {
        D_800AD146 = 0x7F;
        func_8001D854(0x10);
        *(s32 *)&arg0->pos = 0x12C;
        arg0->f09 = (u8) (arg0->f09 + 1);
        return;
    }
    temp_v0 = *(s32 *)&arg0->pos - 1;
    *(s32 *)&arg0->pos = temp_v0;
    if (temp_v0 == 0) {
        func_8001DA8C(0x628U);
        func_80031A4C((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80119B78);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80119C8C);

extern u32 D_80125A5C[];

void func_80119EC0(StgRec *arg0) {
    PS1_FN(StgFn, D_80125A5C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80119EFC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011A114);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011A14C);

void func_8011A1FC(void) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011A204);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011A2B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011A59C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011A7D8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011AA10);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011ABA8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011AC6C);

extern u32 D_80125A6C[];

void func_8011AD50(StgRec *arg0) {
    PS1_FN(StgFn, D_80125A6C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011AD8C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011ADD0);

extern u32 D_80125A74[];

void func_8011AFD0(StgRec *arg0) {
    PS1_FN(StgFn, D_80125A74[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011B00C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011B164);

void func_80031988(u8 *);
void func_800319F4(u8 *);
extern u32 D_8012BB20[];

void func_8011B3E0(StgRec *h) {
    u32 *var_s0;
    u32 temp_a0;
    s32 var_s1;

    var_s1 = 0;
    var_s0 = D_8012BB20;
    do {
        temp_a0 = *var_s0;
        var_s0 += 1;
        var_s1 += 1;
        func_80031988(PS1_P(u8, temp_a0));
    } while (var_s1 < 6);
    func_800319F4((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011B444);

extern u32 D_8012BB24;
extern u32 D_8012BB28;
extern u32 D_8012BB2C;
extern u32 D_8012BB30;
extern u32 D_8012BB34;

void func_8011B4E0(s32 arg0) {
    s32 i;

    if (arg0 < 0x9C) {
        PS1_P(StgRec, D_8012BB20[0])->f0F = 1;
    }
    if (arg0 < 0x7D) {
        PS1_P(StgRec, D_8012BB24)->f0F = 1;
    }
    if (arg0 < 0x5E) {
        PS1_P(StgRec, D_8012BB28)->f0F = 1;
    }
    if (arg0 < 0x3E) {
        PS1_P(StgRec, D_8012BB2C)->f0F = 1;
    }
    if (arg0 < 0x1F) {
        PS1_P(StgRec, D_8012BB30)->f0F = 1;
    }
    if (arg0 == 0) {
        PS1_P(StgRec, D_8012BB34)->f0F = 1;
        for (i = 0; i < 6; i++) {
            *(u16 *)((u8 *)PS1_P(u8, D_8012BB20[i]) + 0x26) = 1;
        }
    }
}

extern u32 D_8012B22C[];

void func_8011B5B4(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B22C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011B5F0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011B998);

void func_8011BE10(void) {}

void func_8011BE18(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

void func_8011BE3C(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_8011BE6C(void) {}

void func_8011BE74(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

void func_8011BEC8(void *arg0) {
    func_8011C060(arg0);
}

void func_8011BEE8(void *arg0) {
    func_8011C060(arg0);
}

extern u8 D_8012B0F7[];
extern u8 D_8012B0F9[];

void func_8011BF08(u8 *arg0) {
    func_800341BC(arg0 + 0x14, D_8012B0F7[arg0[3] * 0x2C], 0, 0x8000, arg0[1], arg0 + 0xC4, D_8012B0F9[arg0[3] * 0x2C] | 0x040A0000, 0, 0x80);
    *(u32 *)(arg0 + 0xC4) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011BFB0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C060);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C0CC);

extern u32 D_8012B674[];

void func_8011C1AC(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B674[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C1E8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C478);

void func_8011C5B8(u8 *arg0) {
    func_800318D8(arg0);
}

void func_8011C5D8(void) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C5E0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C618);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C694);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011C890);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011CA58);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011CBE4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011CEB4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011CFE8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011D18C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011D2B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011D4AC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011D720);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011D82C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011DAC0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011DC0C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011DEA8);

void func_8011DF9C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_8011DFF4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011E030);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011E128);

extern u32 D_8012B6E0[];

void func_8011E228(StgRec *r) {
    if (func_8001DA58(4U) != 0) {
        r->f00 |= 2;
    }
    PS1_FN(StgFn, D_8012B6E0[r->f09])(r);
    *(Bytes8 *)((u8 *)r + 0xAC) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    if (*(u16 *)&r->fBC & 1) {
        r->f09 = 0;
        *(u16 *)&r->state = 0;
        *(u16 *)&r->fBC &= 0xFFFE;
    }
}

void func_8011E2D8(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011E2F8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011E36C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011E75C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011E7E8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011EA08);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011ED24);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011EEBC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F1B4);

extern u32 D_8012B82C[];

void func_8011F2B0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B82C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F2EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F3DC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F454);

extern u32 D_8012B848[];

void func_8011F504(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8012B848[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F540);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F688);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F7A0);

void func_8011F968(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011F988);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011FABC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011FB34);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011FC94);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8011FE3C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120248);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120368);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801203D4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8012047C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801205C4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_8012067C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801207D4);

void func_80120890(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_8012B910[];

void func_801208B0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B910[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801208EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120968);

void func_80120A0C(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120A2C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120AAC);

typedef void StgVoidFn(void);

extern u32 D_8012B92C[];
extern u32 D_8012B93C[];

void func_80120C9C(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgVoidFn, D_8012B92C[((StgRec *)h)->f03])();
    } else {
        PS1_FN(StgVoidFn, D_8012B93C[((StgRec *)h)->f03])();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120D08);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120E00);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80120F3C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80121060);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801211A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801212C8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80121378);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801214A4);

extern u32 D_8012B94C[];
extern u32 D_8012B950[];

void func_80121560(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgVoidFn, D_8012B94C[((StgRec *)h)->f03])();
    } else {
        PS1_FN(StgVoidFn, D_8012B950[((StgRec *)h)->f03])();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801215CC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_801216D8);
