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

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801022D4);

extern u32 D_8010E4B4[];

void func_801024E4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E4B4[arg0->f08])(arg0);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 f20;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
void func_8002F9C4(u8 *, u8 *);
extern u8 D_8010E4A8[];
void func_801026E0(StgRec *);
void func_80102520(StgRec *arg0) {
    StgSub348 *sub = (StgSub348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u32 w;

    arg0->f00 |= 2;
    if (arg0->f03 != 0) {
        func_8002F9C4((u8 *)arg0, &arg0->f03);
    } else {
        func_8002F9C4((u8 *)arg0, 0);
    }
    if (arg0->f02 == 0x26) {
        arg0->f158 = 0x1D701D7;
        w = 0x1D7;
    } else if (arg0->f02 == 0x24 || arg0->f02 == 0x30 || arg0->f02 == 0x42 || arg0->f02 == 0x53 || arg0->f02 == 0x5C || arg0->f02 == 0x44) {
        arg0->f158 = 0x21A021A;
        w = 0x21A;
    } else if (arg0->f02 == 0x5E) {
        arg0->f158 = 0x20001C0;
        w = 0x180;
    } else {
        arg0->f158 = 0x2000200;
        w = 0x200;
    }
    *(u32 *)((u8 *)arg0 + 0x15C) = w; /* PS1-layout */
    arg0->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    if (arg0->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = arg0->pos;
    sub->fA = arg0->f56;
    arg0->f10 = PS1_A(D_8010E4A8);
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f44 = 0;
    arg0->f48 = 0;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f78 = 0;
    arg0->f08 = 1;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f09 = arg0->f0D & 7;
    func_800322A8((u8 *)arg0, 0, 0);
    func_801026E0(arg0);
}

s32 func_80048E6C(u8 *arg0);
typedef struct {
    u8 b[8];
} Bytes8;
void func_80104CA4(StgRec *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_8010DF58[];
extern u32 D_8010E4C0[];
void func_80032488(void *);
u8 func_80104E4C(StgRec *, s32, s32);

void func_801026E0(StgRec *arg0) {
    StgMove *m;
    StgSub *s2;
    u32 *s1;

    s1 = D_8010DF58 + arg0->f02 * 3;
    s2 = &arg0->sub;
    if (func_80104E4C(arg0, 0, arg0->f368) & 0xFF) {
        m = (StgMove *)arg0;
        arg0->fAD = ((u8 *)arg0)[0xAC]; /* PS1-layout */
        *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
        m->fix2 = m->fix;
        *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
        arg0->f15E = 0x4210;
        if (s2->flags & 2) {
            func_80104CA4(arg0);
        }
        PS1_FN(StgFn, D_8010E4C0[arg0->f09])(arg0);
        if (!(arg0->f0D & 0x20)) {
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f20 = (u32)arg0->pos.y << 16;
        }
        if (arg0->fAD != ((u8 *)arg0)[0xAC]) {
            func_800322A8((u8 *)arg0, ((u8 *)arg0)[0xAC], 0);
        } else {
            func_80032488(arg0);
        }
        if (arg0->f00 & 2) {
            func_8002C8CC((u8 *)arg0, s1[0], s1[1], s1[2]);
        }
        if (s2->flags & 2) {
            func_80051B68((u8 *)arg0, 1, -1, 0);
        } else {
            func_80051B68((u8 *)arg0, 3, -1, 0);
        }
    }
}

void func_8010289C(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8010E4E4[];

void func_801028BC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E4E4[arg0->state])(arg0);
}

extern u8 D_8010E4F4[][16];
s32 func_80104DAC(s32);
void func_801028F8(StgRec *arg0) {
    u8 *row = D_8010E4F4[arg0->f0E & 3];

    arg0->fAC = func_80104DAC(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80104D0C(s32);

void func_80102968(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80104D0C(arg0->f02);
        arg0->state++;
    }
}

void func_801029DC(StgRec *arg0) {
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

void func_80102A44(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010E534[];

void func_80102A60(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E534[arg0->state])(arg0);
}

s16 func_80104DFC(StgRec *, s32);

void func_80102A9C(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80104DFC(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8010E5A0[][16];
extern u8 D_8010E560[];
s32 func_80104DBC(u8);
extern u8 D_8010E5C0[];
void func_80102AF4(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010E5A0[0];
    u8 *idx = D_8010E560 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80104DBC(arg0->f02);
        arg0->f44 = func_80104DFC(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80104DAC(arg0->f02);
        row = D_8010E5A0[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80104DBC(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8010E5C0;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_80104E4C(StgRec *, s32, s32);
void func_80102C58(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80104E4C(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80104DAC(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80102D3C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80102D64(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80102DE0(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80104DAC(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80104D0C(s32);

void func_80102E5C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80104D0C(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80104DBC(u8);
void func_80102EC0(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80104DAC(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80104DBC(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80102FA8(StgRec *arg0) {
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

u8 func_80104E4C(StgRec *, s32, s32);
s32 func_80104DBC(u8);
void func_80103064(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104E4C(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80104DBC(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80104DBC(u8);

void func_80103108(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80104DBC(arg0->f02);
    }
}

extern u32 D_8010E5D0[];

void func_8010314C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E5D0[arg0->state])(arg0);
}

void func_80103188(StgRec *arg0) {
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

extern u8 D_8010E5FC[][16];
extern u8 D_8010E5EC[];
void func_801031BC(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010E5FC[0];
    u8 sel = D_8010E5EC[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80104DFC(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80104DFC(arg0, 1);
            arg0->fAC = func_80104DBC(arg0->f02);
        }
        row = D_8010E5FC[0];
        break;
    case 1:
        arg0->fAC = func_80104DAC(arg0->f02);
        row = D_8010E5FC[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80104DBC(arg0->f02);
        row = D_8010E5FC[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

void func_80103328(StgRec *arg0) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (arg0->f362 == 0) {
        if ((arg0->f35C == 0) && (arg0->f360 == arg0->f366)) {
            arg0->f56 = arg0->f352;
            arg0->pos = arg0->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as arg0->f362, so this is always true here); arg0->f362 compiles
         * differently, and StgSubTail has no f1A field */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            arg0->f56 = (tail->fA + 0x800) & 0xFFF;
            arg0->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16; /* codegen: the y store is written before z; the scheduler then emits z first as the original does */
            arg0->f24 = (u32)(s32)arg0->pos.z << 16;
        }
    }
step:
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        arg0->state = 1;
    } else {
        tail->f8--;
        if (tail->f8 == 0) {
            arg0->state = 1;
        } else if (func_80104E4C(arg0, 0x40, 0x64) & 0xFF) {
            arg0->fAC = func_80104DAC(arg0->f02);
            tail->f8 = 0x3C;
            arg0->state = 6;
        }
    }
}

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80104E4C(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_80104DAC(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s16 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? turn < 0 : turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if (turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (func_80104E4C(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_80104DAC(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

void func_8010362C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80103654(StgRec *arg0) {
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

u8 func_80104E4C(StgRec *, s32, s32);
void func_801036FC(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104E4C(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80104DBC(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8010E62C[];

void func_80103788(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E62C[arg0->state])(arg0);
}

void func_801037C4(StgRec *arg0) {
    arg0->f44 = func_80104DFC(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80103820);

void func_80103A48(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_80104E4C(arg0, 0x40, 0x64) & 0xFF) {
        if (arg0->f02 == 0x2A) {
            u8 old = arg0->state;

            arg0->state = 6;
            arg0->f360 = old;
            arg0->f362 = (u8)arg0->fAC;
            return;
        }
        arg0->state = 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    lo = arg0->f354.x;
    half = arg0->f35C;
    cur = arg0->pos.x;
    if ((lo + half) < cur) {
        arg0->pos.x = lo + half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    } else if (cur < (lo - half)) {
        arg0->pos.x = lo - half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    }
    lo2 = *(s16 *)((u8 *)t + 0x10); /* PS1-layout: halfword at 0x358 */
    half2 = t->f16;
    cur2 = arg0->pos.z;
    if ((lo2 + half2) < cur2) {
        arg0->pos.z = lo2 + half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        arg0->pos.z = lo2 - half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    }
    arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f24 = (u32)(s32)arg0->pos.z << 16;
    if (--t->f8 == 0) {
        arg0->state = 1;
    }
}

void func_80103BE8(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80103C10(StgRec *arg0) {
    if (func_80104E4C(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80104DAC(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80103CB8(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80103D1C(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80104DBC(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8010E698[];

void func_80103D6C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E698[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80103DA8(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80104DAC(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80103E94(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104D0C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80104DAC(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_80103F68(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80104DAC(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80104DAC(arg0->f02);
    }
}

u8 func_8010400C(StgRec *arg0) {
    s32 s;

    switch (arg0->sub.f2) {
    case 1:
        s = arg0->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = arg0->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 func_8010400C(StgRec *arg0);
void func_80104090(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010400C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010E6A8[];

void func_80104154(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E6A8[arg0->sub.cnt])(arg0);
}

void func_80104190(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80104DAC(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010427C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104D0C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80104DAC(arg0->f02);
    }
}

void func_80104350(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010400C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010E6B4[];

void func_80104414(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E6B4[arg0->sub.cnt])(arg0);
}

void func_80104450(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80104E4C(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80104DAC(arg0->f02);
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

void func_801045A4(StgRec *arg0) {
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

s32 func_80104DAC(s32);

void func_801045F4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80104DAC(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8010E6CC[];

void func_80104658(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E6CC[arg0->sub.cnt])(arg0);
}

s32 func_80031198(SVECTOR *a, SVECTOR *b);
void func_80039FAC(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern u8 D_800B51B9;
extern u8 D_800B51BA;

void func_80104694(StgRec *arg0) {
    s32 v[3];
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSub *sub;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&arg0->pos;
    v[0] = arg0->pos.x;
    v[1] = arg0->pos.y - 0x30;
    v[2] = arg0->pos.z;
    func_80039FAC(v, 0x100, func_80031198(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    arg0->fAC = func_80104DAC(arg0->f02);
    sub = &arg0->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3);
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_801047F4(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010487C(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80104DAC(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80104934(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

void func_8010498C(StgRec *arg0) {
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

extern u32 D_8010E6E0[];

void func_80104A60(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E6E0[arg0->sub.cnt])(arg0);
}

void func_80104A9C(StgRec *arg0) {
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

void func_80104B84(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80104C04(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80104DAC(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80104CA4(StgRec *arg0) {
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

s32 func_80104D0C(s32 arg0) {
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

s32 func_80104DAC(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80104DBC(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8010E438[];

s16 func_80104DFC(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8010E438[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80104E4C);

extern u32 D_8010E6EC[];

void func_80104EF4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;


    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    PS1_FN(StgFn2, D_8010E6EC[arg0->f08])(arg0, (s32 *)((u8 *)arg0 + 0x328) /* PS1-layout */);
    if (*(u8 *)&arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}


void func_80104FE4(StgRec *arg0, s32 *arg1) {
    arg0->f00 |= 0x42;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f78 = 0;
    arg0->fAC = 0;
    arg0->fAD = 0xFF;
    arg0->f0C = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    *(u16 *)arg1 = (u16)arg0->pos.y;
    arg0->f09 = 0;
    arg0->f08++;
}

s32 rsin(s32);
void func_80030150(s32 *fix, s16 *pos);

void func_80105078(StgRec *arg0, s32 *arg1) {
    u8 temp_v0;

    temp_v0 = arg0->f0C + 1;
    arg0->f0C = temp_v0;
    arg0->f20 = (s32) ((u32)(rsin((s32)((u32)temp_v0 << 0x18) >> 0x12) * 0x140) + ((u32)*(s16 *)arg1 << 0x10));
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
}

void func_801050E8(StgRec *arg0, s32 *arg1) {
    func_80031824((u8 *)arg0);
}

void func_80105108(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_80105178(StgRec *arg0) {
    u8 temp;

    if (arg0->state == 0) {
        arg0->f0C = 0;
        arg0->state = (u8)(arg0->state + 1);
        return;
    }
    temp = (u8)(arg0->f0C + 1);
    arg0->f0C = temp;
    arg0->f20 = (u32)((u32)(rsin((s32)((u32)temp << 0x18) >> 0x12) * 0x140) + 0xFC180000);
}

void func_801051F4(StgRec *arg0) {
    s16 temp_v0;
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {
    case 0:
        arg0->f20 = 0xFC180000;
        return;
    case 1:
        arg0->f20 = (u32) (arg0->f20 + 0xFFFF0000);
        return;
    case 2:
        arg0->f46 = -0x2000;
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 3:
        temp_v0 = arg0->f46 - 0x88;
        arg0->f46 = temp_v0;
        arg0->f20 = (u32) (arg0->f20 + ((s32) ((u32) temp_v0 << 0x10) >> 0xC));
        return;
    }
}

void func_80030150(s32 *, s16 *);
void func_80032488(void *);
extern u32 D_8010E6F8[];

void func_80105290(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E6F8[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
}

/* An object-loop handler (D_8010C608[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801052F8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80105108((StgRec *)h);
    }
    func_80105290((StgRec *)h);
}

void func_8002C8CC(u8 *, s32, s32, s32);
extern u32 D_8010E700[];

void func_8010533C(ObjHdr *h) {
    u32 temp_a1;

    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    fx = ((StgMove *)((StgRec *)h))->fix.x;
    fy = ((StgMove *)((StgRec *)h))->fix.y;
    fz = ((StgMove *)((StgRec *)h))->fix.z;
    temp_a1 = ((StgMove *)((StgRec *)h))->fix.w;
    ((StgMove *)((StgRec *)h))->fix2.x = fx;
    ((StgMove *)((StgRec *)h))->fix2.y = fy;
    ((StgMove *)((StgRec *)h))->fix2.z = fz;
    ((StgMove *)((StgRec *)h))->fix2.w = temp_a1;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFn2, D_8010E700[((StgRec *)h)->f03])(((StgRec *)h), PS1_P(s32, temp_a1));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80105408);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801054DC);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010591C);

void func_80105A84(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    u8 *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        temp_a1 = arg1 >> 0xC;
        if (temp_a1 & 1) {
            var_v1 = 0x10;
        }
        if (temp_a1 & 2) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    *(s16 *)(temp_s0 + 0x18) = 0; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1A) = var_v1; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1C) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80105B0C);

void func_80105BD4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80105BF4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80105C1C);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80105D4C);

s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);

s32 func_80105DC0(StgRec *arg0, u32 *arg1) {
    func_8002FEA4(&arg0->f00, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824(&arg0->f00);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80105E30);

extern u32 D_8010E708[];
void func_80105E94(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010E708[arg0->f08])(arg0);
}

void func_8001A050(s16 id, StgPos *pos);
void func_80105408(void);

void func_80105F30(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_80105408();
    func_800322A8(&arg0->f00, 3, rand() & 3);
    func_80105BF4(&arg0->f00, 1U);
    func_80105BD4(&arg0->f00, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

s32 func_80105DC0(StgRec *, u32 *);

void func_80105FC4(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_80105DC0(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

void func_8010603C(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_801060AC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_801060F8(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {
    case 0:
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state = (u8) (arg0->state + 1);
        return;
    case 1:
        if (PS1_P(StgRec, arg0->f98)->f00 == 0x12) {
            arg0->state = 0;
        }
        return;
    }
}

extern u32 D_8010E71C[];

void func_8010617C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E71C[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
}

/* An object-loop handler (D_8010C608[17][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801061E4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8010603C((StgRec *)h);
    }
    func_8010617C((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80106228);

void func_80106284(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_801062D0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_8010631C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80106368(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

void func_801063B4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_80106400(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1d, 0);
        arg0->state++;
    }
}

void func_8010644C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}

void func_80106498(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1b, 0);
        arg0->state++;
    }
}

extern u32 D_8010E768[];
extern u8 D_8010E724[];
extern u8 D_8010E764[];

void func_801064E4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E768[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    if (arg0->f0C != 0) {
        u8 *tab = D_8010E724;

        arg0->f0F = (arg0->f0F + 1) & 0x1F;
        arg0->fFC = *(tab + ((u32)(s32)(s8)arg0->f0E << 5) + arg0->f0F);
        return;
    }
    arg0->fFC = D_8010E764[(s8)arg0->f0E];
}

void func_80106228(StgRec *);
void func_801064E4(StgRec *);

/* An object-loop handler (slot 0x58 of an ObjCall table): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801065AC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80106228((StgRec *)h);
    }
    func_801064E4((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

typedef void StgFnU8(u8 *);
extern u32 D_8010E788[];

void func_80106604(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnU8, D_8010E788[((StgRec *)h)->f08])((u8 *)((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
}

void func_801066F4(u8 *h) {
    StgRec *arg0 = (StgRec *)h;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f00 |= 2;
    /* the call is repeated in each arm and in the condition, as the original does (a single local does not compile to this) */
    arg0->f64 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f20 = (u32)arg0->pos.y << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80106810);

void func_80106A34(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80106A54);

void func_80106AB0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

void func_80106AFC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_80106B48(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_80106B94(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80106BE0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}

void func_80106C2C(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
        return;
    case 1:
        if (*PS1_P(u8, arg0->f98) >= 0x31) {
            func_8002FEA4((u8 *)arg0, -0x40, 0, 0);
        }
        if (*PS1_P(u8, arg0->f98) == 0x45) {
            func_800322A8((u8 *)arg0, 0x19, 0);
            arg0->state++;
        }
        return;
    case 2:
        func_8002FEA4((u8 *)arg0, -0x40, 0, 0);
        break;
    }
}

void func_80106D08(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

extern u32 D_8010E794[];

void func_80106D54(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E794[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        func_80032488(arg0);
    }
}

void func_80106A54(StgRec *);
void func_80106DBC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80106A54((StgRec *)h);
    }
    func_80106D54((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

extern u32 D_8010E7B0[];

void func_80106E14(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFn, D_8010E7B0[((StgRec *)h)->f08])(((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->state != 0) {
        func_80032488(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->state = ((StgRec *)h)->state + 1;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80106F04);

extern u8 D_8010E7B4[];

void func_8010706C(StgRec *arg0) {
    s16 temp_v0;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (s32)((u32)temp_v0 << 0x10);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = (s32)PS1_A(D_8010E7B4);
    func_800322A8((u8 *)arg0, 3, 0);
    arg0->state = 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80107114);

extern u32 D_8010E7C0[];

void func_80107244(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, D_8010E7C0[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0xC, 0x200, 0);
    }
    if (((StgRec *)h)->f0B != 0) {
        func_80032488((StgRec *)h);
    } else {
        ((StgRec *)h)->f0B++;
    }
}

void func_80107334(StgRec *arg0) {
    s16 temp_v0;

    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    arg0->f66 = (s16) ((rand() & 0xF) - 8);
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x01800180;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x180; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0) - 0x64;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32)(s32)temp_v0 << 0x10;
    *(StgPos *)((u8 *)arg0 + 0x364) = arg0->pos; /* PS1-layout */
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f44 = 0x10;
    arg0->f46 = 0;
    arg0->f48 = 0;
    *(s16 *)((u8 *)arg0 + 0x34C) = (s16) ((rand() & 0x7F) | 1); /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f0B = 0;
}

void func_80107434(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_8010758C(arg0);
}

void func_8010748C(StgRec *arg0) {
    s32 temp_v0;
    s8 temp_v1_2;
    u8 temp_a0;

    temp_v0 = func_800302E4((u8 *)&arg0->pos, (u8 *)arg0 + 0x364 /* PS1-layout */) >> 7;
    *(s32 *)((u8 *)arg0 + 0x350) = temp_v0; /* PS1-layout */
    temp_a0 = arg0->f09;
    switch (temp_a0) {
    case 0:
        temp_v1_2 = arg0->f0D;
        if (((u32)temp_v0 >= (u32)temp_v1_2) && (temp_v1_2 != 0)) {
            arg0->f09 = temp_a0 + 1;
            break;
        }
        goto reset_state;
    case 1:
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x364), arg0->f56, arg0->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)arg0 + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        func_80107668(arg0);
        arg0->f08 = 1;
        arg0->f09 = 0;
        break;
    }
    func_8010758C(arg0);
}

void func_8010756C(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010758C);

void func_80107668(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

extern u32 D_8010E7E0[];

void func_801076BC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgSubTail *t;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    PS1_FN(StgFn, D_8010E7E0[arg0->f08])(arg0);
    t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (arg0->f0B != 0) {
        func_80032488(arg0);
    } else {
        arg0->f0B++;
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if (arg0->f08 != 7) {
        func_80051B68((u8 *)arg0, 2, -1, 0);
    }
    if (arg0->f08 == 1) {
        *(StgPos *)((u8 *)t + 0x14) = ((StgMove *)arg0)->pos; /* PS1-layout */
        t->f16 -= 0x1E;
    }
    *(u32 *)((u8 *)t + 0xC) = 0; /* PS1-layout */
}

extern u8 D_8010E800[];
extern u8 D_8010E80C[];
extern u16 D_8010E818[];

void func_80107820(StgRec *arg0) {
    u16 temp_v1;

    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    temp_v1 = D_8010E818[*(s8 *)&arg0->f0E];
    /* matching form: f15E, f78, then f15C/0x15A/0x158 descending (normalizing this block changes six lines) */
    arg0->f15E = 0x4210;
    arg0->f78 = PS1_A(D_8010E80C);
    arg0->f15C = temp_v1;
    *(u16 *)((u8 *)arg0 + 0x15A) = temp_v1; /* PS1-layout */
    *(u16 *)&arg0->f158 = temp_v1;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    *(StgPos *)((u8 *)arg0 + 0x36C) = arg0->pos; /* PS1-layout */
    arg0->f10 = PS1_A(D_8010E800);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f08 = 0;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->sub.flags = 0;
    *(u32 *)&arg0->f354.x = 0;
    *(u32 *)&arg0->f354.z = 0;
    *(s32 *)((u8 *)arg0 + 0x350) = 0x7FFFFFFF; /* PS1-layout */
    switch (arg0->f03) {
    case 0: /* its own label on the default arm (matching form: gives the extra "kind < 2" test) */
    default:
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f08 = 1;
        return;
    case 1:
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->f08 = 3;
        return;
    case 2:
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->f08 = 7;
        arg0->f00 &= 0xFD;
        return;
    }
}

void func_801079A0(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801079C0);

s32 func_80030254(u8 *, StgRec *);
void func_800322A8(u8 *, s32, s32);

void func_80107D1C(StgRec *arg0) {
    u32 temp_v0;
    u32 temp_v1;

    temp_v0 = func_80030254(D_800B51B0, arg0);
    temp_v1 = arg0->f09;
    *(u32 *)((u8 *)arg0 + 0x350) = temp_v0; /* PS1-layout */
    switch (temp_v1) {
    case 0:
        if (temp_v0 < 0x12C) {
            func_800322A8((u8 *)arg0, 4, 0);
            arg0->f0B = 0;
            arg0->f09 = arg0->f09 + 1;
        }
        return;
    case 1:
        if (arg0->fA7 < 0) {
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->f08 = 1;
            arg0->f09 = 0;
            arg0->f0B = 0;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80107DCC);

void func_80107FA4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80107FB4);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801081E0);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80108424);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801084A0);

void func_80108558(StgRec *arg0, u32 arg1) {
    s32 h = func_80048E6C((u8 *)arg0);
    u16 d;
    s16 y;

    if (!(arg1 & 0x1000)) {
        d = arg0->f46 + 4;
        y = arg0->pos.y + d;
        arg0->pos.y = y;
        arg0->f46 = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        arg0->pos.y = h;
        arg0->f46 = 0;
    }
    arg0->f20 = arg0->pos.y * 0x10000;
}

void func_801085E4(StgRec *arg0, s32 arg1) {
    u16 n;
    s32 r;

    if (arg1 != 0) {
        n = arg0->sub.flags + 1;
        arg0->sub.flags = n;
        if ((u32)n >= 0x3D) {
            arg0->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            arg0->f09 = 0x14;
            *(s16 *)((u8 *)arg0 + 0x34A) = (s16)(((u16)arg0->f56 + r) & 0xFFF); /* PS1-layout */
        }
    }
}

typedef struct {
    u32 w[4];
} StgWords4;
PS1_LAYOUT(StgWords4, 0x10);

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */

s32 func_80108654(StgRec *r) {
    s32 sp10[4];
    s16 sp20[3];
    u8 n;

    if (*(u32 *)((u8 *)r + 0x350) /* PS1-layout */ < 0x64) {
        *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        D_800B5274 = *(StgPos *)D_800B51C4;
        sp20[0] = 2;
        sp20[1] = 9;
        sp20[2] = 4;
        if (!(func_80030418((u8 *)r, D_800B51B0, sp20, sp10) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            *(StgWords4 *)((u8 *)r + 0x1C) = *(StgWords4 *)((u8 *)r + 0x34); /* PS1-layout: a 16-byte block move, four words */
            if (*(u8 *)((u8 *)r + 0xAC) != 0) { /* PS1-layout */
                func_800322A8((u8 *)r, 0, 0);
                r->f0B = 0;
            } else {
                n = r->f0B + 1;
                r->f0B = n;
                if (n >= 0x3D) {
                    func_800322A8((u8 *)r, 1, 0);
                    r->f09 = 0x14;
                    *(s16 *)((u8 *)r + 0x34A) = (r->f56 + 0x800) & 0xFFF; /* PS1-layout */
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

void func_801087C4(StgRec *arg0) {
    D_80113E98 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113E94), 0x2A, 0x33, 6));
}

void func_80108820(StgRec *arg0) {
    D_80113EA0 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80113E9C), 0x2A, 0x33, 6));
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010887C);

typedef struct {
    u16 f0;
    u16 f2;
    u16 f4;
} SceneEnt;

void func_8010887C(void *);
extern u8 D_800C4C48[];
extern s32 D_800C4C64;
extern u32 D_8010E864[], D_8010E870[];
extern u32 D_80113EA4, D_80113EA8;

void func_801089A4(void *arg0) {
    SceneEnt *e;
    u8 *scene;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, D_80113EA4);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->f2 == D_800C4C64)) { /* PS1-layout */
        D_80113E94 = D_8010E864[e->f4];
        func_801087C4((StgRec *)arg0);
        D_80113EA4 += 6;
    }
    e = PS1_P(SceneEnt, D_80113EA8);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)&scene[8]) && ((s32)e->f2 == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        D_80113E9C = D_8010E870[e->f4];
        func_80108820((StgRec *)arg0);
        D_80113EA8 += 6;
    }
    func_8010887C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80108AEC);

void func_80108B9C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

void func_80108BE8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->state++;
    }
}

void func_80108C34(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

void func_80108C80(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

void func_801089A4(void *);
extern u32 D_8010E8E0[];

void func_80108CCC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E8E0[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    func_801089A4(arg0);
}

void func_80108AEC(StgRec *);
void func_80108D3C(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80108AEC((StgRec *)h);
    }
    func_80108CCC((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

extern u32 D_8010E8FC[];

void func_80108D94(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8010E8FC[arg0->f08])(arg0);
    func_8002D320(arg0->f88, 0x110010, func_8002D404(0, 0x33, 0x37, 5));
    func_8002D320(arg0->f88, 0x130012, func_8002D404(0, 0x33, 0x37, 5));
}

extern s32 D_8010E8F0;

void func_80108E2C(StgRec *arg0) {
    *(u16 *)&arg0->f4E0[0] = 2; /* PS1-layout */
    arg0->f10 = PS1_A(&D_8010E8F0);
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f44 = 0;
    arg0->f48 = 0;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f78 = 0;
    arg0->f09 = 0;
    arg0->f00 |= 2;
    *(u16 *)&arg0->f4E0[10] = (u16)arg0->f56; /* PS1-layout */
    func_8002F9C4((u8 *)arg0, 0);
    *(u32 *)&arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = arg0->f08 + 1;
}

void func_801093EC(s32 arg0);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_8010E908[];

void func_80108EDC(StgRec *arg0) {
    StgMove *m;
    u8 temp_a1;
    u16 *t;

    arg0->fAD = ((u8 *)arg0)[0xAC]; /* PS1-layout */
    m = (StgMove *)arg0;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    t = (u16 *)&arg0->f4E0;
    if (*t & 2) {
        func_801093EC((s32)PS1_A(arg0));
    }
    PS1_FN(StgFn, D_8010E908[arg0->f09])(arg0);
    temp_a1 = ((u8 *)arg0)[0xAC]; /* PS1-layout */
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x32, 0x2AB, 0);
    }
    if (!(*t & 4)) {
        func_80051B68((u8 *)arg0, 1, -1, 0);
    }
}

void func_80109028(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8003187C(arg0);
}

extern u32 D_8010E910[];

void func_80109048(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E910[arg0->state])(arg0);
}

extern u8 D_8010E91C[];

void func_80109084(StgRec *arg0) {
    u8 idx;
    u8 st;
    u8 val;

    arg0->fAC = 0;
    idx = rand() & 0xF;
    st = arg0->state + 1;
    val = D_8010E91C[idx];
    *(s16 *)&arg0->f4E0[8] = (s16)val; /* PS1-layout */
    arg0->state = st;
}

void func_801090D0(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f4E0[8] /* PS1-layout */ - 1;
    *(u16 *)&arg0->f4E0[8] = temp_v0; /* PS1-layout */
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->fAC = 9;
        arg0->state = arg0->state + 1;
    }
}

void func_80109104(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010E92C[];

void func_80109120(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E92C[arg0->f4E0[3]])(arg0);
}

void func_8010915C(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0;
    s32 var_v0;
    u8 temp_v0;

    temp_v0 = arg0->fAC;
    arg0->fAC = 0U;
    arg0->f4E0[3] = (u8)(arg0->f4E0[3] + 1);
    t->f04 = (s16)(u16)arg0->f56;
    arg0->f4E0[2] = temp_v0;
    if (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) {
        var_v0 = -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800);
    } else {
        var_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800);
    }
    var_v0 = (s32)((u32)var_v0 >> 3);
    t->f06 = (s16)var_v0;
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80109228(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56,
                                                     *(s16 *)&arg0->f4E0[6] /* PS1-layout */)) & 0xFFF);
    if (D_80098A58 & 0x200000) {
        arg0->fAC = 9;
        arg0->f4E0[3] = (u8)(arg0->f4E0[3] + 1);
    }
    if (D_800987B0 == 0) {
        arg0->f4E0[3] = 3U;
        arg0->fAC = 0;
        *(u16 *)&arg0->f4E0[0] = (u16)(*(u16 *)&arg0->f4E0[0] & 0xFFFB); /* PS1-layout */
    }
}

void func_801092C8(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, ((StgTabRec *)arg0->f4E0)->f06)) & 0xFFF);
    if (arg0->fA7 < 0) {
        arg0->fAC = 0;
        arg0->f4E0[3] = (u8)(arg0->f4E0[3] - 1);
    }
    if (D_800987B0 == 0) {
        arg0->f4E0[3] = 3;
        arg0->fAC = 0;
        *(u16 *)arg0->f4E0 = (u16)(*(u16 *)arg0->f4E0 & 0xFFFB);
    }
}

void func_80109358(StgRec *arg0) {
    s16 temp_v0;
    u8 temp_a0;
    u16 flags;
    u16 pos;

    temp_v0 = func_80031D5C(*(s16 *)&arg0->f4E0[4] /* PS1-layout */, arg0->f56, *(s16 *)&arg0->f4E0[6] /* PS1-layout */);
    if ((((u32)temp_v0 << 0x10) == 0) || (func_8001DA58(0x4EU) != 0)) {
        temp_a0 = arg0->f4E0[2];
        flags = *(u16 *)&arg0->f4E0[0]; /* PS1-layout */
        arg0->f09 = 1;
        arg0->fAC = temp_a0;
        *(u16 *)&arg0->f4E0[0] = flags | 2; /* PS1-layout */
        return;
    }
    pos = arg0->f56;
    arg0->f56 = (s16)((pos + temp_v0) & 0xFFF);
}

void func_801093EC(s32 arg0) {
    StgRec *obj;

    obj = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == arg0) {
        obj->f09 = 1;
        obj->f4E0[3] = 0;
        *(u16 *)&obj->f4E0[0] = (u16)((*(u16 *)&obj->f4E0[0] | 4) & 0xFFFD); /* PS1-layout */
    }
}

void func_80109420(StgRec *arg0) {
    D_80113EB0 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113EAC), 0x33, 0x37, 5));
}

void func_8010947C(StgRec *arg0) {
    D_80113EB8 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80113EB4), 0x33, 0x37, 5));
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_801094D8);

void func_801094D8(StgRec *);
extern u32 D_8010E990[], D_8010E9A0[];
extern u32 D_80113EBC, D_80113EC0;

void func_80109600(StgRec *arg0) {
    SceneEnt *e;
    u8 *scene;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, D_80113EBC);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->f2 == D_800C4C64)) { /* PS1-layout */
        D_80113EAC = D_8010E990[e->f4];
        func_80109420(arg0);
        D_80113EBC += 6;
    }
    e = PS1_P(SceneEnt, D_80113EC0);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)&scene[8]) && ((s32)e->f2 == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        D_80113EB4 = D_8010E9A0[e->f4];
        func_8010947C(arg0);
        D_80113EC0 += 6;
    }
    func_801094D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80109748);

void func_801097F8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80109844(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
    func_8002FEA4((u8 *)arg0, 0x3D, 0, 0);
}

void func_801098A4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_801098F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

void func_8010993C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80109988);

void func_80109AC8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

extern u32 D_8010EA40[];

void func_80109B14(StgRec *arg0) {
    PS1_FN(StgFn, D_8010EA40[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        func_80032488(arg0);
    }
    func_80109600(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_80109B84);

extern u32 D_8010EA5C[];

void func_80109BF0(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8010EA5C[arg0->f3])(arg0);
}

extern u32 D_8010EA64[];
typedef void St1bStepFn(StgRec *);

void func_80109C2C(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(St1bStepFn, D_8010EA64[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_8010EB0C[];
extern u8 D_8010EB18[];

void func_80109E8C(StgRec *);

void func_80109D74(StgRec *arg0) {
    s32 sp10[3];

    *(StgPos *)((u8 *)arg0 + 0xAC) = arg0->pos; /* PS1-layout */
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    arg0->f4C = 2;
    func_8002F9C4((u8 *)arg0, NULL);
    *(u8 *)((u8 *)arg0 + 0xEC) = 1; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout */
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    arg0->f6E = 0x400;
    arg0->f78 = (s32)PS1_A(D_8010EB0C);
    arg0->f10 = (s32)PS1_A(D_8010EB18);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_80109E8C(arg0);
}

s32 func_80042238(u8 *);
void func_8010AAC0(StgRec *);
extern u32 D_8010EA74[];
extern u8 D_8010EB08[];

void func_80109E8C(StgRec *arg0) {
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (arg0->f0C == 0) {
        func_8010AAC0(arg0);
        PS1_FN(StgFn, D_8010EA74[arg0->f09])(arg0);
        /* fB0 is read as u16 then cast to s16 (lhu + sll 16 in the original); the plain s16 field loads with lh */
        if (*((u8 *)arg0 + 0xF0) == 0 /* PS1-layout */ && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < (s16)*(u16 *)&pl->fB0 / 2 &&
            !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *((u8 *)arg0 + 0xF0) = 1; /* PS1-layout */
        }
        if (sub->f25 != 0) {
            if (pl->f71 >= 0) {
                sub->f25 = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
                func_80053A08(0, D_8010EB08[sub->f26]);
                sub->f25 = 1;
                if (sub->f26 != 2) {
                    sub->f26 = sub->f26 + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(arg0)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                func_80042238((u8 *)pl);
                func_80053A08(0, 0x13);
                arg0->f08 = 3;
                arg0->f09 = 0;
            }
        }
    }
}

void func_8010A054(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010A074);

extern u8 D_8010EA98[];

void func_8010A1A8(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_8010EA98 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_8010EA98 + temp_a1 - 8, D_8010EA98 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_8010AA54(StgMove *arg0);

void func_8010A220(StgRec *arg0) {
    s32 temp_v0_3;
    s16 temp_v1;
    s16 temp_v1_2;
    s32 temp_v0;
    s32 var_v1;
    u8 *temp_s1;
    u8 temp_v0_2;

    temp_v1 = arg0->f44;
    if (temp_v1 != *(s16 *)((u8 *)arg0 + 0xEA) /* PS1-layout */) {
        arg0->f44 = (s16) (temp_v1 + (u16) arg0->f4C);
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, 0, 0);
    func_8010AA54((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_8010EA98 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    if (*(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ < temp_v0) {
        temp_v0_2 = *((u8 *)arg0 + 0xEC) /* PS1-layout */ + 1;
        *((u8 *)arg0 + 0xEC) /* PS1-layout */ = temp_v0_2;
        if (temp_v0_2 == 0xD) {
            *((u8 *)arg0 + 0x9) /* PS1-layout */ = 3;
            arg0->f4C = 0x200;
            func_8001A050(0x180, (StgPos *) temp_s1);
            return;
        }
        *((u8 *)arg0 + 0x9) /* PS1-layout */ = 2;
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_8010EA98 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
        *(s16 *)((u8 *)arg0 + 0xE4) /* PS1-layout */ = temp_v0_3;
        var_v1 = arg0->f56 - temp_v0_3;
        temp_v1_2 = (s16) ((var_v1 < 0 ? -var_v1 : var_v1) & 0xFFF);
        *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = temp_v1_2;
        if (temp_v1_2 >= 0x800) {
            *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = (s16) (0x1000 - temp_v1_2);
        }
        *(s16 *)((u8 *)arg0 + 0xE8) /* PS1-layout */ = (s16) ((s16) (u16) *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ / 2);
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010A380);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010A528);

extern u8 D_8010EAA0[];

void func_8010A934(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    if (r->f44 != 0x140) {
        r->f44 = r->f44 + (u16)r->f4C;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->f44, 0, 0);
    func_8010AA54((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_8010EAA0 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_8010EAA0 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_80037738(s32 a, s32 b);

void func_8010AA54(StgMove *arg0) {
    s32 temp_v0;

    void func_8001A050(s16 id, StgPos *pos);

    temp_v0 = func_80049C24((u8 *)arg0);
    if (temp_v0 != 0) {
        func_80037BB4(PS1_A(arg0)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        func_80037738(temp_v0, 0x8000);
        func_8001DA8C(0x30U);
        func_8001DA8C(0x31CU);
        func_8001A050(0x17F, &arg0->pos);
    }
}

void func_8010AAC0(StgRec *arg0) {
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

extern u32 D_8010EA88[];

void func_8010AB68(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(St1bStepFn, D_8010EA88[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010ACB0);

extern u16 D_800B5206;
extern s8 D_800C1B91;
extern s8 Game_stage[];

/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (Game_stage[0] == 0x1B) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if ((((((D_800B5206 & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    func_80063BC8((s32)PS1_A(D_800B51B0), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if (((((D_800B5206 & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

void func_8010AEC0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0 = arg0->state;
    s32 temp_v1 = temp_a0 & 0xFF;

    switch (temp_v1) {
    case 0:
        arg0->state = (u8)(temp_a0 + 1);
        *(u32 *)&arg0->f44 = 0; /* PS1-layout */
        *(u32 *)&arg0->f48 = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(arg0)) {
            func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, arg0->f0C);
            arg0->state = arg0->state + 1;
        }
        return;
    case 2:
        if (D_800987B0 == 0) {
            arg0->state = 1;
        }
        break;
    }
}

void func_8010AF7C(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010AF9C);

extern u32 D_8010EB24[];

void func_8010B278(StgRec *arg0) {
    PS1_FN(StgFn, D_8010EB24[arg0->f08])(arg0);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (func_8002D22C on the model at +0x14) that receives eight colour words picked by the byte at +3. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 pad09[3];
    s8 f0C;
    u8 pad0D[7];
    u32 f14;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 f44;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
u8 *func_8002D22C(u32, u32);
void func_8010B2B4(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->f0C << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->f08 = o->f08 + 1;
    o->f44 = PS1_A(func_8002D22C(o->f14, 0x10000));
    switch (o->f03) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 func_80048C60(s16 *);
void func_8010B56C(StgRec *arg0) {
    s32 a = func_80048C60((s16 *)&arg0->f38);
    s32 b = func_80048C60(D_800B51C4);

    if (a == b && func_8001DA58(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

/* one table of 4 x 4 bytes; the original reaches its byte columns through four separate symbols, kept so the code matches */
extern u8 D_8010EB40[];
extern u8 D_8010EB41[];
extern u8 D_8010EB42[];
extern u8 D_8010EB43[];

typedef struct {
    u8 pad00[8];
    u8 f08;
    u8 pad09[2];
    u8 f0B;
    s8 f0C;
    u8 pad0D[0xB];
    u32 f18, f1C, f20, f24, f28;
    u8 pad2C[0x44 - 0x2C];
    u32 f44;
} St1bFade;
PS1_LAYOUT(St1bFade, 0x48);

/* Fades the colour bytes of four 0xC-byte vertex records back up by the table and spins the matrix; steps the counter down. */
void func_8010B5D8(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St1bFade *)arg0)->f0B != 0) {
        ((St1bFade *)arg0)->f0B--;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change 14 lines) */
        ((St1bFade *)arg0)->f1C = 0;
        ((St1bFade *)arg0)->f24 = 0;
        ((St1bFade *)arg0)->f18 = 0x1000;
        ((St1bFade *)arg0)->f20 = 0x1000;
        ((St1bFade *)arg0)->f28 = 0x1000;
        *(s16 *)&((St1bFade *)arg0)->f20 = (s32)((u32)((St1bFade *)arg0)->f0B << 12) / 24;
        mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St1bFade *)arg0)->f0C << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte vertex record; its colour bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St1bFade *)arg0)->f44) + off;
            q[1] = q[1] + D_8010EB40[k];
            i++;
            q[3] = q[3] + D_8010EB41[k];
            off += 0xC;
            q[5] = q[5] + D_8010EB42[k];
            q[7] = q[7] + D_8010EB43[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St1bFade *)arg0)->f08++;
}

s32 func_80048C60(s16 *arg0);

void func_8010B700(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = func_80048C60((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == func_80048C60(D_800B51C4)) && (func_8001DA58(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

/* Fades the colour bytes of four 0xC-byte vertex records by the table and spins the matrix; marks done after 0x18 steps. */
void func_8010B76C(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St1bFade *)arg0)->f0B < 0x18U) {
        ((St1bFade *)arg0)->f0B++;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change 14 lines) */
        ((St1bFade *)arg0)->f1C = 0;
        ((St1bFade *)arg0)->f24 = 0;
        ((St1bFade *)arg0)->f18 = 0x1000;
        ((St1bFade *)arg0)->f20 = 0x1000;
        ((St1bFade *)arg0)->f28 = 0x1000;
        *(s16 *)&((St1bFade *)arg0)->f20 = (s32)((u32)((St1bFade *)arg0)->f0B << 12) / 24;
        mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St1bFade *)arg0)->f0C << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte vertex record; its colour bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St1bFade *)arg0)->f44) + off;
            q[1] = q[1] - D_8010EB40[k];
            i++;
            q[3] = q[3] - D_8010EB41[k];
            off += 0xC;
            q[5] = q[5] - D_8010EB42[k];
            q[7] = q[7] - D_8010EB43[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St1bFade *)arg0)->f08 = 1;
}

void func_8010B890(void) {}

void func_8010B898(void) {}

extern u32 D_80113CD0[];

void func_8010B8A0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 *temp_v1;

    temp_v1 = PS1_P(u32, D_80113CD0[arg0->f03]);
    PS1_FN(StgFn, temp_v1[arg0->f08])(arg0);
}

void func_800319F4(u8 *);
extern s32 D_80113BF0[];
extern u32 D_80113CAC[];

void func_8010B8E8(StgRec *arg0) {
    s32 temp_v0;
    u8 *p;

    temp_v0 = func_8003AC24(D_80113BF0[arg0->f03]);
    arg0->f20 = temp_v0;
    if (temp_v0 == 0) {
        func_800319F4((u8 *)arg0);
        return;
    }
    if (arg0->f03 == 0) {
        arg0->f0C = 0;
    } else if (arg0->f03 == 2) {
        arg0->f0C = 3;
    } else {
        arg0->f0C = 1;
    }
    arg0->f0D = 0;
    p = PS1_P(u8, D_80113CAC[arg0->f0C]);
    arg0->f0E = *p;
    arg0->f08 = arg0->f08 + 1;
}

void func_8010B998(StgRec *arg0) {
    if (func_8001DA58(0x60DU) != 0) {
        arg0->f09 = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010B9DC);

void func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002DD1C(u8 *arg0, s32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern u8 D_80113BFC[][8];
extern u8 D_80113CFC[];

void func_8010BB34(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 *var_s1;

    var_s1 = PS1_P(u8, D_80113CAC[arg0->f0C]) + arg0->f0D * 2;
    if (*var_s1 != 0) {
        func_8002DC84(sp18, arg0->f20, 0, D_80113CFC[arg0->f03]);
        arg0->f0E = arg0->f0E - 1;
        if ((s8)arg0->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            var_s1 += 2;
            arg0->f0D = (u8)arg0->f0D + 1;
            if (*var_s1 == 0xFF) {
                arg0->f0D = 0;
                var_s1 = PS1_P(u8, D_80113CAC[arg0->f0C]);
            } else if (*var_s1 == 0) {
                return;
            }
            arg0->f0E = *PS1_P(u8, D_80113CAC[arg0->f0C]);
        }
        func_8002DD1C(sp10, sp18[2], 0);
        /* PS1-layout: var_s1 walks a script of byte pairs (frame time, tile index); var_s1[1] is the pair's index byte */
        sp10[0] = D_80113BFC[(s8)var_s1[1]][0];
        sp10[1] = D_80113BFC[(s8)var_s1[1]][1];
        sp10[2] = D_80113BFC[(s8)var_s1[1]][2];
        sp10[3] = D_80113BFC[(s8)var_s1[1]][3];
        sp10[4] = D_80113BFC[(s8)var_s1[1]][4];
        sp10[5] = D_80113BFC[(s8)var_s1[1]][5];
        sp10[6] = D_80113BFC[(s8)var_s1[1]][6];
        sp10[7] = D_80113BFC[(s8)var_s1[1]][7];
        func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
    }
}

s32 func_8010BDFC(void);
extern s8 D_800C1B88;

void func_8010BD54(void) {
    if (func_8010BDFC() & 0xFF) {
        if (func_8001DA58(0x235U) == 0) {
            func_80063BC8(0, 2, 0, 1);
            func_8001DA8C(0x7E5U);
            func_8001DA8C(0x7E6U);
            func_8001DA8C(0x7E7U);
            func_8001DA8C(0x235U);
            func_8001DA8C(0x212U);
            D_800C1B88 = 0;
            return;
        }
        func_80063BC8(0, 2, 0, 2);
    } else {
        func_80063BC8(0, 2, 0, 0x22);
    }
}

s32 func_8003B2D4(s32 arg0, s32 arg1);

s32 func_8010BDFC(void) {
    if (Game_stage[0] == 0x13) {
        goto ret_zero;
    }
    if (func_8001DA58(0x214U) != 0) {
        return 0;
    }
    if (func_8001DA58(0x52U) == 0) {
        return 0;
    }
    if (func_8001DA58(0x522U) == 0) {
        goto ret_zero;
    }
    if (func_8003B2D4(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return func_8003B2D4(6, 0x120) == 3;
}

extern u32 D_80113E48[];

void func_8010BE80(StgRec *arg0) {
    PS1_FN(StgFn, D_80113E48[arg0->f08])(arg0);
}

extern u8 D_80113D01;
extern u8 D_80113D3B[];
extern u8 D_80113D75[];
extern u8 D_80113DAF[];
extern u8 D_80113DE9[];

void func_8010BEBC(StgRec *arg0) {
    u8 *r = (u8 *)arg0; /* PS1-layout: bytes 0x10..0x15 are not StgRec fields yet */

    arg0->f1C = func_8003AC24(0x130000);
    if ((arg0->f1C == 0) || ((arg0->f20 = func_8003AC24(0x130200)) == 0)) {
        func_800319F4((u8 *)arg0);
        return;
    }
    arg0->f0D = 0;
    r[0x10] = 0;
    arg0->f0F = 0;
    arg0->f0E = 0;
    arg0->f0C = 0;
    r[0x11] = D_80113D01;
    r[0x12] = D_80113D3B[*(u8 *)&arg0->f0D * 2];
    r[0x13] = D_80113D75[arg0->f0E * 2];
    r[0x14] = D_80113DAF[arg0->f0F * 2];
    r[0x15] = D_80113DE9[r[0x10] * 2];
    arg0->f08 = arg0->f08 + 1;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010BFA8);

extern u32 D_80113E50[];

void func_8010C1C0(StgRec *arg0) {
    PS1_FN(StgFn, D_80113E50[arg0->f08])(arg0);
}

void func_8010C1FC(StgRec *arg0) {
    arg0->f08 = 1;
}

void func_8010C208(StgRec *arg0) {
    if (func_8001DA58(0x60CU) != 0) {
        arg0->f08 = 2;
        arg0->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010C244);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text", func_8010C3EC);
