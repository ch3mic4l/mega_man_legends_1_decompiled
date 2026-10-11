#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"

void func_80103AB0(s32);

s32 func_8003648C(void *, void *);

void func_8010FB38(StgRec *);
void func_8010FB74(StgRec *);

void func_8010FA58(StgRec *);

void func_8001EC0C(void);
void func_8001F070(void);

void func_8010E820(StgRec *);

s16 func_8010A49C(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_800318D8(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_80114350[];
extern u8 D_801144E4[];
extern u8 D_801144E8[];
extern u8 D_80114568[];
extern u8 D_8011458C[];
extern u8 D_801145E0[];
void func_801004BC(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80114350);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_801144E4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_801144E8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80114568);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8011458C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801145E0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100524);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801007B4);

s32 func_8001DA58(u32);

extern TitleCtl D_800989F8;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 D_801150E4[];
extern u32 D_80115124[];

/* The handlers of D_80115124 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

void func_8010089C(void) {
    if (func_8001DA58(0x1FF) == 0) {
        PS1_FN(TitleFnR, D_80115124[D_800C1B61[0]])(&D_800989F8);
    }
    if (func_8001DA58(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_801150E4[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

s32 func_8001DA58(u32);

void func_8010093C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0 && func_8001DA58(2) == 0) {
        func_80103AB0(0x11);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100990);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100BF8);

void func_80100ECC(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x16);
        arg0->f04 = 0xFF;
    }
}

void func_80100F10(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x12);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100F54);

u8 *func_80031418(void);

void func_80101064(TitleCtl *h) {
    u8 *temp_v0;

    if (((StgRec *)h)->f04 == 0) {
        temp_v0 = func_80031418();
        if (temp_v0 != NULL) {
            temp_v0[0] = 1;
            temp_v0[2] = 9;
            temp_v0[4] = 2;
        }
        ((StgRec *)h)->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801010C8);

void func_80101114(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_80101158(TitleCtl *arg0) {}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101160);

void func_801011AC(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_801011F0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x17);
        arg0->f04 = 0xFF;
    }
}

void func_80101234(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x18);
        arg0->f04 = 0xFF;
    }
}

void func_80101278(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x19);
        arg0->f04 = 0xFF;
    }
}

void func_801012BC(TitleCtl *arg0) {}

void func_801012C4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x13);
        arg0->f04 = 0xFF;
    }
}

void func_80101308(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_8010134C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1A);
        arg0->f04 = 0xFF;
    }
}

void func_80101390(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1b);
        arg0->f04 = 0xFF;
    }
}

void func_801013D4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1c);
        arg0->f04 = 0xFF;
    }
}

void func_80101418(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1d);
        arg0->f04 = 0xFF;
    }
}

void func_8010145C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1e);
        arg0->f04 = 0xFF;
    }
}

void func_801014A0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1f);
        arg0->f04 = 0xFF;
    }
}

void func_801014E4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x20);
        arg0->f04 = 0xFF;
    }
}

void func_80101528(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x21);
        arg0->f04 = 0xFF;
    }
}

void func_8010156C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x22);
        arg0->f04 = 0xFF;
    }
}

void func_801015B0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x23);
        arg0->f04 = 0xFF;
    }
}

void func_801015F4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x24);
        arg0->f04 = 0xFF;
    }
}

void func_80101638(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x22);
        arg0->f04 = 0xFF;
    }
}

void func_8010167C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x23);
        arg0->f04 = 0xFF;
    }
}

void func_801016C0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x24);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101704);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101778);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801017D8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101838);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801018B0);

s32 func_801018F8(TitleCtl *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101918);

extern u32 D_8011CA70[];

void func_80101B2C(void) {
    s16 i = 0;

    do {
        PS1_P(StgRec, D_8011CA70[i])->f08 = 2;
        i++;
    } while (i < 4);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101B70);

extern u32 D_80115370[];

void func_80101D18(StgRec *arg0) {
    PS1_FN(StgFn, D_80115370[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101D54);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80102224);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010263C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80102DBC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103578);

void func_80103A88(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103AB0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103BA0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103CC4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103DC4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103EBC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801041C8);

extern u32 D_801166A8[];

void func_80104328(StgRec *arg0) {
    PS1_FN(StgFn, D_801166A8[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104364);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801044A4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104778);

extern u32 D_801166B4[];

void func_8010489C(StgRec *arg0) {
    PS1_FN(StgFn, D_801166B4[arg0->f04])(arg0);
}

void func_801048D8(StgHdlRec *arg0) {}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text", D_80100108);
