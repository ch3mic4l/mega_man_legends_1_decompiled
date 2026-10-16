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

void Cd_enqueue_2(s32, s32, s32);
void func_80017C30(u32);
void func_8001B314(void);
void func_8001DCD0(u32);
void func_8001E6C0(s32, s32, s32);
void func_8001F1DC(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_80063BA8(void);
void func_80102238(void);
void func_80102388(s32 arg0, s32 arg1);
void func_801023D0(s32 arg0);
void func_801023F4(void);
extern u32 D_80098A58;
extern s16 D_80098A72;
extern s8 D_800A395C;
extern u32 D_800BC7F0;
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
extern u8 D_80123130[];
extern u8 D_80123140[];

void func_80101AF4(StgHdlRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (((StgRec *)arg0)->f06) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            func_8001F1DC();
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_80123140);
            arg0->fA4 = PS1_A(D_80123130);
            func_80053A08(0, 0xA);
            func_8001DCD0(0x607U);
            func_8001DCD0(0x608U);
            func_8001DCD0(0x609U);
            func_8001DCD0(0x604U);
            func_801023F4();
            func_80102388(0, 0);
            func_80102388(1, 1);
            func_80102388(2, 2);
            ((StgRec *)arg0)->f06 += 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x608U);
            ((StgRec *)arg0)->f06 += 1;
        }
        break;
    case 2:
        if (func_8001DA58(0x604U) != 0) {
            func_8001DCD0(0x604U);
            func_80017C30(0xA);
            ((StgRec *)arg0)->f06 += 1;
        }
        break;
    case 3:
        if (D_80098A72 == 0) {
            func_801023D0(0);
            func_801023D0(1);
            func_801023D0(2);
            func_80102238();
            D_800C356C = 2; /* stored first in the source (the constant 2 gets its register before 6) */
            D_800C356E = 6;
            D_800C356F = 1;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800A395C = 1;
            func_80042314((u8 *)pl);
            ((StgRec *)arg0)->f00 = 0;
        }
        break;
    }
    if (((StgRec *)arg0)->f06 != 0) {
        if (*PS1_P(u8, arg0->fA4) != 0xFF) {
            PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0); /* PS1-layout: handler word at descriptor +4 */
        }
        if ((((StgRec *)arg0)->f06 != 0) && (((StgRec *)arg0)->f06 < 3U) && (func_8001DE84() != 0)) {
            func_80053A30();
            func_80063BA8();
            Cd_enqueue_2(0, 1, 0);
            func_8001B314();
            func_8001DA8C(0x604U);
            ((StgRec *)arg0)->f06 = 2;
        }
    }
}
