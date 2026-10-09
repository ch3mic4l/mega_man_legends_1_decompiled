#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"

extern u16 Game_stage;

void func_8001EC0C(void);
void func_8001F070(void);

void func_80108834(StgRec *);

extern u8 D_80110054[];

extern u8 D_80110084[];

void func_8001DF10(void *);
extern u8 D_8011005C[];

void func_80031988(u8 *arg0);

s16 func_80104C50(StgRec *, s32);

void func_80053A30(void);
void func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_8010A518(void *arg0);

void func_80031824(u8 *arg0);

extern u8 D_8010F048[];
extern u8 D_8010F1D4[];
extern u8 D_8010F1F0[];
extern u8 D_8010F2AC[];
extern u8 D_8010F2EC[];
extern u8 D_8010F2F0[];
void func_801002EC(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010F048);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010F1D4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010F1F0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010F2AC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010F2EC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010F2F0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80100354);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801006B0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801006FC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010079C);

void func_80100838(void) {}

void func_80100840(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8011005C);
        arg0->f04++;
    }
}

void func_80100894(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80110084);
        arg0->f04++;
    }
}

void func_801008E8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80110054);
        arg0->f04++;
    }
}

void func_8010093C(void) {}

void func_8001DF10(void *);
extern u8 D_80110064[];

void func_80100944(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80110064);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8011008C[];

void func_80100990(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8011008C);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8011006C[];

void func_801009DC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8011006C);
        arg0->f04 = 0xFF;
    }
}

void func_80100A28(StgRec *arg0) {
    if (arg0->f04 == 0) {
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80110074[];

void func_80100A44(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80110074);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8011007C[];

void func_80100A90(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8011007C);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80100ADC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80100B38);

s32 func_80100B94(void) {
    func_8001DA8C(0x1FF);
    return 0;
}

s32 func_80100BB4(void) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u32 D_80110138[];

void func_80100BD4(StgRec *arg0) {
    PS1_FN(StgFn, D_80110138[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80100C10);

void func_80100E38(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

void func_80100E60(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80100E68);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101068);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801010C8);

void func_80101178(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801011B8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101338);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101384);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101510);

void func_80101794(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801017B4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101820);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801019F0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101BE8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80101F5C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801020E0);

extern u32 D_80114424[];

void func_80102338(StgRec *arg0) {
    PS1_FN(StgFn, D_80114424[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80102374);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80102534);

void func_801026F0(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80114454[];

void func_80102710(StgRec *arg0) {
    PS1_FN(StgFn, D_80114454[arg0->state])(arg0);
}

extern u8 D_80114464[][16];
s32 func_80104C00(s32);
void func_8010274C(StgRec *arg0) {
    u8 *row = D_80114464[arg0->f0E & 3];

    arg0->fAC = func_80104C00(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80104B60(s32);

void func_801027BC(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80104B60(arg0->f02);
        arg0->state++;
    }
}

void func_80102830(StgRec *arg0) {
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

void func_80102898(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_801144A4[];

void func_801028B4(StgRec *arg0) {
    PS1_FN(StgFn, D_801144A4[arg0->state])(arg0);
}

s16 func_80104C50(StgRec *, s32);

void func_801028F0(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80104C50(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80114510[][16];
extern u8 D_801144D0[];
s32 func_80104C10(u8);
extern u8 D_80114530[];
void func_80102948(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80114510[0];
    u8 *idx = D_801144D0 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80104C10(arg0->f02);
        arg0->f44 = func_80104C50(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80104C00(arg0->f02);
        row = D_80114510[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80104C10(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80114530;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
u8 func_80104CA0(StgRec *, s32, s32);
void func_80102AAC(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80104CA0(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80104C00(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80102B90(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80102BB8(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80102C34(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80104C00(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80104B60(s32);

void func_80102CB0(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80104B60(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80104C10(u8);
void func_80102D14(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80104C00(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80104C10(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80102DFC(StgRec *arg0) {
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

u8 func_80104CA0(StgRec *, s32, s32);
s32 func_80104C10(u8);
void func_80102EB8(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104CA0(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80104C10(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80104C10(u8);

void func_80102F5C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80104C10(arg0->f02);
    }
}

extern u32 D_80114540[];

void func_80102FA0(StgRec *arg0) {
    PS1_FN(StgFn, D_80114540[arg0->state])(arg0);
}

void func_80102FDC(StgRec *arg0) {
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

extern u8 D_8011456C[][16];
extern u8 D_8011455C[];
void func_80103010(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8011456C[0];
    u8 sel = D_8011455C[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80104C50(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80104C50(arg0, 1);
            arg0->fAC = func_80104C10(arg0->f02);
        }
        row = D_8011456C[0];
        break;
    case 1:
        arg0->fAC = func_80104C00(arg0->f02);
        row = D_8011456C[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80104C10(arg0->f02);
        row = D_8011456C[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010317C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80103350);

void func_80103480(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801034A8(StgRec *arg0) {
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

u8 func_80104CA0(StgRec *, s32, s32);
void func_80103550(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104CA0(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80104C10(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8011459C[];

void func_801035DC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011459C[arg0->state])(arg0);
}

void func_80103618(StgRec *arg0) {
    arg0->f44 = func_80104C50(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80103674);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010389C);

void func_80103A3C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
void func_80103A64(StgRec *arg0) {
    if (func_80104CA0(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80104C00(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80103B0C(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80103B70(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80104C10(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_80114608[];

void func_80103BC0(StgRec *arg0) {
    PS1_FN(StgFn, D_80114608[arg0->sub.cnt])(arg0);
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
void func_80063BC8(s32, s32, s32, s32);
void func_80103BFC(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80104C00(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51B0[];
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80103CE8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104B60(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80104C00(arg0->f02);
    }
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern s8 D_800987B0;
void func_80103DBC(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80104C00(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80104C00(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80103E60);

u8 func_80103E60(StgRec *);
void func_80103EE4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80103E60(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80114618[];

void func_80103FA8(StgRec *arg0) {
    PS1_FN(StgFn, D_80114618[arg0->sub.cnt])(arg0);
}

void func_80103FE4(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80104C00(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_801040D0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104B60(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80104C00(arg0->f02);
    }
}

void func_801041A4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80103E60(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80114624[];

void func_80104268(StgRec *arg0) {
    PS1_FN(StgFn, D_80114624[arg0->sub.cnt])(arg0);
}

void func_801042A4(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80104CA0(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80104C00(arg0->f02);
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

void func_801043F8(StgRec *arg0) {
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

s32 func_80104C00(s32);

void func_80104448(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80104C00(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8011463C[];

void func_801044AC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011463C[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801044E8);

extern u8 D_800B51B0[];
u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80104648(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_801046D0(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80104C00(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80104788(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_801047E0(StgRec *arg0) {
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

extern u32 D_80114650[];

void func_801048B4(StgRec *arg0) {
    PS1_FN(StgFn, D_80114650[arg0->sub.cnt])(arg0);
}

void func_801048F0(StgRec *arg0) {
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
void func_801049D8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80104A58(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80104C00(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80104AF8(StgRec *arg0) {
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

s32 func_80104B60(s32 arg0) {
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

s32 func_80104C00(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80104C10(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_801143A8[];

s16 func_80104C50(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_801143A8[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80104CA0);

extern u32 D_8011465C[];

void func_80104D48(StgRec *arg0) {
    PS1_FN(StgFn, D_8011465C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80104D84);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80104EC4);

void func_80105068(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105088);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801051A0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105360);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801053EC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801054B8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010558C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801059CC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105B34);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105BBC);

void func_80105C84(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80105CA4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105CCC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105DFC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105E70);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105EE0);

extern u32 D_80114684[];
void func_80105F44(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80114684[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80105FE0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80106074);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801060EC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010619C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80106308);

void func_801065FC(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010661C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80106680);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80106BB0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80106CD0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80106FF4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801070C8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80107254);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80107364);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010755C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010777C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80107940);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80107A7C);

void func_80107B88(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80107BA8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80107D4C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108018);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801080E8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801081EC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801083B4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010840C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108464);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801084A8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801084EC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801085DC);

void func_801086DC(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80108834(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108734);

void func_80108814(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108834);

void func_80108910(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108964);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108AC8);

void func_80108C48(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108C68);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80108FC4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80109074);

void func_8010924C(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010925C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80109488);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801096CC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80109748);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80109800);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010988C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_801098FC);

extern u32 D_8011489C[];

void func_80109A6C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011489C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80109AA8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_80109E50);

void func_8010A2C8(void) {}

void func_8010A2D0(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

void func_8010A2F4(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_8010A324(void) {}

void func_8010A32C(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

void func_8010A380(void *arg0) {
    func_8010A518(arg0);
}

void func_8010A3A0(void *arg0) {
    func_8010A518(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010A3C0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010A468);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010A518);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010A584);

extern u32 D_801148C0[];
void func_8010A664(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_801148C0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010A700);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010A8C4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010AB2C);

void func_8010AB98(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8010ABD8(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010AC08);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010ACA4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010AD74);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010AE98);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010AF4C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010AF9C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010B3A4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010B51C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010B660);

extern u32 D_801148E8[];

void func_8010B760(StgRec *arg0) {
    PS1_FN(StgFn, D_801148E8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010B79C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BA54);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BAC0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BBE8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BC54);

void func_8010BD78(void) {}

void func_8010BD80(void) {}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BD88);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BE48);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010BFA4);

extern u32 D_80114920[];

void func_8010C05C(StgRec *arg0) {
    PS1_FN(StgFn, D_80114920[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010C098);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010C1E8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010C4F0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CA70);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CABC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CB24);

void func_8010CBD0(u8 arg0, u8 arg1) {
    s32 t;
    if (Game_stage == 0x105) {
        t = arg0 * 4 + 0x681;
        func_8001DA8C(t + arg1);
    }
}

extern u32 D_8011494C[];

void func_8010CC10(StgRec *arg0) {
    PS1_FN(StgFn, D_8011494C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CC4C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CCFC);

void func_80031A4C(u8 *);
void func_8010CDCC(StgRec *arg0) {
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

extern u32 D_80114964[];

void func_8010CE48(StgRec *arg0) {
    PS1_FN(StgFn, D_80114964[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CE84);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010CF28);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D108);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D2AC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D384);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D410);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D608);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D690);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D758);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D818);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D8BC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010D8FC);

void func_8010DAE8(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010DB64);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010DBD0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010DC1C);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010DECC);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010DFB8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E248);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E264);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E2D0);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E3C8);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E504);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E628);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E768);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E890);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010E940);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010EA6C);

extern u32 D_80114A80[];

void func_8010EB28(StgRec *arg0) {
    PS1_FN(StgFn, D_80114A80[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010EB64);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010EDF4);

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010EE58);

void func_8010EF3C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text", func_8010EF90);
