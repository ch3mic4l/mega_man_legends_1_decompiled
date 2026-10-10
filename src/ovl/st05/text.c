#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"

#include "psyq/libc.h"
#include "scene.h"
#include "objhdr.h"

extern u16 Game_stage;

void func_80052528(s32 arg0);

void func_80105C18(s32);

s32 func_8003648C(void *, void *);

void func_8001EC0C(void);
void func_8001F070(void);

void func_801168C0(StgRec *);

s16 func_8010FD18(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, u8);
extern s8 D_800C1B10;

void func_80112284(void *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

extern u32 D_8012D9C4[], D_8012DB04[], D_8012DB2C[], D_8012DBEC[], D_8012DC1C[], D_8012DC30[];

void func_8010088C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8012D9C4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8012DB04);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8012DB2C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8012DBEC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8012DC1C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8012DC30);
}

extern u32 D_8012DCFC[], D_8012DFB8[], D_8012E1F4[], D_8012E438[];
extern u32 D_8012E208[], D_8012E2D0[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 D_8012E44C[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
s32 func_8001DA58(u32);
void func_80022FD4(void *);
void func_8002EA50(void *, s32);
void func_800371A0(void *, void *);
void func_8005DC10(s32);
void func_80106B28(void);
void func_8003AC9C(s32, s32);
s32 func_80048C60(s16 *);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by pc_functest: src/pc/functest/st05_func_801008F4_dbl.c (recording doubles for the nine callees: arguments,
 * call order and count, the reloads of the entry byte, the two asm branches) and, as integration coverage with the real callees, st05_func_801008F4.c; compiled by make pc-check
 * (overlays are not in make nonmatching-check). The match attempt (and 12 min of the permuter) stopped at 5 differing lines, the operand
 * order of the five `addu at,a0,at` that form the table addresses (cc1 gives `at,at,a0` however the index is written); the same shape
 * as st01's func_80100098 and st07's func_801000B0. Sets up the draw parameters for the entry D_800C1B61 selects: a rectangle in
 * scratchpad 0x40..0x47, its table word at 0x48, 0x8015C000 at 0x4C and the table word at 0x50, the stage-specific flags for
 * entries 0 and 1, then the draw and func_80106B28. */
void func_801008F4(void) {
    s32 o;
    s32 x, y, w, h;
    u32 word;
    func_80022FD4(PS1_P(void, D_8012DCFC[D_800C1B61[0]]));
    o = D_800C1B61[0] * 8;
    w = *(o + D_80164006);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = *(o + D_80164007);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = *(o + D_80164004);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = *(o + D_80164005);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    word = *(u32 *)(o + D_80164008);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = word;
    switch (D_800C1B61[0]) {
    case 0:
        if (func_8001DA58(0x208) != 0) {
            D_800B5320[0] = 4;
            D_800B5321[0] = 0;
            D_800B55FE[0] = -1;
        } else if (func_8001DA58(0x235) != 0) {
            D_800B5321[0] = 1;
            D_800B5320[0] = 0;
            D_800B55FE[0] = -1;
        } else {
            D_800B55FE[0] = 0;
        }
        if (func_8001DA58(0x214) != 0 && func_8001DA58(0x24A) == 0) {
            func_8003AC9C(func_80048C60(D_8012E44C), 0xF0000);
            func_8003AC9C(func_80048C60(D_8012E44C + 4), 0xF0100);
        }
        break;
    case 1:
        if (func_8001DA58(9) == 0) {
            D_800B55FE[0] = 1;
        }
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8012E1F4[D_800C1B61[0]];
    func_8002EA50(PS1_P(void, D_8012DFB8[D_800C1B61[0]]), D_800C356D[0]);
    func_800371A0(&D_8012E2D0[D_8012E438[D_800C1B61[0]] * 2], &D_8012E208[D_800C1B61[0] * 10]);
    func_8005DC10(0);
    func_80106B28();
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801008F4);
#endif

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80100B5C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80100BDC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80100C9C);

void func_8001A050(s16 arg0, StgPos *arg1);
extern u32 D_80137DA0;

void func_80100D90(StgHdlRec *h) {
    StgRec *temp_a1;
    StgRec *temp_v1;
    u8 *temp_a0;

    temp_a1 = (StgRec *)h;
    if (temp_a1->f10 == 0) {
        temp_v1 = PS1_P(StgRec, temp_a1->f24);
        temp_a0 = PS1_P(u8, D_80137DA0);
        *(u16 *)((u8 *)temp_v1 + 0x18) = (u16) (*(u16 *)((u8 *)temp_v1 + 0x18) - 0x40);
        *temp_a0 |= 2;
    }
    temp_a1 = PS1_P(StgRec, temp_a1->f24);
    if (temp_a1->fA6 == 1) {
        func_8001A050(0x111, &temp_a1->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80100E08);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010105C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801011A0);

void func_80101220(void) {}

void func_80101228(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        func_80053A08(0, 0xE);
        PS1_P(StgRec, arg0->f28)->f08 = 8;
        PS1_P(StgRec, arg0->f28)->f0F = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010127C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101330);

void func_801013E0(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101420);

void func_801016E8(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801016F0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801017C4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801019DC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101A70);

void func_80101BE4(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101C24);

extern u8 D_800B51B0[];
void Cd_enqueue_6(s32 arg0);
void func_8002FBF4(u8 *);
extern s16 D_800B51B8;

void func_80101ED0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *pl = D_800B51B0;

    if (arg0->f10 == 0) {
        D_800B51B8 = 3;
        pl[0] &= 0xFD;
        func_8002FBF4(pl);
        Cd_enqueue_6(0x55);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101F1C);

/* A halfword at 0x0A of a StgRec, written by the handlers below (PS1-layout: overlaps StgRec's state byte and f0B, so it is its own type). */
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);

void func_801028D0(s32);
extern s8 D_80137DBC;

void func_80101FC0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, arg0->f2C);
    StgHalfA *half = PS1_P(StgHalfA, arg0->f2C);

    if (arg0->f10 == 0) {
        func_801028D0(3);
        obj->f09 = 0;
        half->fA = 0;
        D_80137DBC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80102008);

void func_801028D0(s32 arg0);

void func_801020B4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_s0;
    StgRec *temp_s1;
    StgRec *temp_s2;
    StgRec *temp_s3;

    temp_s0 = PS1_P(StgRec, arg0->f34);
    temp_s1 = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x38));
    temp_s2 = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x3C));
    temp_s3 = PS1_P(StgRec, arg0->f2C);
    if (arg0->f10 == 0) {
        func_801028D0(3);
        temp_s0->f08 = 2;
        temp_s1->f08 = 2;
        temp_s2->f08 = 2;
        *(s16 *)&temp_s3->state = 1;
        D_80137DBC = 0;
    }
}

void func_80102130(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, arg0->f2C);
    StgHalfA *half = PS1_P(StgHalfA, arg0->f2C);

    if (arg0->f10 == 0) {
        obj->f09 = 0;
        half->fA = 2;
    }
}

void func_80102150(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgHalfA *half = PS1_P(StgHalfA, arg0->f2C);

    if (arg0->f10 == 0) {
        half->fA = 3;
    }
}

void func_8010216C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgHalfA *half = PS1_P(StgHalfA, arg0->f2C);

    if (arg0->f10 == 0) {
        half->fA = 4;
    }
}

void func_80102188(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, arg0->f24);
    StgHalfA *half = PS1_P(StgHalfA, arg0->f24);
    u8 *fl = PS1_P(u8, arg0->f2C);

    if (arg0->f10 == 0) {
        fl[0] &= 0xFD;
        obj->f09 = 1;
        half->fA = 0;
        func_801028D0(1);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801021D4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801021F4);

extern s8 D_80137DBC;
extern s8 D_800B5318;
extern s8 D_800B5319;

void func_80102374(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, arg0->f24);

    if (arg0->f10 == 0) {
        D_80137DBC = 0;
        obj->f09 = 5;
    } else {
        D_800B5318 = 0;
        D_800B5319 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801023AC);

extern s32 D_800B55E0;
extern s16 D_800B55EC;
extern u8 D_800B55F8;

void func_8010249C(StgHdlRec *h) {
    u8 *temp_a1;
    StgRec *temp_a2;

    temp_a1 = D_800B51B0;
    temp_a2 = PS1_P(StgRec, ((StgRec *)h)->f24);
    if (((StgRec *)h)->f10 == 0) {
        D_800B55F8 = 0;
        *temp_a1 &= 0xFD;
        D_800B55E0 = (s32) ((u32) D_800B55EC << 0x10);
        *(s16 *)((u8 *)(StgRec *)h + 0x6) = 0; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0x46) {
        temp_a2->f09 = 7;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801024FC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80102588);

void func_80102854(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a1;
    StgRec *temp_s0;

    temp_a1 = PS1_P(StgRec, arg0->f2C);
    temp_s0 = PS1_P(StgRec, arg0->f30);
    if (arg0->f10 == 0) {
        temp_a1->f0D = 1;
        temp_a1->f0E = (u8) (temp_a1->f0E + 1);
    }
    if (arg0->f10 == 0x122) {
        func_8003187C((u8 *)temp_a1);
        temp_s0->f0F = 1;
    }
}

extern s8 D_800B5318;
extern s8 D_800B5319;

void func_801028B8(StgHdlRec *arg0) {
    D_800B5318 = 0;
    D_800B5319 = 0;
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_801028D0(s32 arg0) {
    D_800C356C = -1;
    D_800C356E = 5;
    D_800C3560 = 0x400;
    D_800C3562 = -1;
    D_800C3564 = 0x1BE0;
    D_800C356A = 0x800;
    D_800C356F = (s8) arg0;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80102944);

extern u32 D_8012EF08[];

void func_80102A6C(StgRec *arg0) {
    PS1_FN(StgFn, D_8012EF08[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80102AA8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80102BDC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80102E3C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010301C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801032A0);

void func_80103558(StgHdlRec *arg0) {}

void func_80103768(s32);
void func_801037CC(u8 *);

void func_80103560(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *pl = D_800B51B0;

    if (arg0->f10 == 0) {
        D_800B55F8 = 0x88;
        pl[0] |= 2;
        func_80103768(1);
    }
    if (arg0->f10 == 0x14 || arg0->f10 == 0x32 || arg0->f10 == 0x50) {
        func_80103768(2);
    } else if (arg0->f10 == 0x28 || arg0->f10 == 0x46 || arg0->f10 == 0x64) {
        func_80103768(1);
    }
    func_801037CC(pl);
}

extern u8 D_800B51B0[];
void func_80103744(void);

void func_80103610(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B5318 = 0;
        D_800B5319 = 0;
        D_800B51B0[0] &= 0xFD;
        func_80103744();
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103660);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801036C8);

void func_80103734(void) {}

void func_8010373C(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103744);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103768);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801037CC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801038C4);

/* An 8-entry table of 12-byte object slots at D_80137E18: the flag byte, bit 0 = live, and the address of the slot's per-frame code (PS1-layout). */
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot D_80137E18[8];
extern u32 D_8012F458[];
void func_8001DCD0(u32 n);

/* The title screen's per-frame step: the handler of the controller's state D_8012F458[c->state], then the code of every live slot of D_80137E18 (called with the
 * slot), then func_8001DCD0 on the four flags 0x619..0x61C. */
void func_80103A58(TitleCtl *c) {
    ObjSlot *s;

    PS1_FN(TitleFn, D_8012F458[c->state])(c);
    for (s = D_80137E18; s < D_80137E18 + 8; s++) {
        if (s->flags & 1) {
            PS1_FN(SlotFn, s->fn)(s);
        }
    }
    func_8001DCD0(0x619);
    func_8001DCD0(0x61A);
    func_8001DCD0(0x61B);
    func_8001DCD0(0x61C);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103B10);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103E68);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80104000);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80104250);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801044F4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80104774);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80104BD0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80104E08);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80104FFC);

void func_80105220(TitleCtl *c) {
    ObjSlot *s;

    PS1_FN(TitleFn, D_8012F458[c->state])(c);
    for (s = D_80137E18; s < D_80137E18 + 8; s++) {
        if (s->flags & 1) {
            PS1_FN(SlotFn, s->fn)(s);
        }
    }
    func_8001DCD0(0x619);
    func_8001DCD0(0x61A);
    func_8001DCD0(0x61B);
    func_8001DCD0(0x61C);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801052D8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010573C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010582C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80105944);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80105AA8);

void func_80105BF0(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80105C18);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80105D08);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80105E2C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80105F2C);

extern u32 D_80130638[];

void func_8010602C(s32 arg0, s32 arg1) {
    ObjSlot *slot = &D_80137E18[arg0 & 0xFF];

    slot->flags = 1;
    slot->pad1[1] = 0;
    slot->pad1[2] = 0;
    slot->fn = D_80130638[arg1 & 0xFF];
}

void func_80106074(s32 arg0) {
    D_80137E18[arg0 & 0xFF].flags = 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80106098);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801060D4);

void func_80106514(void) {}

void func_8010651C(void) {}

void func_80106524(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80106564);

void func_80017C30(u32);
void func_8001F158(void);
extern u32 D_80098A58;

void func_80106670(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80053A08(0, 0x78);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801066D4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801067A0);

void func_801067D0(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        func_80053A08(0, 0x79);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
    }
}


void func_80017C30(u32);
void func_8001F158(void);
extern u32 D_80098A58;

void func_80106840(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (arg0->f10 >= 0xB6)) {
        func_80017C30(9);
        arg0->state = 0;
        func_8001F158();
    }
}

void func_8010689C(void) {}

void func_8002EE90(s32 a, s32 b);
extern s32 D_801307FC;

void func_801068A4(StgRec *arg0) {
    *(u32 *)((u8 *)arg0 + 0xA4) = PS1_A(&D_801307FC);
    ((u8 *)arg0)[0xB] = 0;
    ((u8 *)arg0)[0xA] = 0;
    *(u32 *)((u8 *)arg0 + 0xC) = 0;
    ((u8 *)arg0)[0x7] = 0;
    ((u8 *)arg0)[0xA] = 0;
    func_8002EE90(0x56, 5);
    func_8001DCD0(0x246U);
}

void func_801068F4(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80106934);

extern s32 D_801309B4;
extern StgEnt8 D_801309BC[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void func_8001E4C4(void *, void *);
void func_80107DB4(void);

void func_80106B28(void) {
    func_8001E4C4(&D_801309B4, &D_801309BC[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (func_8001DA58(1) != 0) {
            func_8001E4C4(&D_801309B4, &D_801309BC[13]);
        } else if (func_8001DA58(2) != 0) {
            func_8001E4C4(&D_801309B4, &D_801309BC[12]);
        }
    }
    if ((u32)((u8)D_800C1B62[0] - 9) < 2 && D_800C1B61[0] == 0) {
        func_80107DB4();
    }
    D_800989FC = 0;
}

extern u32 D_80130970[], D_80130930[];
extern TitleCtl D_800989F8;

/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void func_80106C08(void) {
    if (func_8001DA58(0x1FF) == 0) {
        if (D_800C1B62[0] != 0xB) {
            PS1_FN(TitleFn, D_80130970[D_800C1B61[0]])(&D_800989F8);
        } else {
            func_8001DA8C(0x1FF);
        }
    }
    if (func_8001DA58(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_80130930[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80106CCC);

extern s8 D_800C4C4C;
extern s32 D_80130A2C, D_80130A34;
extern s16 D_80130A3C[];
void func_80107CEC(void);
u8 *func_80031418(void);

/* A title controller handler, a state machine on c->state: 0 starts the scene (flag 0x59 set: straight to 5, flag 9 set: to 3), 1 and 2 wait for the
 * flags 0x611 and 0x620, 3 applies a flag row, 4 waits for 0x660, 5 ends it (state 0xFF). The original has no jump table (cc1 makes
 * one for a six-way switch), only the balanced compare tree 3, 1, <2, 0, 5, <5, so the dispatch is written out with gotos. */
void func_80106E38(TitleCtl *c) {
    s32 st = c->state;
    if (st == 3) {
        goto s3;
    }
    if (st < 4) {
        if (st == 1) {
            goto s1;
        }
        if (st < 2) {
            if (st == 0) {
                goto s0;
            }
            return;
        }
        goto s2;
    }
    if (st == 5) {
        goto s5;
    }
    if (st < 5) {
        goto s4;
    }
    return;
s0:
    func_8003AC9C(func_80048C60(D_80130A3C), 0xB0E00);
    if (func_8001DA58(0x59) != 0) {
        c->state = 5;
    } else if (func_8001DA58(9) != 0) {
        c->state = 3;
    } else {
        func_8001DDE4(0xE);
        func_8001E4C4(&D_801309B4, &D_80130A2C);
        D_800C4C4C = 1;
        func_80107CEC();
        c->state++;
    }
    return;
s1:
    if (func_8001DA58(0x611) != 0) {
        func_8001DDE4(0xE);
        D_800C4C4C = 2;
        c->state++;
    }
    return;
s2:
    if (func_8001DA58(0x620) != 0) {
        func_8001DA8C(0x621);
        func_8001DDE4(6);
        c->state++;
    }
    return;
s3:
    func_8001E4C4(&D_801309B4, &D_80130A2C);
    c->state++;
    return;
s4:
    if (func_8001DA58(0x660) != 0) {
        func_8001DA8C(0x59);
        func_8001DDE4(7);
        c->state++;
    }
    return;
s5:
    func_80105C18(6);
    func_8001E4C4(&D_801309B4, &D_80130A34);
    c->state = 0xFF;
}

void func_80107010(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(7);
        arg0->f04 = 0xFF;
    }
}

s32 func_80048E18();
void func_80105E2C();
s32 func_80107D68(void);
extern s32 D_80130984;

void func_80107054(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(8);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(3);
            }
        }
        arg0->f04 = 0xFFU;
    }
}

void func_801070D0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80105C18(7);
        func_80105C18(0x18);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010711C);

void func_80107198(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0xb);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801071DC);

void func_80107258(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0xb);
        arg0->f04 = 0xFF;
    }
}

void func_8010729C(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801072A4);

void func_80107320(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0xc);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80107364);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801073E0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010742C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801074A8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801074F4);

void func_80107570(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0xe);
        arg0->f04 = 0xFF;
    }
}

void func_801075B4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0xF);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        if ((func_8001DA58(0x209U) != 0) && (func_8001DA58(0x211U) == 0)) {
            func_80105E2C(5);
            func_80105E2C(6);
        }
        arg0->f04 = 0xFF;
    }
}

void func_80107660(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0x10);
        arg0->f04 = 0xFF;
    }
}

void func_801076A4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0x1A);
        arg0->f04 = 0xFF;
    }
}

void func_801076E8(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0x11);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        if ((func_8001DA58(0x209U) != 0) && (func_8001DA58(0x211U) == 0)) {
            func_80105E2C(5);
            func_80105E2C(6);
        }
        arg0->f04 = 0xFF;
    }
}

void func_80107794(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0x12);
        arg0->f04 = 0xFF;
    }
}

void func_801077D8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0x1A);
        arg0->f04 = 0xFF;
    }
}

void func_8010781C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0x13);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        if ((func_8001DA58(0x209U) != 0) && (func_8001DA58(0x211U) == 0)) {
            func_80105E2C(5);
            func_80105E2C(6);
        }
        arg0->f04 = 0xFF;
    }
}

void func_801078C8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0x14);
        arg0->f04 = 0xFF;
    }
}

void func_8010790C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_80105C18(0x1b);
        arg0->f04 = 0xFF;
    }
}

void func_80107950(TitleCtl *h) {
    u8 *arg0 = (u8 *)h;
    s32 var_a0;

    if (arg0[4] == 0) {
        func_80105C18(0x15);
        if (func_8001DA58(0x234) != 0) {
            func_80105E2C(5);
            var_a0 = 7;
        } else {
            func_80105E2C(4);
            var_a0 = 6;
        }
        func_80105E2C(var_a0);
        func_8001DA8C(0x6FU);
        arg0[4] = 0xFFU;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801079D0);

/* A title controller handler: back to state 0 and the scene flag 0x1FF set. */
s32 func_80107CC8(TitleCtl *c) {
    c->state = 0;
    func_8001DA8C(0x1FF);
    return 0;
}

/* Creates two objects of the pool func_80031418 hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
void func_80107CEC(void) {
    s8 i = 0;
    u8 *o;

    do {
        o = func_80031418();
        if (o != 0) {
            o[0] = 1;
            o[2] = 0x32;
            o[4] = 0;
            o[3] = 0;
            o[0xC] = i;
        }
        i++;
    } while (i < 2);
}

u8 *func_80031734(void);

s32 func_80107D68(void) {
    u8 *temp_v0;

    if (func_8001DA58(0x200) != 0) {
        temp_v0 = func_80031734();
        if (temp_v0 != NULL) {
            temp_v0[0] = 1;
            temp_v0[2] = 0x32;
        }
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80107DB4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80107E08);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80107FF0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80108324);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80108590);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801085CC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80108888);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801088F4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80108A54);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80108BA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80108DFC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109028);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801090AC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109198);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109288);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109510);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801095E0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010984C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109AE4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109D44);

void func_80109E70(StgRec *arg0) {
    arg0->f00 &= 0xFD;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109E84);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80109F84);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010A21C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010A508);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010A608);

extern u32 D_80130AAC[];

void func_8010A814(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80130AAC[arg0->f08])(arg0);
    *(u32 *)&arg0->f35C = 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010A860);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010A9EC);

void func_8010AC70(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010AC90);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010ACFC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010AECC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010B0C4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010B438);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010B5BC);

extern u32 D_80130AF0[];
void func_8010B814(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80130AF0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010B8B0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010B9E4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BAD0);

extern u32 D_80130AFC[];

void func_8010BBC0(StgRec *arg0) {
    PS1_FN(StgFn, D_80130AFC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BBFC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BD0C);

void func_8010BE44(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BE64);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BF3C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BFA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BFF8);

extern u32 D_80130B3C[];

void func_8010C1A8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80130B3C[arg0->f08])(arg0);
    *(u32 *)&arg0->f35C = 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C1F4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C37C);

void func_8010C644(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C664);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C6D0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C8A0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010CA98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010CE38);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010CFC4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010D1A8);

extern u32 D_801310E8[];

void func_8010D400(StgRec *arg0) {
    PS1_FN(StgFn, D_801310E8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010D43C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010D5FC);

void func_8010D7B8(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80131118[];

void func_8010D7D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80131118[arg0->state])(arg0);
}

extern u8 D_80131128[][16];
s32 func_8010FCC8(s32);
void func_8010D814(StgRec *arg0) {
    u8 *row = D_80131128[arg0->f0E & 3];

    arg0->fAC = func_8010FCC8(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010FC28(s32);

void func_8010D884(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010FC28(arg0->f02);
        arg0->state++;
    }
}

void func_8010D8F8(StgRec *arg0) {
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

void func_8010D960(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80131168[];

void func_8010D97C(StgRec *arg0) {
    PS1_FN(StgFn, D_80131168[arg0->state])(arg0);
}

s16 func_8010FD18(StgRec *, s32);

void func_8010D9B8(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010FD18(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_801311D4[][16];
extern u8 D_80131194[];
s32 func_8010FCD8(u8);
extern u8 D_801311F4[];
void func_8010DA10(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_801311D4[0];
    u8 *idx = D_80131194 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010FCD8(arg0->f02);
        arg0->f44 = func_8010FD18(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010FCC8(arg0->f02);
        row = D_801311D4[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010FCD8(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_801311F4;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
u8 func_8010FD68(StgRec *, s32, s32);
void func_8010DB74(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_8010FD68(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010FCC8(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_8010DC58(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_8010DC80(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_8010DCFC(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010FCC8(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010FC28(s32);

void func_8010DD78(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010FC28(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010FCD8(u8);
void func_8010DDDC(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010FCC8(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010FCD8(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_8010DEC4(StgRec *arg0) {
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

u8 func_8010FD68(StgRec *, s32, s32);
s32 func_8010FCD8(u8);
void func_8010DF80(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010FD68(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010FCD8(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010FCD8(u8);

void func_8010E024(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010FCD8(arg0->f02);
    }
}

extern u32 D_80131204[];

void func_8010E068(StgRec *arg0) {
    PS1_FN(StgFn, D_80131204[arg0->state])(arg0);
}

void func_8010E0A4(StgRec *arg0) {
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

extern u8 D_80131230[][16];
extern u8 D_80131220[];
void func_8010E0D8(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80131230[0];
    u8 sel = D_80131220[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_8010FD18(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_8010FD18(arg0, 1);
            arg0->fAC = func_8010FCD8(arg0->f02);
        }
        row = D_80131230[0];
        break;
    case 1:
        arg0->fAC = func_8010FCC8(arg0->f02);
        row = D_80131230[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010FCD8(arg0->f02);
        row = D_80131230[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010E244);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010E418);

void func_8010E548(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010E570(StgRec *arg0) {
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

u8 func_8010FD68(StgRec *, s32, s32);
void func_8010E618(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010FD68(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010FCD8(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80131260[];

void func_8010E6A4(StgRec *arg0) {
    PS1_FN(StgFn, D_80131260[arg0->state])(arg0);
}

void func_8010E6E0(StgRec *arg0) {
    arg0->f44 = func_8010FD18(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010E73C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010E964);

void func_8010EB04(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
void func_8010EB2C(StgRec *arg0) {
    if (func_8010FD68(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010FCC8(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_8010EBD4(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_8010EC38(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010FCD8(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_801312CC[];

void func_8010EC88(StgRec *arg0) {
    PS1_FN(StgFn, D_801312CC[arg0->sub.cnt])(arg0);
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
void func_80063BC8(s32, s32, s32, s32);
void func_8010ECC4(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010FCC8(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51B0[];
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_8010EDB0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010FC28(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010FCC8(arg0->f02);
    }
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern s8 D_800987B0;
void func_8010EE84(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010FCC8(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010FCC8(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010EF28);

u8 func_8010EF28(StgRec *);
void func_8010EFAC(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010EF28(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801312DC[];

void func_8010F070(StgRec *arg0) {
    PS1_FN(StgFn, D_801312DC[arg0->sub.cnt])(arg0);
}

void func_8010F0AC(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010FCC8(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010F198(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010FC28(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010FCC8(arg0->f02);
    }
}

void func_8010F26C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010EF28(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801312E8[];

void func_8010F330(StgRec *arg0) {
    PS1_FN(StgFn, D_801312E8[arg0->sub.cnt])(arg0);
}

void func_8010F36C(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_8010FD68(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010FCC8(arg0->f02);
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

void func_8010F4C0(StgRec *arg0) {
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

s32 func_8010FCC8(s32);

void func_8010F510(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010FCC8(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80131300[];

void func_8010F574(StgRec *arg0) {
    PS1_FN(StgFn, D_80131300[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010F5B0);

extern u8 D_800B51B0[];
u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_8010F710(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010F798(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010FCC8(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_8010F850(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010F8A8(StgRec *arg0) {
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

extern u32 D_80131314[];

void func_8010F97C(StgRec *arg0) {
    PS1_FN(StgFn, D_80131314[arg0->sub.cnt])(arg0);
}

void func_8010F9B8(StgRec *arg0) {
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
void func_8010FAA0(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_8010FB20(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010FCC8(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_8010FBC0(StgRec *arg0) {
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

s32 func_8010FC28(s32 arg0) {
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

s32 func_8010FCC8(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010FCD8(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8013106C[];

s16 func_8010FD18(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8013106C[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010FD68);

extern u32 D_80131320[];

void func_8010FE10(StgRec *arg0) {
    PS1_FN(StgFn, D_80131320[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010FE4C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010FF58);

void func_801100BC(u8 *arg0) {
    func_80031824(arg0);
}

void func_801100DC(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801100FC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110154);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801101C0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110214);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110344);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801103D8);

void func_8002F9C4(u8 *, u8 *);
s32 func_80048E6C(u8 *);
void func_800322A8(u8 *, s32, s32);

void func_8011049C(StgRec *arg0, s32 arg1, u8 *arg2) {
    u16 temp_v1;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *) arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *) ((u8 *) arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v1 = (*(u16 *) ((u8 *) arg0 + 0x16) + func_80048E6C((u8 *) arg0)) - 0x4C0; /* PS1-layout */
    *(u16 *) ((u8 *) arg0 + 0x16) = temp_v1;
    arg0->f20 = (u32) temp_v1 << 0x10;
    ((u32 *) arg2)[1] = 0x88000;
    *(u16 *) arg2 = 0;
    func_800322A8((u8 *) arg0, 0, 0);
    arg0->f08 = (u8) (arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110550);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011061C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011070C);

void func_80032488(void *rec);

void func_801107D8(StgRec *arg0, s32 arg1, u8 *arg2) {
    u16 temp_v0;
    s32 temp_v1;

    temp_v1 = *(s16 *)(arg2 + 6);
    *(u16 *)((u8 *)arg0 + 0x16) = (u16) (*(u16 *)((u8 *)arg0 + 0x16) - temp_v1);
    arg0->f20 = (s32) (arg0->f20 - *(s32 *)(arg2 + 4));
    temp_v0 = *(u16 *)arg2 + 1;
    *(u16 *)arg2 = temp_v0;
    if ((s16) temp_v0 == 5) {
        *(u16 *)arg2 = 0U;
        *(s32 *)(arg2 + 4) = (s32) (*(s32 *)(arg2 + 4) + 0x8000);
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110850);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110970);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110A00);

void func_80110B78(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110B98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110C64);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110D38);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111178);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801112E0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111368);

void func_80111430(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80111450(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111478);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801115A8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011161C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011168C);

extern u32 D_8013136C[];
void func_801116F0(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8013136C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011178C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111820);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111898);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111CEC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80111F80);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011214C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80112230);

void func_80112264(void *arg0) {
    func_80112284(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80112284);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80112444);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801126CC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80112B58);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80113100);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801132AC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801134E0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011366C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801137AC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801139EC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80113E6C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801143D8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801144D4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801145D0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011466C);

extern u32 D_80131424[];

void func_801146EC(StgRec *arg0) {
    u8 idx;

    idx = arg0->f03;
    arg0->state = idx;
    PS1_FN(StgFn, D_80131424[idx])(arg0);
}

extern u32 D_80131430[];

void func_8011472C(StgRec *arg0) {
    u8 idx;

    idx = arg0->f03;
    arg0->state = idx;
    PS1_FN(StgFn, D_80131430[idx])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011476C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011493C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114AE0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114B8C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114CA0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114DB8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114FF4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801151E8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115430);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801157E4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115B98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115CA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115DD8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115E98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801160F8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116254);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116380);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116528);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116578);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116668);

void func_80116768(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_801168C0(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801167C0);

void func_801168A0(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801168C0);

void func_8011699C(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

extern u32 D_801317FC[];

void func_801169F0(StgRec *arg0) {
    PS1_FN(StgFn, D_801317FC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116A2C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116B70);

void func_80116CD0(u8 *arg0) {
    func_80031824(arg0);
}

void func_80116CF0(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116D10);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116DA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116E8C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116F7C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117130);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801171D0);

s32 func_80117300(void) {
    s32 var_v1;

    if (func_8001DA58(0x679) == 0) {
        if (func_8001DA58(0x546) != 0) {
            var_v1 = 0x48;
        } else {
            var_v1 = 0x46;
        }
    } else {
        var_v1 = 0x4A;
    }
    return var_v1;
}

extern u32 D_80131830[];

void func_80117344(StgRec *arg0) {
    PS1_FN(StgFn, D_80131830[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117380);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117490);

void func_801175C8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801175E8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117608);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801176C0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011777C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801178EC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801179D4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117AD8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117CFC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117DFC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80117FC4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118090);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011822C);

void func_801183FC(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f0F + 1;
    arg0->f0F = temp_v0;
    if ((s8) temp_v0 == 8) {
        func_80053A08(0, 4);
        arg0->f0C = 0;
        arg0->f0E = 0;
        arg0->f0F = 0U;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118460);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118640);

extern u8 D_800B526D;
extern u8 D_800C4C48[];
extern u8 D_800C4C49;
extern s32 D_80131894[];

void func_80118684(StgRec *arg0) {
    if (func_8003A13C() == 0) {
        D_800B526D &= 0xDF;
        arg0->f08 = 1;
        arg0->f0E = (u8) D_80131894[arg0->f0D * 2];
        D_800C4C49 = 0;
        D_800C4C48[0] = 0;
    }
}

void func_80032488(void *rec);
extern u32 D_801318D8[];

void func_801186FC(StgRec *arg0) {
    func_80032488(arg0);
    PS1_FN(StgFn, D_801318D8[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118748);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801187DC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801188C0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118BD0);

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);

void func_80118D1C(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        return;
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118D74);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118DE0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118FF8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119188);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801193C8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011948C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011953C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119718);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011986C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119A90);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119BE0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119D90);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119E3C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119EE8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A094);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A194);

void func_8011A7C8(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A7E8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A87C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A988);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A9EC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011ADB4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011AFA0);

void func_8011B094(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011B0B4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011B3CC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011B3FC);

void func_8011B52C(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011B534);

void func_8011B8F0(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011B8F8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011BCF4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011BF0C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011C09C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011C198);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011C5D8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011C720);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011C9B0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011CC64);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011CE1C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011CF8C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011D044);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011D0E8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011D1E0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011D580);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011D6F8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011D830);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011DA0C);

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_80131A5C[];

void func_8011DDF8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80131A5C[arg0->f08])(arg0);
    if ((arg0->f00 & 2) && (*(s32 *)((u8 *)arg0 + 0x524) != 0)) {
        func_8002C8CC((u8 *)arg0, 0x20, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011DE74);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011DFD4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011E334);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011E490);

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

void func_8011E704(StgRec *arg0) {
    if (*(s8 *)&arg0->f0F == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        *(s8 *)&arg0->f0F = *(s8 *)&arg0->f0F + 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011E750);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011E92C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011EB14);

void func_8011F5A0(StgRec *arg0);
extern u32 D_80131B1C[];

void func_8011EBAC(StgRec *arg0) {
    PS1_FN(StgFn, D_80131B1C[arg0->f09])(arg0);
    func_8011F5A0(arg0);
}

void func_8011EBFC(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011EC1C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011EFF8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011F5A0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011F660);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011F720);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011F988);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FA7C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FBA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FC88);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FD90);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FEC8);

void func_801200DC();
extern u8 D_80131BBC[];

void func_80120050(StgRec *arg0, void *arg1) {
    if (arg0->f09 == 0) {
        func_801200DC(arg1, 3);
        func_800322A8((u8 *)arg0, D_80131BBC[arg0->f08], 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        return;
    }
    if (arg0->fA7 == -1) {
        func_8003187C((u8 *)arg0);
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801200DC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120120);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120268);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120348);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120434);

extern u32 D_80131CDC[];
void func_801204C4(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80131CDC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120560);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120724);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012098C);

void func_801209F8(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_80120A38(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80132124[];

void func_80120A68(StgRec *arg0) {
    PS1_FN(StgFn, D_80132124[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120AA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120D34);

void func_80120E74(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80120E94(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120E9C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120ED4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120F50);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012114C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80121314);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801214A0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80121770);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801218A4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80121A48);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80121B70);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80121D68);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80121FDC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801220E8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012237C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801224C8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122764);

void func_80122858(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801228B0(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801228EC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122A9C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122BA4);

void func_80122C34(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122C54);

void func_80122E60(StgRec *arg0) {
    arg0->f00 &= 0xFD;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122E74);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122E88);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80122FE4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123094);

extern u32 D_801321B4[];

void func_801230E8(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801321B4[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123124);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012326C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123384);

void func_8012354C(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012356C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801236A0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123718);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123878);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123A20);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123E2C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123F4C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80123FB8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124060);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801241A8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124260);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801243B8);

void func_80124474(u8 *arg0) {
    func_800318D8(arg0);
}

s32 func_80124494(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_801244B8(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801244DC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801245DC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012478C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124A90);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124B7C);

void func_80124C8C(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124CAC);

void func_80124E28(u8 *arg0, s16 arg1) {
    VECTOR sc;

    RotMatrixYXZ((SVECTOR *)(arg0 + 0x54), (MATRIX *)(arg0 + 0x8C)); /* PS1-layout */
    sc.vx = arg1;
    sc.vy = arg1;
    sc.vz = arg1;
    ScaleMatrix((MATRIX *)(arg0 + 0x8C), &sc); /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124E88);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124F9C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125124);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801251FC);

extern u32 D_801322A0[];

void func_80125354(StgRec *arg0) {
    PS1_FN(StgFn, D_801322A0[arg0->f09])(arg0);
}

void func_80125390(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_801322A8[];

void func_801253B0(StgRec *arg0) {
    PS1_FN(StgFn, D_801322A8[arg0->f08])(arg0);
}

void func_801253EC(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125400);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012551C);

extern u32 D_801322B8[];

void func_80125600(StgRec *arg0) {
    PS1_FN(StgFn, D_801322B8[arg0->f08])(arg0);
}

extern u32 D_801322C4[];

/* ObjCallR handler: the result is not set (main drops it). */
s32 func_8012563C(ObjHdr *h) {
    PS1_FN(StgFn, D_801322C4[((StgRec *)h)->f0C])((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125678);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125724);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125880);

void func_80125C54(u8 *arg0) {
    func_80052528(PS1_A(arg0));
    func_800318D8(arg0);
}

void func_80125C84(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125C8C);

void func_80125D5C(StgRec *arg0) {
    arg0->f09 = 1;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125D68);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125E58);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125F34);

extern u32 D_801323CC[];

void func_80125FBC(StgRec *arg0) {
    PS1_FN(StgFn, D_801323CC[arg0->f0B])(arg0);
}

extern u32 D_801323E4[];

void func_80125FF8(StgRec *arg0) {
    PS1_FN(StgFn, D_801323E4[arg0->f0C])(arg0);
}

void func_80126034(StgRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012603C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801260D0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126160);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126440);

u32 func_8003A13C(void);
void func_80042314(u8 *arg0);

void func_8012649C(StgRec *arg0) {
    u8 *temp_s1 = D_800B51B0;

    if (func_8003A13C() == 0) {
        func_80042314(temp_s1);
        *temp_s1 |= 2;
        arg0->f08 = 3;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126508);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012656C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801266F0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801267B0);

void func_80051BAC(u8 *rec);
extern u32 D_80132400[];

/* ObjCallR handler: the result is not set (main drops it). */
s32 func_80126940(ObjHdr *h) {
    PS1_FN(StgFn, D_80132400[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)(StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126990);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126D98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126F10);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127054);

extern u32 D_80132408[];

void func_80127154(StgRec *arg0) {
    PS1_FN(StgFn, D_80132408[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127190);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127224);

void func_801272A0(void) {}

void func_801272A8(void) {}

extern u32 D_80137618[];

void func_801272B0(StgRec *arg0) {
    PS1_FN(StgFn, D_80137618[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801272EC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801275A4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127610);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127738);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801277A4);

void func_801278C8(void) {}

void func_801278D0(void) {}

extern u32 D_80137644[];

void func_801278D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80137644[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127914);

void func_80051B68(StgRec *, s32, s32, s32);

void func_801279A8(StgRec *arg0) {
    func_80051B68(arg0, 7, 0, 0);
}

extern u32 D_8013764C[];

void func_801279D0(StgRec *arg0) {
    PS1_FN(StgFn, D_8013764C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127A0C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127AD0);

void func_80127C28(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127C48);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127D08);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127E64);

extern u32 D_80137664[];

void func_80127F1C(StgRec *arg0) {
    PS1_FN(StgFn, D_80137664[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127F58);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801280A8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801283B0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80128930);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012897C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801289E4);

void func_80128A90(u8 arg0, u8 arg1) {
    s32 t;
    if (Game_stage == 0x105) {
        t = arg0 * 4 + 0x681;
        func_8001DA8C(t + arg1);
    }
}

extern u32 D_80137690[];

void func_80128AD0(StgRec *arg0) {
    PS1_FN(StgFn, D_80137690[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80128B0C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80128BBC);

void func_80128C8C(StgRec *arg0) {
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

extern u32 D_801376A8[];

void func_80128D08(StgRec *arg0) {
    PS1_FN(StgFn, D_801376A8[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80128D44);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80128DE8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80128FC8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012916C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129244);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801292D0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801294C8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129550);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129618);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801296D8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012977C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801297BC);

void func_801299A8(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129A24);

extern u32 D_80137744[];

void func_80129A90(StgRec *arg0) {
    PS1_FN(StgFn, D_80137744[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129ACC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129CE4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129D1C);

void func_80129DCC(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129DD4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80129E84);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012A16C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012A3A8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012A5E0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012A778);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012A83C);

extern u32 D_80137754[];

void func_8012A920(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80137754[arg0->f08])(arg0);
    *(u32 *)&arg0->f48 = 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012A96C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012AA30);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012AB24);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012AFA0);

extern u32 D_801378A0[];

void func_8012B078(StgRec *arg0) {
    PS1_FN(StgFn, D_801378A0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B0B4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B15C);

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_8012B298(StgRec *arg0) {
    if (D_800B5334 == PS1_A(arg0)) {
        arg0->f09 = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
    func_800341BC((u8 *)arg0 + 0x38, 0x28, 0, 0x8000, (s32) *((u8 *)arg0 + 1), (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
    *(s32 *)((u8 *)arg0 + 0x48) = 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B314);

void func_8012B44C(StgRec *arg0) {
    VECTOR sc;

    sc.vz = 0x200;
    sc.vy = 0x200;
    sc.vx = 0x200;
    sc.pad = 0;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18), &sc); /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B484);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B544);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B680);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B788);

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);

void func_8012B8FC(StgRec *arg0) {
    func_8001A008(0x1D, 1, 0);
    arg0->f09 = 0;
    ((u8 *)arg0)[0x0A] = 0;
    arg0->f0B = 0;
    arg0->f0E = arg0->f0F + 1;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012B948);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012BA14);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012BB3C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012BBF8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012BD2C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012BF74);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C1F4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C29C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C344);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C4F4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C6A0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C830);

extern u32 D_80137A80[];

void func_8012C9B0(StgRec *arg0) {
    PS1_FN(StgFn, D_80137A80[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012C9EC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012CA40);

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern u8 D_800B51DC[];
extern u32 D_80137AA4[];

void func_8012CBA8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80137AA4[arg0->f08])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0x14) = *(Bytes8 *)D_800B51DC;
}

extern u32 D_80137AB0[];
extern u32 D_80137AC0[];

void func_8012CC18(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, D_80137AB0[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, D_80137AC0[((StgRec *)h)->f03])((StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012CC84);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012CD7C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012CEB8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012CFDC);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D11C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D244);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D2F4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D420);

extern u32 D_80137D98[];

void func_8012D4DC(StgRec *arg0) {
    PS1_FN(StgFn, D_80137D98[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D518);

s32 func_8012D810(void);
void func_800319F4(u8 *);
void func_8012D61C(StgRec *);
void func_8012D5B4(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8012D810()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_8012D61C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D61C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012D810);
