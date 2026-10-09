#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"

void func_8001DEE4(void);
void func_8001E4C4(void *, void *);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_80109BB4;
extern StgEnt8 D_80109BBC[];

extern u8 D_80109BAC[];

extern u8 D_80109BA4[];

extern u8 D_80109B9C[];

extern u8 D_80109B94[];

void func_8001DF10(void *);
extern u8 D_80109B8C[];

void func_80031988(u8 *arg0);

s16 func_80103F0C(StgRec *, s32);

void func_80053A30(void);
void func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_80031824(u8 *arg0);

extern u8 D_8010945C[];
extern u8 D_80109568[];
extern u8 D_80109584[];
extern u8 D_80109644[];
extern u8 D_80109684[];
extern u8 D_801096C4[];
void func_801000B4(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010945C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80109568);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80109584);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80109644);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80109684);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801096C4);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010011C);

void func_80100284(void) {
    func_8001DEE4();
    func_8001E4C4(&D_80109BB4, &D_80109BBC[D_800C1B62]);
    D_800989FC = 0;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801002D0);

void func_80100370(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80109B8C);
        arg0->f04++;
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801003C4);

void func_80100428(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80109B94);
        arg0->f04++;
    }
}

void func_8010047C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80109B9C);
        arg0->f04++;
    }
}

void func_801004D0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80109BA4);
        arg0->f04++;
    }
}

void func_80100524(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80109BAC);
        arg0->f04++;
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80100578);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801005F4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80100640);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801007CC);

void func_80100A50(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80100A70);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80100ADC);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80100CAC);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80100EA4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80101218);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010139C);

extern u32 D_8010A1BC[];

void func_801015F4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A1BC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80101630);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801017F0);

void func_801019AC(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8010A1EC[];

void func_801019CC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A1EC[arg0->state])(arg0);
}

extern u8 D_8010A1FC[][16];
s32 func_80103EBC(s32);
void func_80101A08(StgRec *arg0) {
    u8 *row = D_8010A1FC[arg0->f0E & 3];

    arg0->fAC = func_80103EBC(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80103E1C(s32);

void func_80101A78(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80103E1C(arg0->f02);
        arg0->state++;
    }
}

void func_80101AEC(StgRec *arg0) {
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

void func_80101B54(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010A23C[];

void func_80101B70(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A23C[arg0->state])(arg0);
}

s16 func_80103F0C(StgRec *, s32);

void func_80101BAC(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80103F0C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8010A2A8[][16];
extern u8 D_8010A268[];
s32 func_80103ECC(u8);
extern u8 D_8010A2C8[];
void func_80101C04(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010A2A8[0];
    u8 *idx = D_8010A268 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80103ECC(arg0->f02);
        arg0->f44 = func_80103F0C(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80103EBC(arg0->f02);
        row = D_8010A2A8[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80103ECC(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8010A2C8;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
u8 func_80103F5C(StgRec *, s32, s32);
void func_80101D68(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80103F5C(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80103EBC(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80101E4C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80101E74(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80101EF0(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80103EBC(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80103E1C(s32);

void func_80101F6C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80103E1C(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80103ECC(u8);
void func_80101FD0(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80103EBC(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80103ECC(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_801020B8(StgRec *arg0) {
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

u8 func_80103F5C(StgRec *, s32, s32);
s32 func_80103ECC(u8);
void func_80102174(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80103F5C(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80103ECC(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80103ECC(u8);

void func_80102218(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80103ECC(arg0->f02);
    }
}

extern u32 D_8010A2D8[];

void func_8010225C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A2D8[arg0->state])(arg0);
}

void func_80102298(StgRec *arg0) {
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

extern u8 D_8010A304[][16];
extern u8 D_8010A2F4[];
void func_801022CC(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010A304[0];
    u8 sel = D_8010A2F4[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80103F0C(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80103F0C(arg0, 1);
            arg0->fAC = func_80103ECC(arg0->f02);
        }
        row = D_8010A304[0];
        break;
    case 1:
        arg0->fAC = func_80103EBC(arg0->f02);
        row = D_8010A304[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80103ECC(arg0->f02);
        row = D_8010A304[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80102438);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010260C);

void func_8010273C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80102764(StgRec *arg0) {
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

u8 func_80103F5C(StgRec *, s32, s32);
void func_8010280C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80103F5C(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80103ECC(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8010A334[];

void func_80102898(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A334[arg0->state])(arg0);
}

void func_801028D4(StgRec *arg0) {
    arg0->f44 = func_80103F0C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80102930);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80102B58);

void func_80102CF8(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
void func_80102D20(StgRec *arg0) {
    if (func_80103F5C(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80103EBC(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80102DC8(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80102E2C(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80103ECC(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8010A3A0[];

void func_80102E7C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A3A0[arg0->sub.cnt])(arg0);
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
void func_80063BC8(s32, s32, s32, s32);
void func_80102EB8(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80103EBC(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51B0[];
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80102FA4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80103E1C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80103EBC(arg0->f02);
    }
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern s8 D_800987B0;
void func_80103078(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80103EBC(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80103EBC(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010311C);

u8 func_8010311C(StgRec *);
void func_801031A0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010311C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010A3B0[];

void func_80103264(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A3B0[arg0->sub.cnt])(arg0);
}

void func_801032A0(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80103EBC(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010338C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80103E1C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80103EBC(arg0->f02);
    }
}

void func_80103460(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010311C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010A3BC[];

void func_80103524(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A3BC[arg0->sub.cnt])(arg0);
}

void func_80103560(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80103F5C(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80103EBC(arg0->f02);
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

void func_801036B4(StgRec *arg0) {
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

s32 func_80103EBC(s32);

void func_80103704(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80103EBC(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8010A3D4[];

void func_80103768(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A3D4[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801037A4);

extern u8 D_800B51B0[];
u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80103904(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010398C(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80103EBC(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80103A44(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80103A9C(StgRec *arg0) {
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

extern u32 D_8010A3E8[];

void func_80103B70(StgRec *arg0) {
    PS1_FN(StgFn, D_8010A3E8[arg0->sub.cnt])(arg0);
}

void func_80103BAC(StgRec *arg0) {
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
void func_80103C94(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80103D14(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80103EBC(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80103DB4(StgRec *arg0) {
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

s32 func_80103E1C(s32 arg0) {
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

s32 func_80103EBC(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80103ECC(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8010A140[];

s16 func_80103F0C(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8010A140[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80103F5C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104004);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801040D0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801041A4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801045E4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010474C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801047D4);

void func_8010489C(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_801048BC(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801048E4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104A14);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104A88);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104AF8);

extern u32 D_8010A3FC[];
void func_80104B5C(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010A3FC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104BF8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104C8C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104D04);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104DB4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80104F20);

void func_80105214(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80105234);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80105298);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801057C8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801058E8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80105C0C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80105CE0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80105E6C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80105F7C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106174);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106394);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106558);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106694);

void func_801067A0(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801067C0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106964);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106C30);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106D00);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106E04);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80106FCC);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80107024);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010707C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801070C0);

extern u32 D_8010A478[];
void func_80107104(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010A478[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801071A0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80107364);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801075CC);

void func_80107638(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_80107678(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801076A8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801076F8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80107B00);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80107C78);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80107DBC);

extern u32 D_8010E138[];

void func_80107EBC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E138[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80107EF8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108188);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801081EC);

void func_801082D0(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108324);

extern u32 D_8010E14C[];

void func_80108394(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E14C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801083D0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108688);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801086F4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_8010881C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108888);

void func_801089AC(void) {}

void func_801089B4(void) {}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801089BC);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108A08);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108CB8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80108DA4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_80109034);

extern u32 D_8010E26C[];

void func_80109050(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E26C[arg0->f08])(arg0);
}

void func_8010908C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text", func_801090A8);
