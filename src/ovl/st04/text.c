#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"

void func_80101E68(s32);

void func_8001EC0C(void);
void func_8001F070(void);

s16 func_80104A74(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_8010A570[];
extern u8 D_8010A6F0[];
extern u8 D_8010A6F4[];
extern u8 D_8010A7A8[];
extern u8 D_8010A7AC[];
extern u8 D_8010A808[];
void func_80100200(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010A570);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010A6F0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010A6F4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010A7A8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010A7AC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010A808);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80100268);

s32 func_8001DA58(u32 arg0);
void func_8001E4C4(u8 *arg0, u8 *arg1);
extern u32 D_8010AF44;
extern StgEnt8 D_8010AF4C[];
extern s8 D_800C1B62[];
extern s32 D_800989FC;

void func_8010044C(void) {
    StgEnt8 *var_a1;

    func_8001E4C4((u8 *)&D_8010AF44, (u8 *)&D_8010AF4C[*(s8 *)&D_800C1B62]);
    if (*(s8 *)&D_800C1B62 == 0) {
        if (func_8001DA58(2) != 0) {
            var_a1 = &D_8010AF4C[13];
            func_8001E4C4((u8 *)&D_8010AF44, (u8 *)var_a1);
        } else if (func_8001DA58(0x46) != 0) {
            var_a1 = &D_8010AF4C[12];
            func_8001E4C4((u8 *)&D_8010AF44, (u8 *)var_a1);
        }
    }
    D_800989FC = 0;
}

s32 func_8001DA58(u32 arg0);
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 D_8010AEEC[];
extern u32 D_8010AF2C[];
extern u8 D_800989F8[];

/* The handlers of D_8010AF2C return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

void func_801004F4(void) {
    if (func_8001DA58(0x1FFU) == 0) {
        PS1_FN(StgFnR, D_8010AF2C[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
    }
    if (func_8001DA58(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_8010AEEC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80100594);

void func_8010207C(s8);

void func_80100890(StgRec *arg0) {
    s32 var_a0;

    if (arg0->f04 == 0) {
        if (func_8001DA58(1) != 0) {
            func_80101E68(7);
            func_8010207C(1);
            func_8010207C(2);
        } else {
            if (func_8001DA58(0x46) != 0) {
                var_a0 = 7;
            } else if (func_8001DA58(0xC) != 0) {
                var_a0 = 6;
            } else {
                var_a0 = 5;
            }
            func_80101E68(var_a0);
        }
        if (func_8001DA58(0x22) != 0) {
            func_80101E68(0x36);
        }
        arg0->f04 = 0xFF;
    }
}

void func_80100948(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x18);
        arg0->f04 = 0xFF;
    }
}

void func_8010098C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xb);
        arg0->f04 = 0xFF;
    }
}

void func_801009D0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xc);
        arg0->f04 = 0xFF;
    }
}

void func_80100A14(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x2f);
        arg0->f04 = 0xFF;
    }
}

void func_80100A58(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(8);
        arg0->f04 = 0xFF;
    }
}

void func_80100A9C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xd);
        arg0->f04 = 0xFF;
    }
}

void func_80100AE0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        arg0->f04 = 0xFF;
    }
}

void func_80100AFC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x20);
        arg0->f04 = 0xFF;
    }
}

void func_80100B40(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xc);
        arg0->f04 = 0xFF;
    }
}

void func_80100B84(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(9);
        arg0->f04 = 0xFF;
    }
}

void func_80100BC8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xe);
        arg0->f04 = 0xFF;
    }
}

void func_80100C0C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x19);
        arg0->f04 = 0xFF;
    }
}

void func_80100C50(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x10);
        arg0->f04 = 0xFF;
    }
}

void func_80100C94(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x13);
        arg0->f04 = 0xFF;
    }
}

void func_80100CD8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x30);
        arg0->f04 = 0xFF;
    }
}

void func_80100D1C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(9);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

void func_80100D68(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xe);
        arg0->f04 = 0xFF;
    }
}

void func_80100DAC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x19);
        arg0->f04 = 0xFF;
    }
}

void func_80100DF0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x10);
        arg0->f04 = 0xFF;
    }
}

void func_80100E34(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x13);
        arg0->f04 = 0xFF;
    }
}

void func_80100E78(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x30);
        arg0->f04 = 0xFF;
    }
}

void func_80100EBC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xa);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80100F00);

void func_80100F4C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1A);
        arg0->f04 = 0xFF;
    }
}

void func_80100F90(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x11);
        arg0->f04 = 0xFF;
    }
}

void func_80100FD4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x14);
        arg0->f04 = 0xFF;
    }
}

void func_80101018(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x31);
        arg0->f04 = 0xFF;
    }
}

void func_8010105C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0xa);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801010A0);

void func_801010EC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1A);
        arg0->f04 = 0xFF;
    }
}

void func_80101130(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x11);
        arg0->f04 = 0xFF;
    }
}

void func_80101174(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x14);
        arg0->f04 = 0xFF;
    }
}

void func_801011B8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x31);
        arg0->f04 = 0xFF;
    }
}

void func_801011FC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_80101240(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x17);
        arg0->f04 = 0xFF;
    }
}

void func_80101284(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1b);
        arg0->f04 = 0xFF;
    }
}

void func_801012C8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x12);
        arg0->f04 = 0xFF;
    }
}

void func_8010130C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x16);
        arg0->f04 = 0xFF;
    }
}

void func_80101350(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x32);
        arg0->f04 = 0xFF;
    }
}

void func_80101394(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_801013D8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x17);
        arg0->f04 = 0xFF;
    }
}

void func_8010141C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1b);
        arg0->f04 = 0xFF;
    }
}

void func_80101460(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x12);
        arg0->f04 = 0xFF;
    }
}

void func_801014A4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x16);
        arg0->f04 = 0xFF;
    }
}

void func_801014E8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x32);
        arg0->f04 = 0xFF;
    }
}

s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);
void func_8010207C(s8 arg0);

void func_8010152C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1D);
        if (func_8001DA58(0x22E) != 0) {
            func_8010207C(3);
        }
        arg0->f04 = 0xFF;
    }
}

void func_80101588(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x23);
        arg0->f04 = 0xFF;
    }
}

void func_801015CC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x26);
        arg0->f04 = 0xFF;
    }
}

void func_80101610(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x29);
        arg0->f04 = 0xFF;
    }
}

void func_80101654(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x2c);
        arg0->f04 = 0xFF;
    }
}

void func_80101698(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x33);
        arg0->f04 = 0xFF;
    }
}

void func_801016DC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1E);
        if (func_8001DA58(0x22E) != 0) {
            func_8010207C(3);
        }
        arg0->f04 = 0xFF;
    }
}

void func_80101738(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x24);
        arg0->f04 = 0xFF;
    }
}

void func_8010177C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x27);
        arg0->f04 = 0xFF;
    }
}

void func_801017C0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x2a);
        arg0->f04 = 0xFF;
    }
}

void func_80101804(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x2d);
        arg0->f04 = 0xFF;
    }
}

void func_80101848(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x34);
        arg0->f04 = 0xFF;
    }
}

void func_8010188C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x1F);
        if (func_8001DA58(0x22E) != 0) {
            func_8010207C(3);
        }
        arg0->f04 = 0xFF;
    }
}

void func_801018E8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x25);
        arg0->f04 = 0xFF;
    }
}

void func_8010192C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x28);
        arg0->f04 = 0xFF;
    }
}

void func_80101970(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x2b);
        arg0->f04 = 0xFF;
    }
}

void func_801019B4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x2e);
        arg0->f04 = 0xFF;
    }
}

void func_801019F8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x35);
        arg0->f04 = 0xFF;
    }
}

void func_80101A3C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x38);
        arg0->f04 = 0xFF;
    }
}

void func_80101A80(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80101E68(0x39);
        arg0->f04 = 0xFF;
    }
}

s32 func_80101AC4(StgRec *h) {
    if (func_8001DA58(0x235U) != 0) {
        func_8001DA8C(0x7E2U);
        func_8001DA8C(0x7E3U);
        func_8001DA8C(0x7E4U);
        func_8001DA8C(0x7E5U);
        func_8001DA8C(0x7E6U);
        func_8001DA8C(0x7E7U);
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

s32 func_80101B24(StgRec *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u32 D_8010AFC0[];

void func_80101B44(StgRec *arg0) {
    PS1_FN(StgFn, D_8010AFC0[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80101B80);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80101C1C);

void func_80101E40(void) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80101E68);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80101F58);

s32 func_8002FE74(u32 arg0);
extern s32 D_8010AFBC;
extern u32 D_80111D98[];

void func_8010207C(s8 arg0) {
    StgRec *temp_s0;
    s32 temp_v0;

    if (D_8010AFBC & ((1U << 31) >> (s8) arg0)) {
        temp_s0 = PS1_P(StgRec, D_80111D98[(s8) arg0]);
        temp_v0 = func_8002FE74(*(u8 *)((u8 *)temp_s0 + 1));
        if ((temp_v0 == 0x20) || (temp_v0 == 0x60)) {
            temp_s0->f08 = 2;
            {
                u32 *t1 = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)));
                u32 *t2 = PS1_P(u32, t1[temp_s0->f02]);
                PS1_FN(StgFn, t2[temp_s0->f04])(temp_s0);
            }
        }
        D_8010AFBC &= ~((1U << 31) >> arg0);
    }
}

extern u32 D_8010C73C[];

void func_8010215C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C73C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80102198);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80102358);

void func_80102514(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8010C76C[];

void func_80102534(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C76C[arg0->state])(arg0);
}

extern u8 D_8010C77C[][16];
s32 func_80104A24(s32);
void func_80102570(StgRec *arg0) {
    u8 *row = D_8010C77C[arg0->f0E & 3];

    arg0->fAC = func_80104A24(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80104984(s32);

void func_801025E0(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80104984(arg0->f02);
        arg0->state++;
    }
}

void func_80102654(StgRec *arg0) {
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

void func_801026BC(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010C7BC[];

void func_801026D8(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C7BC[arg0->state])(arg0);
}

s16 func_80104A74(StgRec *, s32);

void func_80102714(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80104A74(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8010C828[][16];
extern u8 D_8010C7E8[];
s32 func_80104A34(u8);
extern u8 D_8010C848[];
void func_8010276C(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010C828[0];
    u8 *idx = D_8010C7E8 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80104A34(arg0->f02);
        arg0->f44 = func_80104A74(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80104A24(arg0->f02);
        row = D_8010C828[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80104A34(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8010C848;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_80104AC4(StgRec *, s32, s32);
void func_801028D0(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80104AC4(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80104A24(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_801029B4(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_801029DC(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80102A58(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80104A24(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80104984(s32);

void func_80102AD4(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80104984(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80104A34(u8);
void func_80102B38(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80104A24(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80104A34(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80102C20(StgRec *arg0) {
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

u8 func_80104AC4(StgRec *, s32, s32);
s32 func_80104A34(u8);
void func_80102CDC(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104AC4(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80104A34(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80104A34(u8);

void func_80102D80(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80104A34(arg0->f02);
    }
}

extern u32 D_8010C858[];

void func_80102DC4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C858[arg0->state])(arg0);
}

void func_80102E00(StgRec *arg0) {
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

extern u8 D_8010C884[][16];
extern u8 D_8010C874[];
void func_80102E34(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010C884[0];
    u8 sel = D_8010C874[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80104A74(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80104A74(arg0, 1);
            arg0->fAC = func_80104A34(arg0->f02);
        }
        row = D_8010C884[0];
        break;
    case 1:
        arg0->fAC = func_80104A24(arg0->f02);
        row = D_8010C884[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80104A34(arg0->f02);
        row = D_8010C884[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80102FA0);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80103174);

void func_801032A4(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801032CC(StgRec *arg0) {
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

u8 func_80104AC4(StgRec *, s32, s32);
void func_80103374(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104AC4(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80104A34(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8010C8B4[];

void func_80103400(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C8B4[arg0->state])(arg0);
}

void func_8010343C(StgRec *arg0) {
    arg0->f44 = func_80104A74(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80103498);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801036C0);

void func_80103860(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80103888(StgRec *arg0) {
    if (func_80104AC4(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80104A24(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80103930(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80103994(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80104A34(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8010C920[];

void func_801039E4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C920[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80103A20(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80104A24(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51B0[];
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80103B0C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104984(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80104A24(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_80103BE0(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80104A24(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80104A24(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80103C84);

u8 func_80103C84(StgRec *);
void func_80103D08(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80103C84(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010C930[];

void func_80103DCC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C930[arg0->sub.cnt])(arg0);
}

void func_80103E08(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80104A24(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80103EF4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104984(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80104A24(arg0->f02);
    }
}

void func_80103FC8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80103C84(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010C93C[];

void func_8010408C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C93C[arg0->sub.cnt])(arg0);
}

void func_801040C8(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80104AC4(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80104A24(arg0->f02);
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

void func_8010421C(StgRec *arg0) {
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

s32 func_80104A24(s32);

void func_8010426C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80104A24(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8010C954[];

void func_801042D0(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C954[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010430C);

extern u8 D_800B51B0[];
u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_8010446C(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_801044F4(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80104A24(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_801045AC(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80104604(StgRec *arg0) {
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

extern u32 D_8010C968[];

void func_801046D8(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C968[arg0->sub.cnt])(arg0);
}

void func_80104714(StgRec *arg0) {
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

void func_801047FC(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_8010487C(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80104A24(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_8010491C(StgRec *arg0) {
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

s32 func_80104984(s32 arg0) {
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

s32 func_80104A24(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80104A34(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8010C6C0[];

s16 func_80104A74(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8010C6C0[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80104AC4);

extern u32 D_8010C974[];

void func_80104B6C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C974[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80104BA8);

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8010C980[];

void func_80104CB8(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8)arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f36A = rand();
    PS1_FN(StgFn, D_8010C980[arg0->f09])(arg0);
    if (arg0->f368 & 1) {
        func_80031824((u8 *)arg0);
        *(u16 *)&arg0->state = 0;
        arg0->f368 = (u16)(arg0->f368 & 0xFFFE);
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0x01000000);
}

void func_80104E08(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80104E28);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80104F7C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010506C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801051EC);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010528C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801053BC);

extern u32 D_8010C9AC[];

void func_80105474(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C9AC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801054B0);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801055F0);

void func_80105794(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801057B4);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801058CC);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80105A8C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80105B18);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80105C08);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80106048);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801060E8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801061D8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80106568);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801065FC);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801067A8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80106918);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80106A24);

extern u32 D_8010CA4C[];
void func_80107850(void);

void func_80106B28(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->sub.flags & 0x10) {
        func_80107850();
    }
    PS1_FN(StgFn, D_8010CA4C[arg0->f09])(arg0);
    temp_v0 = *(s16 *)&arg0->f352;
    if (temp_v0 != 0) {
        *(s16 *)&arg0->f352 = (s16)(temp_v0 - 1);
    }
    if (arg0->sub.flags & 1) {
        arg0->f09 = 0;
        *(s16 *)&arg0->state = 0;
        arg0->sub.flags = (u16)(arg0->sub.flags & 0xFFFE);
    }
}

void func_80106BCC(u8 *arg0) {
    func_80031824(arg0);
}

void func_80106BEC(StgRec *arg0) {
    StgSub *temp_a1;

    temp_a1 = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        arg0->sub.f4 = 0x1E;
        arg0->f350 = 0;
        /* fallthrough */
    case 1:
        temp_a1->f4 -= 1;
        if (temp_a1->f4 < 0) {
            temp_a1->flags |= 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80106C5C);

void func_80106E84(StgRec *arg0) {
    StgSub *temp_a1;

    temp_a1 = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x10;
        temp_a1->f4 = 0x14;
        arg0->f350 = 0;
        /* fallthrough */
    case 1:
        temp_a1->f4 = (s16)(temp_a1->f4 - 1);
        if (temp_a1->f4 < 0) {
            arg0->state = 2;
            arg0->fAC = 0x11;
            temp_a1->f4 = (s16)((*(u16 *)&temp_a1->f2 & 3) * 0x17); /* PS1-layout */
    case 2:
            temp_a1->f4 = (s16)(temp_a1->f4 - 1);
            if (temp_a1->f4 < 0) {
                arg0->state = 3;
                arg0->fAC = 0x17;
                temp_a1->f4 = 0x14;
    case 3:
                temp_a1->f4 = (s16)(temp_a1->f4 - 1);
                if (temp_a1->f4 < 0) {
                    temp_a1->flags = (u16)(temp_a1->flags | 1);
                }
            }
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80106F90);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107264);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010754C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801076F0);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801077E8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107850);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801078A0);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107990);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107C24);

extern u32 D_8010CAAC[];

void func_80107CB8(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    VECTOR scale;
    MATRIX *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    arg0->fBE = rand();
    PS1_FN(StgFn, D_8010CAAC[arg0->f08])(arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    func_80051B68((u8 *)arg0, 1, -1, 0x01000008);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107DB0);

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern u32 D_8010CAB8[];

void func_80107EB0(StgRec *arg0) {
    if (func_8001DA58(4) != 0) {
        arg0->f00 = arg0->f00 | 2;
    }
    PS1_FN(StgFn, D_8010CAB8[arg0->f09])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    if (*(u16 *)((u8 *)arg0 + 0xBC) & 1) {
        arg0->f09 = 0;
        *(s16 *)&arg0->state = 0;
        *(u16 *)((u8 *)arg0 + 0xBC) = (u16)(*(u16 *)((u8 *)arg0 + 0xBC) & 0xFFFE);
    }
}

void func_80107F60(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107F80);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80107FF4);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801083E4);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010849C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801085EC);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80108794);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801088BC);

extern u32 D_8010CBB8[];

void func_801089B8(StgRec *arg0) {
    PS1_FN(StgFn, D_8010CBB8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801089F4);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80108CAC);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80108D18);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80108E40);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80108EAC);

void func_80108FD0(void) {}

void func_80108FD8(void) {}

extern u32 D_80111C84[];

void func_80108FE0(StgRec *arg0) {
    PS1_FN(StgFn, D_80111C84[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010901C);

void func_80051B68(u8 *, s32, s32, u32);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
extern u32 D_80111C90[];

void func_801090CC(StgRec *arg0) {
    union {
        StgPos p;
        Bytes8 b;
    } tmp;

    PS1_FN(StgFn, D_80111C90[arg0->f03])(arg0);
    if (arg0->f03 != 2) {
        func_80051B68((u8 *)arg0, 7, 0, 0);
        tmp.b = *(Bytes8 *)((u8 *)arg0 + 0x38); /* PS1-layout: the position at 0x38 and the 2 bytes after it */
        tmp.p.y -= 0x2D;
        func_800341BC((u8 *)&tmp, 0x28, 0, 0x8000, *(u8 *)((u8 *)arg0 + 1), (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
        *(u32 *)((u8 *)arg0 + 0x48) = 0;
    }
}

void func_80031A4C(u8 *);
void func_8010919C(StgRec *arg0) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = arg0->f38;
        p->f38.y = arg0->f38.y - 0x28;
        func_80031A4C((u8 *)arg0);
    }
}

extern u32 D_80111C9C[];

void func_80109218(StgRec *arg0) {
    PS1_FN(StgFn, D_80111C9C[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109254);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801092F8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801094D8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010967C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109754);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801097E0);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_801099D8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109A60);

extern u32 D_80111CC4[];

void func_80109B28(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    union {
        StgPos p;
        Bytes8 b;
    } tmp;

    func_80051B68((u8 *)arg0, 7, 0, 0);
    PS1_FN(StgFn, D_80111CC4[arg0->f08])(arg0);
    tmp.b = *(Bytes8 *)((u8 *)arg0 + 0x38); /* PS1-layout: the position at 0x38 and the 2 bytes after it */
    tmp.p.y -= 0x2D;
    func_800341BC((u8 *)&tmp, 0x32, 0, 0x8000, *(u8 *)((u8 *)arg0 + 1), (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0x48) = 0;
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109BE8);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109C8C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109CCC);

void func_80109EB8(StgRec *arg0) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = arg0->f38;
        p->f38.y = arg0->f38.y - 0x28;
        func_80031A4C((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_80109F34);

extern u32 D_80111D14[];

void func_80109FA0(StgRec *arg0) {
    PS1_FN(StgFn, D_80111D14[arg0->f08])(arg0);
}

void func_80109FDC(StgRec *arg0) {
    arg0->f08 = 1;
}

extern u8 D_800987B5;
extern u8 D_80111CE0[];

void func_80109FE8(StgRec *arg0) {
    u8 temp_v0;

    if ((D_800987B0 != 0) && (D_800987B5 < 0x10U)) {
        temp_v0 = D_80111CE0[D_800987B5];
        arg0->f0C = temp_v0;
        if (temp_v0 != 0) {
            arg0->f08 = 2;
            arg0->f09 = 0;
            arg0->f0F = 0;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010A044);

extern u32 D_80111D20[];

void func_8010A248(StgRec *arg0) {
    PS1_FN(StgFn, D_80111D20[arg0->f08])(arg0);
}

u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80111D2C[0x14]; /* a 0x14-byte spawn record */

void func_8010A284(StgRec *arg0) {
    StgRec *temp_v0;

    temp_v0 = (StgRec *)func_8001EAE8(D_80111D2C);
    temp_v0->f06 &= 0xDF;
    arg0->f1C = (s32)PS1_A(temp_v0);
    arg0->f08 = 1;
}

s32 func_8010A484(StgRec *arg0);

void func_8010A2D4(StgRec *arg0) {
    StgRec *temp_a0;

    temp_a0 = PS1_P(StgRec, arg0->f1C);
    if ((temp_a0->state == 0) && (func_8010A484(temp_a0) & 0xFF)) {
        arg0->f08 = 2;
        arg0->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010A32C);

INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text", func_8010A484);
