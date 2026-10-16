#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "objhdr.h"

#include "psyq/libc.h"

#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */

extern u32 D_80113E9C;
extern s16 D_80113EA0;

extern u32 D_80113E94;
extern s16 D_80113E98;

extern u32 D_80113EB4;
extern s16 D_80113EB8;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_80113EAC;
extern s16 D_80113EB0;

void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_8010DAA0;
extern StgEnt8 D_8010DAA8[];

void func_8010758C(StgRec *);
void func_80107668(StgRec *);
s32 func_800302E4(u8 *, u8 *);

void func_8010603C(StgRec *arg0);
void func_8010617C(StgRec *);

void func_80105108(StgRec *);
void func_80105290(StgRec *);

void func_8001DF10(void *);
extern u8 D_8010D938[];

void func_800322A8(u8 *, s32, s32);

s16 func_80104DFC(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

extern s8 D_800B5320;
extern s32 D_8010C608;
extern s32 D_8010C79C;
extern s32 D_8010C7B8;
extern s32 D_8010C80C;
extern s32 D_8010C810;
extern s32 D_8010C884;

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010021C);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80100224);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010022C);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010026C);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80100378);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801004B4);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80100724);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010076C);

void func_801007A8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_8010C608);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_8010C79C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_8010C7B8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_8010C80C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_8010C810);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_8010C884);
    D_800B5320 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80100818);

void func_80100A20(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_8010DAA0, (u8 *)&D_8010DAA8[D_800C1B62]);
    D_800989FC = 0;
}

extern u8 D_800989F8[];
extern u32 D_8010D204[];
extern u32 D_8010D950[];
typedef s32 StgFnR(StgRec *);

s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);
void func_80100A6C(void) {
    if (func_8001DA58(0x1FFU) == 0) {
        if (D_800C1B62 != 0xB) {
            PS1_FN(StgFnR, D_8010D950[D_800C1B61[0]])((StgRec *)D_800989F8);
        } else {
            func_8001DA8C(0x1FFU);
        }
    }
    if (func_8001DA58(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_8010D204[D_800C1B62])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

void func_80100B30(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D938);
        arg0->f04++;
    }
}

void func_80017C30(u32);
extern s32 D_8010D940;
extern u32 D_80098A58;

void func_80100B84(StgRec *arg0) {
    u8 var_v0;

    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x4DU) == 0) {
            func_8001DA8C(0x4DU);
            func_8001DDE4(0x48);
            return;
        }
        func_8001DF10(&D_8010D940);
        if (func_8001DA58(0x70U) == 0) {
            func_8001DA8C(0x70U);
            func_80017C30(2);
        }
        var_v0 = 1;
        arg0->f04 = var_v0;
        return;
    case 1:
        if ((func_8001DA58(0x4EU) != 0) && !(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x4EU);
            func_8001DDE4(0x49);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_8001E20C(s32);
s32 func_8001DA58(u32 arg0);
extern s32 D_8010D948;

void func_80100C68(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(&D_8010D948);
        if (func_8001DA58(0x6F) == 0) {
            func_8001E20C(0);
            func_8001E20C(1);
            func_8001E20C(2);
        }
        arg0->f04++;
    }
}

void func_80100CE4(StgRec *arg0) {}

void func_80100CEC(StgRec *arg0) {}

void func_80100CF4(StgRec *arg0) {}

s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);

void func_80100CFC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        if ((func_8001DA58(0x33) == 0) && (func_8001DA58(0x21) != 0)) {
            func_8001DDE4(0x56);
            func_8001DA8C(0x33U);
        }
        arg0->f04 = 0xFF;
    }
}

void func_80100D68(StgRec *arg0) {}

void func_80100D70(StgRec *arg0) {}

void func_8001DF10(void *);
extern u8 D_8010D8C0[];

void func_80100D78(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8C0);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D8E0[];

void func_80100DC4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8E0);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D900[];

void func_80100E10(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D900);
        arg0->f04 = 0xFF;
    }
}

void func_80100E5C(StgRec *arg0) {}

extern s32 D_8010D920;

void func_80100E64(StgRec *arg0) {
    if (arg0->f04 == 0) {
        if ((func_8001DA58(0x33) == 0) && (func_8001DA58(0x21) != 0)) {
            func_8001DDE4(0x56);
            func_8001DA8C(0x33);
        } else {
            func_8001DF10(&D_8010D920);
        }
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D928[];

void func_80100EE8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D928);
        arg0->f04 = 0xFF;
    }
}

void func_80100F34(StgRec *arg0) {}

extern u8 D_8010D8C8[];

void func_80100F3C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8C8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D8E8[];

void func_80100F88(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8E8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D908[];

void func_80100FD4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D908);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D8D0[];

void func_80101020(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8D0);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D8F0[];

void func_8010106C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8F0);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D910[];

void func_801010B8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D910);
        arg0->f04 = 0xFF;
    }
}

void func_80101104(StgRec *arg0) {
    if (arg0->f04 == 0) {
        arg0->f04 = 0xFF;
    }
}

void func_80101120(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D928);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D8D8[];

void func_8010116C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8D8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D8F8[];

void func_801011B8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D8F8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010D918[];

void func_80101204(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010D918);
        arg0->f04 = 0xFF;
    }
}

void func_8001EB98(u8 *);
s32 func_8001DA58(u32 arg0);
extern u8 D_8010D974[];

s32 func_80101250(StgRec *arg0) {
    if (arg0->f04 == 0) {
        if (func_8001DA58(0x235U) != 0) {
            func_8001DA8C(0x7E2U);
            func_8001DA8C(0x7E3U);
            func_8001DA8C(0x7E4U);
            func_8001DA8C(0x7E8U);
        } else if (func_8001DA58(0x22DU) == 0) {
            if ((func_8001DA58(0x22CU) != 0) && (func_8001DA58(0x22EU) == 0)) {
                func_8001EB98(D_8010D974);
            }
        } else if ((func_8001DA58(0x22CU) != 0) && (func_8001DA58(0x22EU) == 0)) {
            func_8001DDE4(0x54);
            arg0->f04 = 0xFFU;
        }
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

s32 func_80101340(StgRec *arg0) {
    if (arg0->f04 == 0 && func_8001DA58(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

s32 func_801013A0(StgRec *arg0) {
    if (arg0->f04 == 0 && func_8001DA58(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80101400);

void func_8001DCD0(u32 arg0);
void func_8010157C(void);

s32 func_801014E4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        if ((func_8001DA58(0x2AU) != 0) && (func_8001DA58(0x249U) == 0)) {
            func_8001DCD0(0x22D);
        } else if (func_8001DA58(0x239U) != 0) {
            func_8010157C();
        }
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

s32 func_8010155C(StgRec *arg0) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u16 D_800C1B72[];
extern u8 D_8010DB08[];
extern u8 D_8010DB0C[];

void func_8010157C(void) {
    s32 hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    hi = func_8001DA58(0x23BU);
    sel = (hi * 2) | func_8001DA58(0x23AU);
    /* matching form: each arm takes its own pointer to the timer and the reset tail is written in each arm (one shared pointer or a goto tail moves the registers) */
    switch (sel & 0xFF) {
    case 0: {
        u16 *t = D_800C1B72;
        if (*t >= 0xBU) {
            func_8001DA8C(0x23AU);
            func_8001DCD0(0x23BU);
            *t = 0;
        }
        break;
    }
    case 1: {
        u16 *t = D_800C1B72;
        if (*t >= 0x15U) {
            func_8001DCD0(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    case 2: {
        u16 *t = D_800C1B72;
        if (*t >= 0x1FU) {
            func_8001DA8C(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    }
    if (D_800C1B61[0] == 8) {
        cnt = D_8010DB0C + (sel & 0xFF);
        base = 0xA;
    } else {
        cnt = D_8010DB08 + (sel & 0xFF);
        base = 2;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            func_8001EB98(D_8010D974 + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

void func_80101724(StgRec *arg0) {
    u8 *temp_v1_2;
    StgRec *temp_v1;
    StgRec *temp_v1_3;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 5;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(u8, *(u32 *)&arg0->f38);
        *temp_v1_2 &= 0xFD;
    }
    if (arg0->f10 == 0xC8) {
        temp_v1_3 = PS1_P(StgRec, arg0->f2C);
        temp_v1_3->state = (u8) (temp_v1_3->state + 1);
    }
    if (arg0->f10 == 0x15F) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 0;
        temp_v1->state = 0;
        temp_v1->f20 = 0;
    }
}

void func_801017B0(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 1;
        temp_v1->f1C = 0xF0420000;
        temp_v1->state = 0;
        temp_v1->f24 = 0xFF380000;
    }
}

void func_801017E8(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 2;
        temp_v1->f1C = 0xF0920000;
        temp_v1->state = 0;
        temp_v1->f24 = 0xFD120000;
    }
    if (arg0->f10 == 0x64) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0D = 0;
    }
    if (arg0->f10 == 0x19) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 1;
    }
    if (arg0->f10 == 0x82) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
    if (arg0->f10 == 0x8C) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 1;
    }
    if (arg0->f10 == 0x13B) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
}

void func_801018AC(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f34);
        temp_v1->f56 = 0xA8C;
        temp_v1->f1C = 0xEF980000;
        temp_v1->f09 = 0;
        temp_v1->state = 0;
        temp_v1->f24 = 0xFCAE0000;
    }
}

void func_801018E8(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0x78) {
        temp_v1 = PS1_P(StgRec, arg0->f34);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
    }
}

void func_80101920(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f1C = 0xF0920000;
        temp_v1->f24 = 0xFD120000;
        temp_v1->f09 = 0;
        temp_v1->state = 0;
        temp_v1->f56 = 0x320;
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 2;
        temp_v1->f1C = 0xF0600000;
        temp_v1->f24 = 0xFD440000;
        temp_v1->state = 0;
        temp_v1->f56 = 0x258;
    }
}

void func_80101984(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
    if (arg0->f10 == 0x22) {
        PS1_P(StgRec, arg0->f30)->f0D = 1;
    }
    if (arg0->f10 == 0x3C) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0D = 0;
    }
    if (arg0->f10 == 0xF) {
        PS1_P(StgRec, arg0->f30)->f0C = 1;
    }
    if (arg0->f10 == 0x9F) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
}

void func_80101A1C(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f34);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
    if (arg0->f10 == 0x19) {
        PS1_P(StgRec, arg0->f34)->f0D = 1;
    }
    if (arg0->f10 == 0x37) {
        temp_v1 = PS1_P(StgRec, arg0->f34);
        temp_v1->f0D = 0;
    }
    if (arg0->f10 == 0xC8) {
        temp_v1_2 = PS1_P(StgRec, arg0->f34);
        temp_v1_2->f09 = 4;
        temp_v1_2->state = 0;
    }
}

void func_80101A9C(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f09 = 3;
        temp_v1->state = 0;
        temp_v1->fFC = 0xC;
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 1;
        temp_v1->f0E = 1;
    }
    if (arg0->f10 == 0x55) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
}

void func_80101AF8(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f2C);
        temp_v1_2->f09 = 3;
        temp_v1_2->state = 0;
    }
}

void func_80101B30(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;
    StgRec *temp_v1_3;
    StgRec *temp_v1_4;
    StgRec *temp_v1_5;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 2;
        temp_v1->f1C = 0xF0920000;
        temp_v1->f24 = 0xFCE00000;
        temp_v1->state = 0;
        temp_v1->f56 = 0x514;
        temp_v1_2 = PS1_P(StgRec, arg0->f2C);
        temp_v1_2->f1C = 0xF0C40000;
        temp_v1_2->f24 = 0xFD440000;
        temp_v1_2->f56 = 0x258;
        temp_v1_3 = PS1_P(StgRec, arg0->f34);
        temp_v1_3->f0D = 1;
        temp_v1_3->f09 = 3;
        temp_v1_3->state = 0;
    }
    if (arg0->f10 == 5) {
        temp_v1_4 = PS1_P(StgRec, arg0->f2C);
        temp_v1_4->f09 = 4;
        temp_v1_4->state = 0;
    }
    if (arg0->f10 == 0x3C) {
        temp_v1_3 = PS1_P(StgRec, arg0->f34);
        temp_v1_3->f0D = 0;
    }
    if (arg0->f10 == 0x41) {
        temp_v1_5 = PS1_P(StgRec, arg0->f30);
        temp_v1_5->f09 = 4;
        temp_v1_5->state = 0;
    }
}

void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *rec);
void func_8001F20C(u8 *, u8 *);
extern u8 D_8010DB10[];
extern u8 D_8010DCF0[];
extern u8 D_8010DD68[];

void func_80101C00(void) {
    u8 *var_s0;
    s32 var_s1;

    func_8001E6C0(0, 0, 0);
    var_s1 = 0;
    func_8001F20C(D_8010DD68, D_8010DB10);
    var_s0 = D_8010DCF0;
    do {
        func_8001EAE8(var_s0);
        var_s1 += 1;
        var_s0 += 0x14;
    } while (var_s1 < 7);
}

void func_80101C70(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80101CB0);

void func_80101EFC(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f09 = 6;
        temp_v1->state = 0;
        temp_v1->f0D = 1;
    }
    if (arg0->f10 == 0x64) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0D = 0;
    }
    if (arg0->f10 == 0xA) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 1;
    }
    if (arg0->f10 == 0x5A) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
    if (arg0->f10 == 0x69) {
        temp_v1_2 = PS1_P(StgRec, arg0->f30);
        temp_v1_2->f0C = 1;
        temp_v1_2->f0E = 1;
    }
    if (arg0->f10 == 0xA3) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
}

void func_80101FBC(StgRec *arg0) {
    StgRec *t;

    if (arg0->f10 == 0) {
        t = PS1_P(StgRec, arg0->f28);
        t->f09 = 3;
        t->state = 0;
        t = PS1_P(StgRec, arg0->f2C);
        t->f09 = 6;
        t->state = 0;
        t->f0D = 1;
        t = PS1_P(StgRec, arg0->f34);
        t->f09 = 5;
        t->state = 0;
        t->f0D = 1;
    }
    if (arg0->f10 == 0x20) {
        t = PS1_P(StgRec, arg0->f2C);
        t->f0D = 0;
    }
    if (arg0->f10 == 0x34) {
        t = PS1_P(StgRec, arg0->f34);
        t->f0D = 0;
    }
    if (arg0->f10 == 0x6E) {
        t = PS1_P(StgRec, *(u32 *)&arg0->f38); /* PS1-layout: the word at 0x38 is an object address here */
        t->f09 = 1;
        t->state = 0;
    }
    if (arg0->f10 == 0xAF) {
        func_80017C30(0xA);
    }
}

void func_80017C30(u32);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);

void func_8010208C(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;
    StgRec *temp_v1_3;

    if (arg0->f10 == 0) {
        func_80017C30(2);
        func_8003187C(PS1_P(u8, arg0->f28));
        func_8003187C(PS1_P(u8, arg0->f2C));
        func_80031824(PS1_P(u8, arg0->f34));
        func_80031824(PS1_P(u8, *(u32 *)&arg0->f38));
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f56 = 0x65E;
        temp_v1->f09 = 7;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f24);
        temp_v1_2->f09 = 1;
        temp_v1_2->state = 0;
    }
    if (arg0->f10 == 0x4B) {
        temp_v1_3 = PS1_P(StgRec, arg0->f24);
        temp_v1_3->state = (u8)(temp_v1_3->state + 1);
    }
}

void func_80102148(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 5) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 1;
        temp_v1->f0E = 0;
    }
    if (arg0->f10 == 0x32) {
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f0C = 0;
    }
}

void func_8010218C(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->state += 1;
    }
}

void func_8001E068();
extern u32 D_800C1B1C;
extern u32 D_800C1B24;
extern u16 D_800C1B28;
extern s16 D_800C1B2A;
extern s8 D_800C1B6B;
extern u8 D_8010DDC8;
extern u8 D_8010DEB0;
extern u8 D_8010DF28;

void func_801021BC(void) {
    s32 var_s1;
    u8 *var_s0;
    u16 *temp_a1;

    func_8001E068();
    func_8001E6C0(0, 0, 0);
    var_s1 = 0;
    func_8001F20C(&D_8010DF28, &D_8010DDC8);
    var_s0 = &D_8010DEB0;
    do {
        func_8001EAE8(var_s0);
        var_s1 += 1;
        var_s0 += 0x14;
    } while (var_s1 < 6);
    temp_a1 = &D_800C1B28;
    if ((*temp_a1 & 0xFFFF) != 0xFFFF) {
        *temp_a1 += 1;
    }
    D_800C1B24 = D_800C1B1C;
    if (((u32) D_800C1B1C <= 0x4F19FU) || (D_800C1B6B == 2)) {
        D_800C1B2A = 1;
    }
}

void func_80102294(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
