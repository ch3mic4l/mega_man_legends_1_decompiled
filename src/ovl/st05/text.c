/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"

#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "actorhelpers.h"
#include "objhdr.h"
#include "plwork.h"

extern u16 Game_stage;

void func_80052528(s32 arg0);

void func_80105C18(s32);

s32 func_8003648C(void *, u8 *);

void func_8001EC0C(void);
void func_8001F070(void);

void func_801168C0(StgRec *);
void func_801267B0(StgRec *, s32);

s16 func_8010FD18(StgRec *, s32);

void func_80053A30(void);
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
void func_8005DC10(s32);
void func_80106B28(void);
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
    func_800371A0((u8 *)&D_8012E2D0[D_8012E438[D_800C1B61[0]] * 2], (u8 *)&D_8012E208[D_800C1B61[0] * 10]);
    func_8005DC10(0);
    func_80106B28();
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801008F4);
#endif

void func_80100B5C(StgHdlRec *arg0) {
    if (((StgRec *)arg0)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)arg0)->f28)->f08 = 5;
        PS1_P(StgRec, ((StgRec *)arg0)->f28)->f09 = 0;
    }
    if (((StgRec *)arg0)->f10 == 0x3C) {
        PS1_P(StgRec, ((StgRec *)arg0)->f28)->f08 = 9;
        PS1_P(StgRec, ((StgRec *)arg0)->f28)->f09 = 0;
    }
    if (((StgRec *)arg0)->f10 == 0x5A) {
        PS1_P(StgRec, ((StgRec *)arg0)->f28)->f08 = 6;
        PS1_P(StgRec, ((StgRec *)arg0)->f28)->f09 = 0;
    }
}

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

void func_8003187C(u8 *rec);

void func_801011A0(StgHdlRec *h) {
    StgRec *temp_a1;
    u8 *temp_a0;

    temp_a1 = (StgRec *)h;
    if (temp_a1->f10 == 0) {
        *(u8 *)((u8 *)PS1_P(u8, D_80137DA0) + 0x448) = 0x81; /* PS1-layout: byte at +0x448 of the stage record */
        func_80053A08(0, 5);
        temp_a0 = PS1_P(u8, temp_a1->f24);
        if (*temp_a0 & 1) {
            func_8003187C(temp_a0);
            temp_a1->state = (u8) (temp_a1->state | 0x10);
        }
    }
}

void func_80101220(void) {}

void func_80101228(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        func_80053A08(0, 0xE);
        PS1_P(StgRec, arg0->f28)->f08 = 8;
        PS1_P(StgRec, arg0->f28)->f0F = 0;
    }
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern s8 D_8012E45C;
extern s8 D_8012E45D;

void func_8010127C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8002D320(PS1_P(StgRec, ((StgRec *)h)->f24)->f88, 0x10000F, func_8002D404((u32)(s32)D_8012E45C, 0x33, 0x37, 5));
        func_8002D320(PS1_P(StgRec, ((StgRec *)h)->f24)->f88, 0x120011, func_8002D404((u32)(s32)D_8012E45D, 0x33, 0x37, 5));
        func_80053A08(0, 8);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0F = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 4;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101330);

void func_801013E0(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101420);

void func_801016E8(void) {}

u8 *func_80031418(void);
u8 *func_80031498(void);
void func_80030150(s32 *, s16 *);

void func_801016F0(void) {
    StgRec *temp_v0;
    StgRec *temp_v0_2;

    temp_v0 = (StgRec *)func_80031498();
    if (temp_v0 != NULL) {
        temp_v0->f00 = 1;
        temp_v0->f02 = 9;
        temp_v0->f04 = 5;
        temp_v0->f1C = 0x072C0000;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f03 = 0;
        temp_v0->f0C = 0;
        temp_v0->f0D = 0;
        temp_v0->f0E = 0;
        temp_v0->f0F = 0;
        temp_v0->f24 = 0x145F0000;
        func_80030150((s32 *)((u8 *)temp_v0 + 0x1C) /* PS1-layout */, (s16 *)&temp_v0->pos);
    }
    temp_v0_2 = (StgRec *)func_80031418();
    if (temp_v0_2 != NULL) {
        temp_v0_2->f00 = 1;
        temp_v0_2->f02 = 0x2A;
        temp_v0_2->f1C = 0x07EC0000;
        temp_v0_2->f20 = 0xFFFF0000;
        temp_v0_2->f04 = 0;
        temp_v0_2->f03 = 0;
        temp_v0_2->f0C = 0;
        temp_v0_2->f0D = 0;
        temp_v0_2->f0E = 0;
        temp_v0_2->f0F = 0;
        temp_v0_2->f24 = 0x145F0000;
        func_80030150((s32 *)((u8 *)temp_v0_2 + 0x1C) /* PS1-layout */, (s16 *)&temp_v0_2->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801017C4);

extern u8 D_800A395A;
extern u8 D_800A395B;
extern u8 D_8012E7FC[0x78];
extern s32 D_8012E874[0x1D];
extern s32 D_8012EE28[4];
extern s8 D_80137DF8;
extern s8 D_80137DBC;
extern u32 D_800BC7F0;
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *arg0);

void func_801019DC(StgRec *arg0) {
    arg0->f0B = D_800A395A;
    arg0->state = D_800A395B;
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8012E874);
    func_8001EAE8(D_8012E7FC);
    ((StgHdlRec *)arg0)->fA4 = PS1_A(D_8012EE28);
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)&arg0->f0C = 0; /* PS1-layout */
    D_80137DF8 = 0;
    D_80137DBC = 0;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101A70);

void func_80101BE4(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80101C24);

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

extern s8 D_80137DC4;
extern s8 D_80137DC5;
extern s8 D_80137DC6;
extern s8 D_80137DD4;
extern s8 D_80137DD5;
extern s8 D_80137DD6;

void func_80102008(StgHdlRec *h) {
    u32 s1 = ((StgRec *)h)->f34;
    u32 s2 = *(u32 *)&((StgRec *)h)->f38; /* PS1-layout */
    u32 s0 = *(u32 *)&((StgRec *)h)->f38.z; /* PS1-layout */

    if (((StgRec *)h)->f10 == 0) {
        func_801028D0(1);
        *(u16 *)&PS1_P(StgRec, s1)->state = 2; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, s2)->state = 2; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, s0)->state = 2; /* PS1-layout */
        D_80137DBC = 1;
        D_80137DC4 = 0x40;
        D_80137DC5 = 0x40;
        D_80137DC6 = 0x10;
        D_80137DD4 = 0x48;
        D_80137DD5 = 0x48;
        D_80137DD6 = 0x12;
    }
}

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

extern u16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F0;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;
extern s8 D_80137DD5;
extern s8 D_80137DD6;

void func_801021F4(StgHdlRec *arg0) {
    s32 temp_v0;
    u8 *temp_a2;
    StgRec *temp_v1_3;
    s8 temp_a0;
    s8 temp_v0_2;
    s8 temp_v1;

    temp_a2 = D_800B51B0;
    temp_v1_3 = PS1_P(StgRec, ((StgRec *)arg0)->f24);
    temp_v0 = ((StgRec *)arg0)->f10;
    if (temp_v0 == 0) {
        temp_v1_3->f09 = 0;
        D_800B55E8 = 0x400;
        D_800B55EA = -1;
        D_800B55EC = 0x1F00;
        D_800B55D8 = 0x04000000;
        D_800B55DC = -0x10000;
        D_800B55E0 = 0x1F000000;
        D_800B55F2 = 0xC00;
        D_800B55F8 = 0x80;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_80137DBC = 1;
        D_80137DD4 = 8;
        D_80137DC4 = 8;
        D_80137DD5 = 8;
        D_80137DC5 = 8;
        D_80137DD6 = 8;
        D_80137DC6 = 8;
        *temp_a2 |= 2;
    } else if (temp_v0 < 0x1A) {
        temp_v0_2 = (u8) D_80137DD4 + 3;
        temp_v1 = (u8) D_80137DD5 + 3;
        temp_a0 = (u8) D_80137DD6 + 3;
        D_80137DD4 = temp_v0_2;
        D_80137DC4 = temp_v0_2;
        D_80137DD5 = temp_v1;
        D_80137DC5 = temp_v1;
        D_80137DD6 = temp_a0;
        D_80137DC6 = temp_a0;
    }
    if (((StgRec *)arg0)->f10 < 0x41) {
        D_800B5318 = 0;
        D_800B5319 = 0;
        return;
    }
    D_800B5318 = 0xC;
    D_800B5319 = 0xC;
}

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

extern s8 D_800B5224[];
extern s16 D_80137DA8;

void func_801023AC(StgHdlRec *h) {
    s32 temp_v0_2;
    u8 temp_v0;
    StgRec *temp_v1;
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
    if (((StgRec *)h)->f10 == 0) {
        temp_v1->f09 = 6;
        temp_v1->state = 0;
        D_800B55F2 = 0x800;
        ((StgRec *)h)->f07 = 0;
    }
    if (((StgRec *)h)->f07 == 0) {
        if (temp_v1->pos.y == -1) {
            ((StgRec *)h)->f07 = 1;
            D_80137DA8 = -0x160;
            D_800B55F8 = 0x22;
            D_800B5224[0] = 1;
            D_80137DF8 = 1;
            ((StgRec *)h)->f06 = 4;
        }
    } else {
        temp_v0 = ((StgRec *)h)->f06;
        if (temp_v0 != 0) {
            ((StgRec *)h)->f06 = temp_v0 - 1;
        } else {
            D_80137DF8 = 0;
        }
        temp_v0_2 = pl->savedFix.y + (s32)((u32)D_80137DA8 << 0xC);
        pl->savedFix.y = temp_v0_2;
        pl->savedPos.y = (s16)(temp_v0_2 >> 0x10);
        D_80137DA8 += 0x30;
        pl->savedPos.z -= 0x14;
    }
}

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

void func_800176DC(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 D_80137DC0[];
extern u8 D_80137DE0[];

void func_80102944(void) {
    u8 *s0;
    u8 *s1;
    P_TAG *ot;

    s0 = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(s0 + 0x50);
    func_800176DC(D_80137DC0 + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0)) * 0x10, s0, 4);
    s1 = s0 + 0x28;
    func_800176DC(D_80137DE0 + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0)) * 0xC, s1, 3);
    SetDrawMode(s1, 0, 0, GetTPage(2, 2, 0, 0) & 0xFFFF, 0);
    ot = (P_TAG *)(PS1_P(u8, D_80098934[0]) + 0x74); /* PS1-layout */
    addPrim(ot, s0);
    addPrim(ot, s1);
}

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

void func_80031988(u8 *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_800A3B40[];
extern u8 D_8012EF28[0x14];

void func_80103660(StgHdlRec *arg0) {
    u8 *var_s0;
    s32 var_s1;

    var_s1 = 0;
    if (((StgRec *)arg0)->f10 == 0) {
        var_s0 = D_800A3B40;
        do {
            func_80031988(var_s0);
            var_s1 += 1;
            var_s0 += 0x48;
        } while (var_s1 < 0x40);
        func_8001EAE8(D_8012EF28);
    }
}

u8 *func_8001EAE8(u8 *arg0);
extern u8 D_8012EF3C[];

void func_801036C8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80103744();
    }
    if (((StgRec *)h)->f07 == 1) {
        func_8001EAE8(D_8012EF3C);
        ((StgRec *)h)->f07 = ((StgRec *)h)->f07 + 1;
    }
}

void func_80103734(void) {}

void func_8010373C(void) {}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103744);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103768);

typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global D_80137E02 */
    s16 idx;        /* 0x04, also the global D_80137E04 */
    u16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global D_80137E0C */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);

extern StgCursor D_80137E00;
extern u16 D_80137E02;
extern s16 D_80137E04;
extern u32 D_80137E0C;

void func_801037CC(u8 *arg0) {
    StgCursor *c = &D_80137E00;
    s16 temp_v1;
    s16 temp_v1_2;

    D_80137E02 = c->cur;
    temp_v1 = (PS1_P(s16, D_80137E0C) + D_80137E04)[1];
    if (temp_v1 != 0x3FFF) {
        if (temp_v1 == 0x7FFF) {
            D_80137E04 = 0;
        } else {
            D_80137E04 += 1;
        }
    }
    c->cur = PS1_P(u16, c->tab)[c->idx];
    c->f08 = c->f06;
    temp_v1_2 = (PS1_P(s16, c->tab2) + c->idx2)[1];
    if (temp_v1_2 != 0x3FFF) {
        if (temp_v1_2 == 0x7FFF) {
            c->idx2 = 0;
        } else {
            c->idx2 = (s16) (c->idx2 + 1);
        }
    }
    c->f06 = PS1_P(u16, c->tab2)[c->idx2];
    arg0[0x168] = (u8) c->cur;
    arg0[0x169] = (u8) c->f06;
}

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

extern u32 D_800BC7F0;
extern u8 D_800A395C;
extern s8 D_800C1B11;
extern u32 D_80130224[], D_801302AC[];
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_8001F1DC(void);
void func_8001E6C0(s32, s32, s32);
void func_8001A008(s16, s32, s32);
void func_8001F158(void);
void func_80030150(s32 *, s16 *);
s32 func_8001DE84(void);
void func_80063BA8(void);
void Cd_enqueue_2(s32, s32, s32);
void func_8001B314(void);
void func_80105D08(void);
void func_80105F2C(s32);
void func_8010602C(s32, s32);
void func_80106074(s32);
void func_80106098(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: a state handler of the title controller's table (D_8012F458); the switch on f06 has a jump table that lives in the overlay's
 * data (jtbl_801000CC), which cc1 cannot reuse, so the body cannot byte-match. Equivalence test: src/pc/functest/st05_func_80103B10.c. The
 * Continue path runs 0 (the player's record is in), 1..2 (the CD and the flag 0x60F), 3 (the callback record answers 9), 4 (a 30-frame wait),
 * 5 (the player's start vectors) and 6 (the last set-up), 7 (back to the stage); after the switch the callback record's per-frame code runs
 * in states 1..4 and, in states 2..4, a finished CD read (func_8001DE84) ends in state 5. */
void func_80103B10(TitleCtl *c) {
    switch (c->f06) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_8001F1DC();
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_801302AC);
            c->cb = PS1_A(D_80130224);
            func_80105C18(3);
            func_80106098();
            func_8010602C(0, 4);
            func_8010602C(1, 5);
            func_8010602C(2, 6);
            func_8010602C(3, 7);
            c->f06++;
        }
        break;
    case 1:
        if (D_800C1B11 == 2) {
            c->f06++;
            func_8001DA8C(0x60C);
        }
        break;
    case 2:
        if (func_8001DA58(0x60F) != 0) {
            func_8001A008(3, 0, 0);
            func_80106074(0);
            func_80106074(1);
            func_80106074(2);
            func_80106074(3);
            func_8010602C(0, 8);
            func_8001DCD0(0x60F);
            func_80105D08();
            func_80105C18(4);
            c->f06++;
            func_8001F158();
        }
        break;
    case 3:
        if (PS1_P(u8, c->cb)[1] == 9) {
            func_8001DA8C(0x607);
            c->f06++;
        }
        break;
    case 4:
        if (func_8001DA58(0x60F) != 0) {
            func_8001DCD0(0x60F);
            c->f0C = 0x1E;
            c->f06++;
        }
        break;
    case 5:
        if (--c->f0C == 0) {
            c->f06++;
            D_800A395C = 1;
            func_80105F2C(3);
            func_80105F2C(4);
            func_80105F2C(5);
            func_80105D08();
            /* PS1-layout: the player record's 0x428 (a 16.16 vector) and 0x438 (three halfwords), cleared further down */
            *(u32 *)(D_800B51B0 + 0x428) = 0x03F80000;
            *(u32 *)(D_800B51B0 + 0x42C) = 0xFFFF0000;
            *(u32 *)(D_800B51B0 + 0x430) = 0x1DA30000;
            func_80030150((s32 *)(D_800B51B0 + 0x428), (s16 *)(D_800B51B0 + 0x438));
            *(s16 *)(D_800B51B0 + 0x440) = 0;
            *(s16 *)(D_800B51B0 + 0x442) = 0x800;
            *(s16 *)(D_800B51B0 + 0x444) = 0;
            *(u8 *)(D_800B51B0 + 0x448) = 0;
            func_80106098();
        }
        break;
    case 6:
        func_80105C18(5);
        c->f06++;
        break;
    case 7:
        func_80053A08(0, 4);
        c->f00 = 0;
        func_80042314(D_800B51B0);
        func_8001DA8C(9);
        break;
    }
    if (c->f06 != 0 && c->f06 < 5) {
        if (PS1_P(u8, c->cb)[0] != 0xFF) {
            PS1_FN(TitleFn, PS1_P(u32, c->cb)[1])(c);
        }
    }
    if ((u8)(c->f06 - 2) < 3) {
        if (func_8001DE84() != 0) {
            func_8001DCD0(0x60F);
            func_80053A30();
            func_80063BA8();
            Cd_enqueue_2(0, 1, 0);
            func_8001B314();
            c->f06 = 5;
            c->f0C = 1;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80103B10);
#endif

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

s32 func_8002FE74(u32 arg0);
extern u32 D_8012F454;
extern u32 D_80138038[];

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
void func_80107DB4(void);

void func_80106B28(void) {
    func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_801309BC[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (func_8001DA58(1) != 0) {
            func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_801309BC[13]);
        } else if (func_8001DA58(2) != 0) {
            func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_801309BC[12]);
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
        func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_80130A2C);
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
    func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_80130A2C);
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
    func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_80130A34);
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

void func_801073E0(TitleCtl *arg0) {
    if (arg0->state == 0) {
        func_80105C18(0xC);
        func_80105C18(0x19);
        arg0->state = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010742C);

void func_801074A8(TitleCtl *arg0) {
    if (arg0->state == 0) {
        func_80105C18(0xE);
        func_80105C18(0x19);
        arg0->state = 0xFF;
    }
}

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

extern u8 D_800C4C4F;

void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);

void func_8010BAD0(StgRec *arg0) {
    u8 temp_v0;

    switch (arg0->f09) {
    case 0:
        func_800322A8((u8 *)arg0, 0x2A, 7);
        temp_v0 = arg0->f0C + 1;
        arg0->f0C = temp_v0;
        if ((s8)temp_v0 == 3) {
            D_800C4C4F = 3;
        }
        if ((s8)arg0->f0C != 0xF) {
            return;
        }
        goto advance_state;
    case 1:
        func_800322A8((u8 *)arg0, 0xE, 0);
advance_state:
        arg0->f09 = (u8)(arg0->f09 + 1);
        return;
    case 2:
        if (arg0->fA7 == -1) {
            func_80031824((u8 *)arg0);
        }
        func_80032488(arg0);
        return;
    }
}

extern u32 D_80130AFC[];

void func_8010BBC0(StgRec *arg0) {
    PS1_FN(StgFn, D_80130AFC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BBFC);

extern u32 D_80130B08[];
void func_800322A8(u8 *, s32, s32);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80032488(void *rec);

void func_8010BD0C(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f36A = (u16) rand();
    PS1_FN(StgFn, D_80130B08[arg0->f09])(arg0);
    if (arg0->f368 & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        arg0->f368 = (u16) (arg0->f368 & 0xFFFE);
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32) temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
}

void func_8010BE44(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BE64);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BF3C);

void func_8010BFA4(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->state;
    if (temp_v0 == 0) {
        arg0->state = temp_v0 + 1;
        arg0->fAC = 0x21;
        func_8001A050(0xDA, &((StgMove *)arg0)->pos);
        arg0->f110 = 7;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010BFF8);

extern u32 D_80130B3C[];

void func_8010C1A8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80130B3C[arg0->f08])(arg0);
    *(u32 *)&arg0->f35C = 0;
}

void func_8010C37C(u8 *);
extern u32 D_80098844;
extern u8 D_80130B60[];

void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);

void func_8010C1F4(StgRec *arg0) {
    s32 temp_v1;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)&arg0->f64 = 0;
    *(u32 *)&arg0->f44 = 0;
    *(u32 *)&arg0->f48 = 0;
    arg0->sub.flags = 0xE;
    *(u32 *)&arg0->sub.f4 = 0;
    *(u32 *)&arg0->f350 = 0;
    *(u32 *)&arg0->f35C = 0;
    *(u32 *)&arg0->f360 = 0;
    *(u16 *)((u8 *)arg0 + 0x37C) = 0; /* PS1-layout */
    func_80036478((u8 *)arg0 + 0x36C, 0, -0x60U);
    temp_v1 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0x18];
    arg0->f78 = PS1_A(D_80130B60);
    arg0->f6E = (s16) temp_v1;
    arg0->fB0 = (s16) temp_v1;
    arg0->fB2 = (s16) temp_v1;
    arg0->f10 = 0;
    switch (arg0->f03) {
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 1:
        arg0->f08 = 1;
        arg0->f09 = 2;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 2:
        arg0->f08 = 1;
        arg0->f09 = 3;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 3:
        arg0->f08 = 1;
        arg0->f09 = 5;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0x21, 0);
        break;
    }
    func_8010C37C((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C37C);

void func_8010C644(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C664);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C6D0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010C8A0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8010CA98);

void func_8010CE38(StgRec *arg0) {
    s32 temp_s0;
    s32 t;
    StgSub *s2 = &arg0->sub;
    u8 *pl = D_800B51B0;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->f44 = 0xC0;
        arg0->f66 = 0x18;
        arg0->fAC = 9;
        /* falls into the running state */
    case 1:
        t = func_80031BEC((SVECTOR *)(pl + 0x14), (SVECTOR *)&((StgMove *)arg0)->pos, arg0->f56, 0x18);
        *(u16 *)&arg0->f56 = (*(u16 *)&arg0->f56 + t) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        temp_s0 = func_8004B414((u8 *)arg0);
        t = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = (s16)t;
        arg0->f20 = (u32)t << 16;
        if ((temp_s0 & 0xF00) != 0 || ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y >= 0x11) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            *(u16 *)&arg0->f56 = (*(u16 *)&arg0->f56 + 0x800) & 0xFFF;
        }
        if ((*(u16 *)&s2->f2 & 0x1FF) == 0) {
            arg0->f09 = 1;
            *(u16 *)&arg0->state = 0;
        }
        break;
    }
    if (*((u8 *)arg0 + 0xA4) == 0 || *((u8 *)arg0 + 0xA4) == 8) {
        func_8001A050(0xD7, &((StgMove *)arg0)->pos);
    }
}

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

void func_80063BC8(s32, s32, s32, s32);
void func_8010ECC4(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010FCC8(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_8010EDB0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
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

extern s8 D_800987B0;
void func_8010EE84(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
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
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010F198(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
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

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_8010F710(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010F798(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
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
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010FAA0(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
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

extern u32 D_8013132C[];

void func_80031824(u8 *);
void func_80032304(u8 *, s32, s32);
void func_8003346C(u8 *);
void func_80051B68(u8 *, s32, s32, u32);

void func_8010FF58(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8)arg0->fAC;
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    arg0->f34 = arg0->f1C;
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24; /* PS1-layout */
    arg0->f40 = arg0->f28;
    *(StgPos *)((u8 *)arg0 + 0x5C) = *(StgPos *)((u8 *)arg0 + 0x54); /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f36A = (u16)rand();
    PS1_FN(StgFn, D_8013132C[arg0->f09])(arg0);
    if (arg0->f368 & 1) {
        func_80031824((u8 *)arg0);
        *(u16 *)&arg0->state = 0;
        arg0->f368 = (u16)(arg0->f368 & 0xFFFE);
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_80032304((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032538((u8 *)arg0);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = *(u16 *)((u8 *)arg0 + 0x372); /* PS1-layout */
    func_8003346C((u8 *)arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0U);
}

void func_801100BC(u8 *arg0) {
    func_80031824(arg0);
}

void func_801100DC(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

void func_801100FC(StgRec *arg0) {
    u8 st = arg0->state;
    s32 temp = st;

    switch (temp) {
    case 0:
        arg0->state = st + 1;
        arg0->fAC = 0x13;
        break;
    case 1:
        if (arg0->fA7 < 0) {
            arg0->f09 = 4;
            *(u16 *)&arg0->state = 0; /* PS1-layout */
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110154);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801101C0);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110214);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80110344);

extern u32 D_80131344[];
typedef void StgFnS(StgRec *, u8 *, u8 *);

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

/* A counter record: a halfword step (f00), a 16.16 accumulator (f04) and two halfwords (f08, f0A) and a halfword (f0C). */
typedef struct {
    u16 f00;
    s32 f04;
    u16 f08;
    u16 f0A;
    u16 f0C;
} StgCnt;
PS1_LAYOUT(StgCnt, 0x10);

void func_80110550(StgRec *arg0, StgRec *arg1, StgCnt *arg2) {
    s32 temp_v1;
    u16 temp_v0;

    temp_v1 = arg2->f04;
    if (temp_v1 > 0x8000) {
        arg0->pos.y = (u16)(arg0->pos.y + (temp_v1 >> 16));
        arg0->f20 = arg0->f20 + arg2->f04;
        temp_v0 = arg2->f00 + 1;
        arg2->f00 = temp_v0;
        if ((s16)temp_v0 == 0x10) {
            arg2->f00 = 0;
            arg2->f04 = arg2->f04 - 0x8000;
        }
    } else if ((arg1->f09 == 4) && (arg1->f10 >= 0x79)) {
        arg2->f08 = 0;
        arg2->f0A = 0xE;
        arg2->f0C = 0;
        arg0->f08 = arg0->f08 + 1;
    }
    func_80032488(arg0);
}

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

void func_80110970(StgRec *arg0) {
    arg0->f02 = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f02 = 0xC;
    arg0->f15C = 0x200;
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)&arg0->f64 = 0; /* PS1-layout */
    arg0->f158 = 0x02000200;
    arg0->sub.flags = 1;
    *(u32 *)&arg0->sub.f4 = 0; /* PS1-layout */
    func_800322A8((u8 *)arg0, 9, 0);
    arg0->f08 = arg0->f08 + 1;
}

void func_80110A00(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 temp_v1_3;
    u16 temp_a1;
    s32 temp_v1;

    if (arg0->f0B == 0) {
        temp_v1 = arg0->state;
        arg0->f0B = 1U;
        arg0->sub.f4 = 0;
        switch (temp_v1) {
        case 0:
            arg0->fAC = 9;
            arg0->f110 = 7;
            arg0->f44 = 0xC0;
            func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
            return;
        case 1:
            arg0->fAC = 0;
            arg0->f110 = 6;
            arg0->f44 = 0;
            return;
        case 2:
            arg0->fAC = 9;
            arg0->f110 = 7;
            return;
        }
    } else {
        temp_a1 = arg0->sub.f4 + 1;
        arg0->sub.f4 = temp_a1;
        switch (arg0->state) {
        case 0:
            func_8002FEA4((u8 *)arg0, (s32) arg0->f44, 0, 0);
            return;
        case 1:
            if (((s16) temp_a1 == 5) || ((s16) temp_a1 == 0xF)) {
                arg0->f110 = 7;
            }
            temp_v1_3 = sub->f4;
            if ((temp_v1_3 == 0xA) || (temp_v1_3 == 0x14)) {
                arg0->f110 = 6;
                return;
            }
            return;
        case 2:
            arg0->f56 = (u16) ((arg0->f56 + 0x100) & 0xFFF);
            break;
        }
    }
}

void func_80110B78(u8 *arg0) {
    func_8003187C(arg0);
}

extern u32 D_80131364[];
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);

void func_80110B98(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2.x = arg0->f1C;
    ((StgMove *)arg0)->fix2.y = arg0->f20;
    ((StgMove *)arg0)->fix2.z = arg0->f24;
    temp_a1 = arg0->f28;
    ((StgMove *)arg0)->fix2.w = temp_a1;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn2, D_80131364[arg0->f03])(arg0, PS1_P(s32, temp_a1));
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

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

void func_80112230(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    func_80031824(PS1_P(u8, *(u32 *)&arg0->f36C)); /* PS1-layout */
}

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

void func_80116254(StgRec *);
extern u32 D_801313F8[];

void func_801143D8(StgRec *arg0) {
    s16 temp_v0;
    s16 temp_v0_2;
    u16 var_v0;
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)((u8 *)arg0 + 0x308); /* PS1-layout: sub-record at +0x308, arg +0x32C */
    if (func_8003648C((u8 *)arg0 + 0x32C, (u8 *)arg0) != 0) { /* PS1-layout: sub-record at +0x308, arg +0x32C */
        var_v0 = arg0->f308 | 0x10;
    } else {
        var_v0 = arg0->f308 & 0xFFEF;
    }
    arg0->f308 = var_v0;
    if (*(u16 *)temp_s1 & 2) { /* PS1-layout */
        func_80116254(arg0);
    }
    PS1_FN(StgFn, D_801313F8[arg0->f09])(arg0);
    if (*(u16 *)temp_s1 & 1) { /* PS1-layout */
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0; /* PS1-layout */
        *(u16 *)temp_s1 = (u16)(*(u16 *)temp_s1 & 0xFFFE); /* PS1-layout */
    }
    temp_v0 = temp_s1->f0A;
    if (temp_v0 != 0) {
        temp_s1->f0A = temp_v0 - 1;
    }
    temp_v0_2 = *(s16 *)((u8 *)temp_s1 + 0x52); /* PS1-layout */
    if (temp_v0_2 != 0) {
        *(s16 *)((u8 *)temp_s1 + 0x52) = temp_v0_2 - 1; /* PS1-layout */
    }
}

void func_80116380(StgRec *);

void func_801144D4(StgRec *arg0) {
    s16 temp_v0;
    s16 temp_v0_2;
    u16 var_v0;
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)((u8 *)arg0 + 0x308); /* PS1-layout: sub-record at +0x308, arg +0x32C */
    if (func_8003648C((u8 *)arg0 + 0x32C, (u8 *)arg0) != 0) { /* PS1-layout: sub-record at +0x308, arg +0x32C */
        var_v0 = arg0->f308 | 0x10;
    } else {
        var_v0 = arg0->f308 & 0xFFEF;
    }
    arg0->f308 = var_v0;
    if (*(u16 *)temp_s1 & 2) { /* PS1-layout */
        func_80116380(arg0);
    }
    PS1_FN(StgFn, D_801313F8[arg0->f09])(arg0);
    if (*(u16 *)temp_s1 & 1) { /* PS1-layout */
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0; /* PS1-layout */
        *(u16 *)temp_s1 = (u16)(*(u16 *)temp_s1 & 0xFFFE); /* PS1-layout */
    }
    temp_v0 = temp_s1->f0A;
    if (temp_v0 != 0) {
        temp_s1->f0A = temp_v0 - 1;
    }
    temp_v0_2 = *(s16 *)((u8 *)temp_s1 + 0x52); /* PS1-layout */
    if (temp_v0_2 != 0) {
        *(s16 *)((u8 *)temp_s1 + 0x52) = temp_v0_2 - 1; /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801145D0);

void func_8011466C(StgRec *arg0) {
    s16 temp_v0;
    StgTabRec *temp_a1;

    temp_a1 = (StgTabRec *)((u8 *)arg0 + 0x308); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        arg0->f44 = 0;
        arg0->f30C = 0x3C;
        arg0->f310 = 0;
        arg0->f308 = (u16)(arg0->f308 & 0xFEFF);
        /* fallthrough */
    case 1:
        temp_v0 = temp_a1->f04 - 1;
        temp_a1->f04 = temp_v0;
        if (temp_v0 < 0) {
            *(u16 *)temp_a1 |= 1;
        }
        return;
    }
}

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

extern u16 D_8013179C[];

void func_80114B8C(StgRec *arg0) {
    s16 temp_a1_2;
    s16 temp_v1_2;
    s16 temp_v0;
    u8 temp_v1;
    StgTabRec *temp_a1;

    temp_v1 = arg0->state;
    temp_a1 = (StgTabRec *)((u8 *)arg0 + 0x308); /* PS1-layout */
    switch (temp_v1) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 5;
        temp_a1->f08 = 0;
        arg0->f308 = (u16) (arg0->f308 & 0xFEFF);
        /* fallthrough */
    case 1:
        temp_v1_2 = arg0->f44;
        if (((s32) ((u32) D_8013179C[arg0->f03] << 0x10) >> 0x11) < temp_v1_2) {
            temp_a1_2 = temp_v1_2 - arg0->f4C;
            arg0->f44 = temp_a1_2;
            func_8002FEA4((u8 *) arg0, (s32) temp_a1_2, 0, 0);
            return;
        }
        arg0->state = 2;
        arg0->fAC = 6;
        arg0->f44 = 0;
        temp_a1->f04 = 0xA;
        /* fallthrough */
    case 2:
        temp_v0 = temp_a1->f04 - 1;
        temp_a1->f04 = temp_v0;
        if (temp_v0 < 0) {
            *(u16 *)temp_a1 |= 1;
        }
        return;
    }
}

void func_80114CA0(StgRec *arg0) {
    s16 temp_a1_2;
    s16 temp_v1_2;
    s16 temp_v0;
    u8 temp_v1;
    StgTabRec *temp_a1;

    temp_v1 = arg0->state;
    temp_a1 = (StgTabRec *)((u8 *)arg0 + 0x308); /* PS1-layout */
    switch (temp_v1) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 5;
        temp_a1->f08 = 0;
        arg0->f308 = (u16) (arg0->f308 | 0x100);
        /* fallthrough */
    case 1:
        temp_v1_2 = arg0->f44;
        if (((s32) ((u32) D_8013179C[arg0->f03] << 0x10) >> 0x11) < temp_v1_2) {
            temp_a1_2 = temp_v1_2 - arg0->f4C;
            arg0->f44 = temp_a1_2;
            func_8002FEA4((u8 *) arg0, (s32) -temp_a1_2, 0, 0);
            return;
        }
        arg0->state = 2;
        arg0->fAC = 6;
        arg0->f44 = 0;
        temp_a1->f04 = 0xA;
        /* fallthrough */
    case 2:
        temp_v0 = temp_a1->f04 - 1;
        temp_a1->f04 = temp_v0;
        if (temp_v0 < 0) {
            *(u16 *)temp_a1 |= 1;
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114DB8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80114FF4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801151E8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115430);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801157E4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115B98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115CA4);

void func_80115DD8(StgRec *r) {
    u16 temp_v0;
    u8 temp_v1;
    u8 *temp_a1;

    temp_v1 = r->state;
    temp_a1 = (u8 *)r + 0x308; /* PS1-layout: the flags and timer at 0x308 */
    switch (temp_v1) {
    case 0:
        r->state = 1U;
        r->fAC = 6;
        r->f44 = 0;
        r->f30C = 0xA;
        r->f310 = 0;
        r->f308 = (u16) (r->f308 & 0xFEFF);
        /* fallthrough */
    case 1:
        temp_v0 = *(u16 *)(temp_a1 + 4) - 1;
        *(u16 *)(temp_a1 + 4) = temp_v0;
        if ((s32) ((u32) temp_v0 << 16) < 0) {
            r->state = 2U;
        case 2:
            if ((*(u32 *)(PS1_P(u8, *(u32 *)(temp_a1 + 0x34)) + 0xC) & 0x420000) != 0x20000) {
                *(u16 *)temp_a1 = (u16) (*(u16 *)temp_a1 | 1);
            }
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80115E98);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801160F8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116254);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116380);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116528);

extern u32 D_801317DC[];
typedef void StgFnW(StgRec *, u32);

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

extern u32 D_80131808[];

void func_80032304(u8 *, s32, s32);
void func_8003346C(u8 *);
void func_80051B68(u8 *, s32, s32, u32);

void func_80116B70(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8)arg0->fAC;
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    arg0->f34 = arg0->f1C;
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24; /* PS1-layout */
    arg0->f40 = arg0->f28;
    *(StgPos *)((u8 *)arg0 + 0x5C) = *(StgPos *)((u8 *)arg0 + 0x54); /* PS1-layout */
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = (u16)rand(); /* PS1-layout */
    PS1_FN(StgFn, D_80131808[arg0->f09])(arg0);
    if (*(u16 *)((u8 *)arg0 + 0x348) & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        *(u16 *)((u8 *)arg0 + 0x348) = (u16)(*(u16 *)((u8 *)arg0 + 0x348) & 0xFFFE);
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_80032304((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032538((u8 *)arg0);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = arg0->f352;
    func_8003346C((u8 *)arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 3, -1, 0U);
}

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

extern u32 D_80131820[];

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116E8C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80116F7C);

extern s32 D_80131824[3];

void func_80117130(StgRec *arg0) {
    s32 t;

    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x1D701D7;
    *(u32 *)&arg0->f15C = 0x1D7; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    t = func_80048E6C((u8 *)arg0);
    arg0->pos.y = t;
    arg0->f20 = (s32)((u32)t << 16);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = (s32)PS1_A(D_80131824);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f09 = 0;
}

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

extern u32 D_8013183C[];

void func_80117490(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f36A = (u16) rand();
    PS1_FN(StgFn, D_8013183C[arg0->f09])(arg0);
    if (arg0->f368 & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        arg0->f368 = (u16) (arg0->f368 & 0xFFFE);
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32) temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
}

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

void func_80118640(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f09 = (u8) (arg0->f09 + 1);
        func_8001DA8C(0x641U);
    }
}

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

void func_801187DC(StgRec *arg0) {
    s32 temp_v0;
    u8 temp_v1;

    temp_v1 = arg0->f09;
    switch (temp_v1) {
    case 0:
        func_800322A8((u8 *)arg0, 0x14, 0);
        *(s16 *)&arg0->fB4 = -0x80; /* PS1-layout */
        arg0->f09 = arg0->f09 + 1;
        break;
    case 1:
        func_80032488(arg0);
        temp_v0 = *(u16 *)&arg0->f56 + *(u16 *)&arg0->fB4; /* PS1-layout */
        *(s16 *)&arg0->f56 = (s16)temp_v0;
        if ((s32)((u32)temp_v0 << 16) <= 0) {
            *(s16 *)&arg0->f56 = 0;
            arg0->f48 = -0x719;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        func_80032488(arg0);
        arg0->f24 = arg0->f24 + ((u32)(s32)arg0->f48 << 8);
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)&arg0->pos);
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801188C0);

void func_80118BD0(StgRec *arg0) {
    s8 temp_v0;
    StgFx *temp_v0_2;

    if ((s8)arg0->f0F == 0x46) {
        *(u16 *)&arg0->fB4 = 0x40;
    }
    if (arg0->f56 >= 0x401) {
        *(u16 *)&arg0->fB4 = 0;
    }
    temp_v0 = arg0->f0F;
    if (temp_v0 == 0) {
        arg0->f1C = 0x05430000;
        arg0->f20 = 0xFFFF0000;
        arg0->f24 = 0x11A00000;
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
        arg0->f56 = 0;
        *(u16 *)&arg0->fB4 = 0;
        arg0->f0F = (s8)((u8)arg0->f0F + 1);
    } else if (temp_v0 >= 0xA) {
        arg0->f56 = (s16)(arg0->f56 + *(u16 *)&arg0->fB4);
        func_8002FEA4((u8 *)arg0, 0x500, 0, 0);
        temp_v0_2 = (StgFx *)func_80031618();
        if (temp_v0_2 != NULL) {
            temp_v0_2->kind = 1;
            temp_v0_2->f2 = 0x83;
            temp_v0_2->f3 = 0;
            temp_v0_2->f1C = (s16)((*(u16 *)((u8 *)arg0 + 0x14) + (rand() & 0x1F)) - 0xF); /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
            temp_v0_2->f1E = (s16)(*(u16 *)((u8 *)arg0 + 0x16) - (rand() & 0xF)); /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
            temp_v0_2->f20 = (s16)((*(u16 *)((u8 *)arg0 + 0x18) + (rand() & 0x1F)) - 0xF); /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
        }
    }
    func_80032488(arg0);
    arg0->f0F = (s8)((u8)arg0->f0F + 1);
}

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

extern u32 D_801318F4[];
void func_800322A8(u8 *, s32, s32);
void func_80032304(u8 *, s32, s32);
void func_8003346C(u8 *);
s32 func_8004B414(u8 *);
s32 func_80048E6C(u8 *);
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

typedef void St05ObjFn(u8 *, u8 *);

/* The per-step driver of a stage object (PS1-layout: the record's offsets in the code, its sub-block at +0x328). Saves the animation index +0xAC
 * to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour +0x15E to 0x4210 and the random word +0x32A, and runs
 * the kind handler D_801318F4[+8] on the record and the sub-block. Then it steps the animation: with sub-block flag 0x200 or index 1 it
 * restarts it (func_800322A8 when the index changed, else func_80032488); otherwise it continues it (func_80032304 or func_80032538), puts the
 * halfword +0x54 (or +0x58 when that is zero) into the scratchpad halfwords 0x128/0x12C and runs func_8003346C. It stores the collision flags
 * func_8004B414 returns in the sub-block (+0x18), sets +0x1C when the height func_80048E6C finds equals +0x16 and none of 0x1000 is set, and
 * starts the effect func_800341BC on +0x180. FUNCTIONAL: 14 lines differ from the target (the argument set-up of the last call is scheduled
 * differently, a register for the 9th argument; hand score 611, permuter 390 on its own context, 15 minutes). Equivalence test:
 * src/pc/functest/st05_func_80118DE0.c. */
#ifdef NON_MATCHING
void func_80118DE0(ObjHdr *h) {
    u8 *rec = (u8 *)h;
    u8 *s = rec + 0x328;
    s32 r;
    s32 a1;
    s16 t;
    s32 u;
    u16 *sp;

    rec[0xAD] = rec[0xAC];
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    *(u16 *)(rec + 0x15E) = 0x4210;
    *(u16 *)(rec + 0x32A) = rand();
    PS1_FN(St05ObjFn, D_801318F4[rec[8]])(rec, s);
    if ((*(u16 *)s & 0x200) || rec[0xAC] == 1) {
        a1 = rec[0xAC];
        if (rec[0xAD] != a1) {
            func_800322A8(rec, a1, 0);
        } else {
            func_80032488(rec);
        }
    } else {
        sp = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
        a1 = rec[0xAC];
        if (rec[0xAD] != a1) {
            func_80032304(rec, a1, 0);
        } else {
            func_80032538(rec);
        }
        sp[0] = *(u16 *)(rec + 0x54);
        t = 0;
        if (*(s16 *)(rec + 0x54) == 0) {
            t = *(u16 *)(rec + 0x58);
        }
        sp[2] = t;
        func_8003346C(rec);
    }
    *(s32 *)(s + 0x1C) = 0;
    r = func_8004B414(rec);
    *(s32 *)(s + 0x18) = r;
    if (!(r & 0x1000)) {
        t = (s16)func_80048E6C(rec); /* the call first, then the read of +0x16, as the asm */
        if (*(s16 *)(rec + 0x16) == t) {
            *(s32 *)(s + 0x1C) = 1;
        }
    }
    t = (*(u16 *)s >> 2) & 0x80;
    u = *(u16 *)(s + 0x10) | 0x05880000;
    func_800341BC(rec + 0x180, 0xC0, 0, 0x8000, rec[1], s + 0x20, u, 0x800000, t);
    *(s32 *)(s + 0x20) = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118DE0);
#endif

extern u8 D_80131920[];
void func_80036478(u8 *, u8, u32);
void func_8002F9C4(u8 *, u8 *);

/* The stage object record the kind handlers of func_80118DE0 work on, the fields func_80118FF8 sets (PS1-layout, offsets in the comments) and its
 * sub-block at +0x328; D_80131910 is a table of 8-byte start entries (x, y, z, f56). */
#include "stgpos.h"
typedef struct {
    u8 f00;        /* 0x00 */
    u8 pad01;
    u8 f02;        /* 0x02 */
    u8 pad03[0x5];
    u8 f08;        /* 0x08 */
    u8 f09;        /* 0x09 */
    u8 f0A;        /* 0x0A */
    u8 pad0B;
    s8 f0C;        /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;    /* 0x14 */
    s32 x32;       /* 0x1C */
    s32 y32;       /* 0x20 */
    s32 z32;       /* 0x24 */
    u8 pad28[0x2C];
    s16 f54;       /* 0x54 */
    u16 f56;       /* 0x56 */
    s16 f58;       /* 0x58 */
    u8 pad5A[0xA];
    s32 f64;       /* 0x64 */
    u8 pad68[0x6];
    s16 f6E;       /* 0x6E */
    u8 pad70[0x8];
    u32 f78;       /* 0x78 */
    u8 pad7C[0x30];
    u8 fAC;        /* 0xAC */
    u8 fAD;        /* 0xAD */
    u8 padAE[0x2];
    s16 fB0;       /* 0xB0 */
    s16 fB2;       /* 0xB2 */
    u8 padB4[0xA4];
    u32 f158;      /* 0x158 */
    s32 f15C;      /* 0x15C; its upper half is f15E ((s16 *)&f15C)[1], stored after it */
} St05Obj;
STATIC_ASSERT(sizeof(St05Obj) == 0x160, st05obj_size);
typedef struct {
    s16 f00;       /* 0x00 */
    u8 pad02[0x2];
    s16 f04;       /* 0x04 */
    s16 f06;       /* 0x06 */
    s16 f08;       /* 0x08 */
    u8 pad0A[0x2];
    s16 f0C;       /* 0x0C */
    u8 pad0E[0x2];
    s16 f10;       /* 0x10 */
    s16 f12;       /* 0x12 */
    s16 f14;       /* 0x14 */
    u8 pad16[0x2];
    s32 f18;       /* 0x18 */
    s32 f1C;       /* 0x1C */
    s32 f20;       /* 0x20 */
    s32 f24;       /* 0x24 */
} St05Sub;
typedef struct {
    u16 x, y, z, f56;
} St05Start;
STATIC_ASSERT(sizeof(St05Start) == 8, st05start_size);
STATIC_ASSERT(sizeof(St05Sub) == 0x28, st05sub_size);
extern St05Start D_80131910[];

/* Kind handler 0 of the stage object's step driver func_80118DE0 (D_801318F4[0]), the set-up run: o is the object record, s its sub-block at +0x328. It sets the
 * sub-block's counters, calls func_80036478 on +0x28 and the bank wrapper func_8002F9C4, and fills the record's position (+0x14, from the start entry
 * D_80131910[+0xC], 8 bytes each), its 16.16 copies (+0x1C..+0x24), the colour and the height-derived +0x6E/+0xB0/+0xB2 (the record at +0x2's byte +8, times 16).
 * FUNCTIONAL: 41 lines differ from the target (the loads of the start entry are scheduled earlier; permuter 10 minutes, best 1695 on its own context). Equivalence
 * test: src/pc/functest/st05_func_80118FF8.c. */
#ifdef NON_MATCHING
void func_80118FF8(u8 *rec, u8 *sub) {
    St05Obj *o = (St05Obj *)rec;
    St05Sub *s = (St05Sub *)sub;
    St05Start *e;
    u32 cur;
    u16 z;
    u8 ty;
    s32 v;

    cur = PS1_A(D_80131910) + (u32)((s32)o->f0C * 8); /* the asm reads +0xC first; the displacement is signed and may lie before the table */
    s->f00 = 0xA;
    s->f04 = 0;
    s->f06 = 0;
    s->f08 = 0;
    s->f0C = -1;
    ty = PS1_P(u8, PS1_P(u32, D_80098844)[o->f02])[0xA]; /* the asm loads the type record's byte here, before the stores to +0x14, +0x12, +0x20.., which may overwrite it */
    s->f14 = 8;
    s->f12 = 8;
    e = PS1_P(St05Start, cur);
    s->f20 = 0;
    s->f24 = 0;
    s->f18 = 0;
    s->f1C = 0;
    s->f10 = ty;
    func_80036478((u8 *)s + 0x28, 0xB, 0);
    o->f00 |= 2;
    func_8002F9C4((u8 *)o, 0);
    o->f158 = 0x02000200;
    o->f15C = 0x200;
    ((s16 *)&o->f15C)[1] = 0x4210;
    o->f54 = 0;
    o->f56 = e->f56;
    o->f58 = 0;
    o->pos.x = e->x;
    o->pos.y = e->y;
    z = e->z; /* the asm loads it before the 16.16 store: the start entry may lie anywhere in RAM */
    o->x32 = o->pos.x << 16;
    o->fAD = 0xFF;
    o->f64 = 0;
    o->fAC = 0;
    o->pos.z = z;
    o->y32 = o->pos.y << 16;
    o->z32 = o->pos.z << 16;
    v = PS1_P(u8, PS1_P(u32, D_80098844)[o->f02])[8] << 4;
    o->f78 = PS1_A(D_80131920);
    o->f08 = 1;
    o->f09 = 0;
    o->f0A = 0;
    o->f6E = v;
    o->fB0 = v;
    o->fB2 = v;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80118FF8);
#endif

extern u32 D_80131900[];
/* The records func_801193C8 works on (PS1-layout, offsets in the comments): the object (position +0x14, the hit points +0x6E, their previous value +0xB2, the colour +0x15E) and its
 * sub-block (flag halfword +0, the damage word +0x20: the low 24 bits are the amount, 0x18000000 the kinds that hurt). */
typedef struct {
    u8 pad00[0x14];
    StgPos pos;   /* 0x14 */
    u8 pad1C[0x6E - 0x1C];
    u16 f6E;      /* 0x6E */
    u8 pad70[0xB2 - 0x70];
    u16 fB2;      /* 0xB2 */
    u8 padB4[0x15E - 0xB4];
    u16 f15E;     /* 0x15E */
} St05Hit;
PS1_LAYOUT(St05Hit, 0x160);
typedef struct {
    u16 flags;    /* 0x00 */
    u8 pad02[0x1E];
    u32 f20;      /* 0x20 */
} St05HitSub;
PS1_LAYOUT(St05HitSub, 0x24);
void func_801193C8(St05Hit *, St05HitSub *);
void func_8011948C(u8 *, u16 *);
s32 func_8011953C(s16, s16, u32);
void func_80119718(u8 *, u16 *);
void func_80119A90(u8 *, u16 *);
void func_80119BE0(u8 *, u16 *);
typedef void St05PhaseFn(u8 *, u16 *);

/* A stage object's per-frame handler (PS1-layout: rec byte +9 is the phase, +0xAC the animation index, +0xA7 a signed counter; s the flag halfword of the sub-block, bit 1 = set
 * up the object, 2 = restart, 4 = key 1, 0x200 = hold, 0x400 = key 2, 1 = phase change). Runs the helpers, steps the animation index (0 -> 1 or 2 on the keys, 1 -> 0, 1 or 2 when
 * +0xA7 is -1, 2 -> 3 then), runs the phase handler D_80131900[+9], and on the phase-change bit moves the phase on (0 and 2: 3 on hold else 1; 1: 3 on hold else 2; 3: the
 * counter +8 = 2 and phase 0; else only +0xA = 0) and clears the bit. */
void func_80119188(u8 *rec, u8 *sub) {
    u16 *s = (u16 *)sub;
    u16 a;

    if (*s & 2) {
        func_801193C8((St05Hit *)rec, (St05HitSub *)s);
    }
    func_8011948C(rec, s);
    if (!(*s & 0x200)) {
        func_80119718(rec, s);
        func_80119A90(rec, s);
        func_80119BE0(rec, s);
    }
    switch (rec[0xAC]) {
    case 0:
        if (*s & 4) {
            rec[0xAC] = 1;
        }
        if (*s & 0x400) {
            rec[0xAC] = 2;
        }
        break;
    case 1:
        if ((s8)rec[0xA7] == -1) {
            if (*s & 4) {
                rec[0xAC] = 1;
                rec[0xAD] = 0xFF;
            } else {
                rec[0xAC] = 0;
            }
        }
        if (*s & 0x400) {
            rec[0xAC] = 2;
        }
        break;
    case 2:
        if ((s8)rec[0xA7] == -1) {
            rec[0xAC] = 3;
        }
        break;
    }
    PS1_FN(St05PhaseFn, D_80131900[rec[9]])(rec, s);
    a = *s;
    if (a & 1) {
        switch (rec[9]) {
        case 0:
            if (a & 0x200) {
                rec[9] = 3;
            } else {
                rec[9] = 1;
            }
            break;
        case 1:
            if (a & 0x200) {
                rec[9] = 3;
            } else {
                rec[9] = 2;
            }
            break;
        case 2:
            if (a & 0x200) {
                rec[9] = 3;
            } else {
                rec[9] = 1;
            }
            break;
        case 3:
            rec[8] = 2;
            rec[9] = 0;
            break;
        }
        *(u16 *)(rec + 0xA) = 0;
        *s &= 0xFFFE;
    }
}

void func_8001A050(s16, StgPos *);

/* Applies the damage word of the sub-block to the object: with a nonzero amount (low 24 bits of +0x20) and a hurting kind (0x18000000) the hit points +0x6E go down by the
 * amount (the old value to +0xB2; at or below zero the flags get bit 9 and bit 0 set, bits 1, 5, 6 and 7 cleared), the effect 0xA0 starts at the position and the colour +0x15E
 * becomes 0x7FFF; a nonzero amount of another kind starts the effect 0xA3; either way flag bit 2 is set. With a zero amount flag bit 2 is cleared. */
void func_801193C8(St05Hit *o, St05HitSub *s) {
    u32 w = s->f20;
    u32 amount = w & ((1U << 24) - 1); /* the low 24 bits */
    u16 f;

    if (amount != 0) {
        if (w & 0x18000000) {
            o->fB2 = o->f6E;
            o->f6E -= amount;
            if ((s32)((u32)o->f6E << 16) <= 0) {
                s->flags = (s->flags & 0xFF1D) | 0x201;
            }
            func_8001A050(0xA0, &o->pos);
            o->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &o->pos);
        }
        f = s->flags | 4;
    } else {
        f = s->flags & 0xFFFB;
    }
    s->flags = f;
}

/* A stage object's timer and turn test (PS1-layout: s the flag halfword of the sub-block, +6 a signed counter; bit 0x10 = counting down, 8 = waiting for the turn): while bit 0x10 is
 * set the counter runs down by one per frame and the rest waits; at zero the bit is cleared. With bit 8 set, func_8011953C is asked about the position (x +0x14, z +0x18) and the
 * facing ((angle +0x56 + 0x200) & 0xFFF in quarters), and a non-zero answer clears the bit. */
void func_8011948C(u8 *rec, u16 *s) {
    u16 f = s[0];
    s32 a;
    s16 c;

    if (f & 0x10) {
        c = s[3];
        if (c > 0) {
            s[3] = c - 1;
            return;
        }
        s[0] = f & 0xFFEF;
    }
    if (s[0] & 8) {
        a = (((StgRec *)rec)->f56 + 0x200) & 0xFFF;
        if (func_8011953C(((StgRec *)rec)->pos.x, ((StgRec *)rec)->pos.z, a / 0x400)) {
            s[0] &= 0xFFF7;
        }
    }
}

/* Is the point (x, z) outside the box the object may walk in when it faces the quarter d (0..3, from func_8011948C)? Returns 1 outside, 0 inside (and for any other d). The
 * plane is cut at x = 0x200 and z = 0x1000 into three regions with their own limits (x -0x848 / 0x200..0x1A00, z 0x1000..0x20B4 / below -0x200); the quarters pick which limits
 * count. Matching: a switch per region, `if (a || b) return 1; break;` per case and one `return 0` at the end. */
s32 func_8011953C(s16 x, s16 z, u32 d) {
    if (x < 0x200) {
        switch ((s16)d) {
        case 0:
            if (x < -0x848 || z < 0x1000) {
                return 1;
            }
            break;
        case 1:
            if (x < -0x848 || z < 0x1000 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 2:
            if (x < -0x848 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 3:
            if (z < 0x1000 || z >= 0x20B5) {
                return 1;
            }
            break;
        default:
            break;
        }
    } else if (z > 0x1000) {
        switch ((s16)d) {
        case 0:
            if (x >= 0x1A01) {
                return 1;
            }
            break;
        case 1:
            if (z >= 0x20B5) {
                return 1;
            }
            break;
        case 2:
            if (x >= 0x1A01 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 3:
            if (x >= 0x1A01 || z >= 0x20B5) {
                return 1;
            }
            break;
        default:
            break;
        }
    } else {
        switch ((s16)d) {
        case 0:
            if (x < 0x200 || x >= 0x1A01 || z < -0x200) {
                return 1;
            }
            break;
        case 1:
            if (z < -0x200) {
                return 1;
            }
            break;
        case 2:
            if (x < 0x200 || x >= 0x1A01) {
                return 1;
            }
            break;
        case 3:
            if (x >= 0x1A01 || z < -0x200) {
                return 1;
            }
            break;
        default:
            break;
        }
    }
    return 0;
}

void func_8011986C(u8 *, u16 *);

/* A stage object's turn (PS1-layout: s the flag halfword of the sub-block, +8 a halfword counter; bit 0x80 = turning, 0x100 = turned, 0x800 = effect started; rec +0xAC the
 * animation index, f54 the turn angle, f80 a 16.16 height): the animation index 1 clears bit 0x80; while it is set the angle runs up by 0x20 to 0x200 (then bit 0x100) and the
 * counter +8 counts, func_8011986C every fourth step; when not, +8 and bit 0x100 are cleared and the angle runs down by 0x20 to 0. A height up to 0x8FFFF starts the effect 0x150
 * once (bit 0x800); above 0x240000 the bit is cleared. */
void func_80119718(u8 *rec, u16 *s) {
    if (rec[0xAC] == 1) {
        s[0] &= 0xFF7F;
    }
    if (s[0] & 0x80) {
        if (s[0] & 0x100) {
            if (!(s[4] & 3)) {
                func_8011986C(rec, s);
            }
            s[4] = s[4] + 1;
        } else {
            if (((StgRec *)rec)->f54 >= 0x200) {
                ((StgRec *)rec)->f54 = 0x200;
                s[0] |= 0x100;
            } else {
                ((StgRec *)rec)->f54 += 0x20;
            }
        }
    } else {
        s[4] = 0;
        s[0] &= 0xFEFF;
        if (((StgRec *)rec)->f54 > 0) {
            ((StgRec *)rec)->f54 -= 0x20;
        }
    }
    if ((u32)((StgRec *)rec)->f80 <= 0x8FFFF) {
        if (!(s[0] & 0x800)) {
            s[0] |= 0x800;
            func_8001A050(0x150, &((StgRec *)rec)->pos);
        }
    }
    if ((u32)((StgRec *)rec)->f80 > 0x240000) {
        s[0] &= 0xF7FF;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011986C);

extern s16 D_8013192C[36];

/* A stage object's sway (PS1-layout: s the flag halfword of the sub-block, +2 a halfword whose bits 4..5 are the rest frame, +0xC a signed frame counter, -1 = settling; rec f56
 * the yaw, f58 the lean): bit 0x40 / 0x20 turns the yaw by +0x20 / -0x20 (mod 0x1000) and leans it down to -0x80 / up to 0x80 in steps of 8, counter = -1; otherwise, counter -1: the
 * lean settles to 0 by 8, then the counter is the rest frame; else the lean follows the table D_8013192C[counter % 36] and the counter runs up (mod 0x8000). */
void func_80119A90(u8 *rec, u16 *s) {
    u16 f = s[0];

    if (f & 0x40) {
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 + 0x20) & 0xFFF;
        if (((StgRec *)rec)->f58 >= -0x7F) {
            ((StgRec *)rec)->f58 -= 8;
        }
        *(s16 *)&s[6] = -1;
    } else if (f & 0x20) {
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 - 0x20) & 0xFFF;
        if (((StgRec *)rec)->f58 < 0x80) {
            ((StgRec *)rec)->f58 += 8;
        }
        *(s16 *)&s[6] = -1;
    } else if ((s16)s[6] == -1) {
        if (((StgRec *)rec)->f58 != 0) {
            if (((StgRec *)rec)->f58 > 0) {
                ((StgRec *)rec)->f58 -= 8;
            } else {
                ((StgRec *)rec)->f58 += 8;
            }
            if (((StgRec *)rec)->f58 != 0) {
                return;
            }
        }
        s[6] = (s[1] >> 4) & 3;
    } else {
        ((StgRec *)rec)->f58 = D_8013192C[(s16)s[6] % 36];
        s[6] = (s[6] + 1) & 0x7FFF;
    }
}

s32 *func_80030058(s32 *, s32, s32, s32, s32);
void func_80030150(s32 *, s16 *);
s32 func_80048EA4(u8 *, s32 *, s32, u32);

/* A stage object's bob toward the floor (PS1-layout: s the flag halfword of the sub-block, +0x12 / +0x14 the speeds down / up): func_80030058 turns the offset (0, 0x300 with bits 0x60,
 * else 0x1800) by the yaw f56 (+0x80 with bits 0x60) into a vector, which is added to the 16.16 position (x +0x1C, z +0x24) and rounded to the halfword point `pos`; the height probe
 * func_80048EA4 (the vector D_80131920) then picks the limit -0x340 (floor at or above -0x27F) or -0x4C0, and the height pos.y (+0x16) moves toward it: down by the speed +0x12
 * (which grows by 8 up to 0x18 while moving, +0x14 reset to 8) or up by +0x14 (likewise), never past the limit; at the limit both speeds are 8. +0x20 = height << 16. The offset
 * function takes `s32` arguments (the asm passes yaw + 0x80 without narrowing it; func_80030058 narrows the angle and offsets to halfwords itself); the probe's last argument is the all-ones mask 0xFFFF. */
#define SW ((StgRec *)rec)
void func_80119BE0(u8 *rec, u16 *s) {
    s32 off[4];
    s16 pos[4];
    s16 lim;
    s32 h;

    if (s[0] & 0x60) {
        func_80030058(off, SW->f56 + 0x80, 0x300, 0, 0);
    } else {
        func_80030058(off, SW->f56, 0x1800, 0, 0);
    }
    off[0] += SW->f1C;
    off[2] += SW->f24;
    func_80030150(off, pos);
    h = func_80048EA4((u8 *)pos, (s32 *)D_80131920, 0, 0xFFFF);
    lim = -0x4C0;
    if (h >= -0x27F) {
        lim = -0x340;
    }
    if (SW->pos.y > lim) {
        if ((s16)s[9] < 0x18) {
            s[9] = s[9] + 8;
        }
        s[10] = 8;
        SW->pos.y = (u16)SW->pos.y - s[9];
        if (SW->pos.y < lim) {
            SW->pos.y = lim;
        }
    } else if (SW->pos.y < lim) {
        if ((s16)s[10] < 0x18) {
            s[10] = s[10] + 8;
        }
        s[9] = 8;
        SW->pos.y = (u16)SW->pos.y + s[10];
        if (SW->pos.y > lim) {
            SW->pos.y = lim;
        }
    } else {
        s[10] = 8;
        s[9] = 8;
    }
    SW->f20 = (u32)(s32)SW->pos.y << 16;
}
#undef SW

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119D90);

extern s16 D_800BBCF8[];

/* A stage object's phase-0 handler (PS1-layout: s the flag halfword of the sub-block, +4 a halfword step counter): while the flag 0x610 is clear the height pos.y (+0x16) follows the
 * sine table D_800BBCF8 (a 2-byte stride, the counter's low six bits) times 3 / 0x200 below -0x400 and the counter runs up; when it is set the height is -0x400, the counter 0 and
 * the sub-block's bit 0 is set. +0x20 = height << 16. */
void func_80119E3C(u8 *rec, u16 *s) {
    if (func_8001DA58(0x610) == 0) {
        ((StgRec *)rec)->pos.y = ((D_800BBCF8[s[2] & 0x3F] * 3) >> 9) - 0x400;
        s[2] = s[2] + 1;
    } else {
        ((StgRec *)rec)->pos.y = -0x400;
        s[2] = 0;
        s[0] |= 1;
    }
    ((StgRec *)rec)->f20 = (u32)(s32)((StgRec *)rec)->pos.y << 16;
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80119EE8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A094);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011A194);

void func_8011A7C8(u8 *arg0, u8 *sub) {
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

void func_8011C9B0(StgRec *);
void func_8011D0E8(StgRec *, s32, s32);

void func_8011BCF4(StgRec *arg0) {
    u8 *s1;
    u8 st;
    u8 post;
    s32 mode;
    s32 var_a2;

    s1 = (u8 *)arg0 + 0x440; /* PS1-layout */
    if (arg0->f0B == 0) {
        mode = arg0->state;
        arg0->f0B = 1;
        switch (mode) {
        case 0x0:
            arg0->fAC = 0x40;
            break;
        case 0xFF:
            arg0->fAC = 0x42;
            break;
        default:
            arg0->fAC = 0x41;
            break;
        }
    } else {
        st = arg0->state;
        switch (st) {
        case 0x0:
            if (arg0->fA7 == -1) {
                arg0->state = st + 1;
                arg0->f0B = 0;
                if (*(u16 *)(s1 + 2) & 1) { /* PS1-layout */
                    if ((arg0->pad4F4[0x36] != 3) && !(*(u16 *)s1 & 0x400)) {
                        arg0->pad4F4[0x34] = 0;
                        arg0->pad4F4[0x35] = 8;
                    } else {
                        s1[0xE8] = 2;
                        s1[0xE9] = 0x20;
                    }
                    s1[0xEA] = (s1[0xEA] + 1) & 3;
                } else {
                    if ((arg0->pad4F4[0x37] != 3) && !(*(u16 *)s1 & 0x400)) {
                        arg0->pad4F4[0x34] = 1;
                        arg0->pad4F4[0x35] = 4;
                    } else {
                        s1[0xE8] = 3;
                        s1[0xE9] = 8;
                    }
                    s1[0xEB] = (s1[0xEB] + 1) & 3;
                }
            }
            break;
        case 0xFF:
            if (arg0->fA7 == -1) {
                arg0->f440 |= 1;
            }
            break;
        default:
            if ((s1[0xE8] == 2) || (arg0->fA7 == -1)) {
                *(u16 *)(s1 + 0xE6) = 0; /* PS1-layout */
                func_8011C9B0(arg0);
                post = arg0->state;
                arg0->state = (post < s1[0xE9]) ? post + 1 : 0xFF;
                arg0->f0B = 0;
                arg0->fAD = 0xFF;
            }
            break;
        }
    }
    var_a2 = 0x18;
    if (!(*(u16 *)s1 & 0x400)) {
        var_a2 = 8;
    }
    func_8011D0E8(arg0, 2, var_a2);
}

void func_8011CC64(StgRec *);
void func_8011D0E8(StgRec *, s32, s32);

void func_8011BF0C(StgRec *arg0) {
    u16 *temp_s1;
    s32 var_a2;
    s32 temp_v1_2;
    u16 temp_v0;
    u8 temp_a0;
    s32 temp_v1;

    temp_s1 = (u16 *)((u8 *)arg0 + 0x440) /* PS1-layout */;
    if (arg0->f0B == 0) {
        temp_v1 = arg0->state;
        arg0->f0B = 1U;
        switch (temp_v1) {
        case 0x0:
            arg0->fAC = 8;
            break;
        case 0xFF:
            arg0->fAC = 0xA;
            break;
        case 0x1:
            func_8001A050(0xCF, (StgPos *)((u8 *)arg0 + 0x14) /* PS1-layout */);
            /* fallthrough */
        default:
            arg0->fAC = 9;
            break;
        }
    } else {
        temp_a0 = arg0->state;
        temp_v1_2 = temp_a0 & 0xFF;
        switch (temp_v1_2) {
        case 0x0:
            if (arg0->fA7 == -1) {
                arg0->state = (u8) (temp_a0 + 1);
                arg0->f0B = 0U;
                temp_s1[2] = 0;
                temp_s1[0] = (u16) (temp_s1[0] | 0x40);
            }
            break;
        case 0xFF:
            if (arg0->fA7 == -1) {
                temp_s1[0] = (u16) (temp_s1[0] | 1);
            }
            break;
        default:
            arg0->state = (u8) (arg0->state + 1);
            temp_v0 = temp_s1[2] + 1;
            temp_s1[2] = temp_v0;
            if (!(temp_v0 & 1)) {
                func_8011CC64(arg0);
                if (!(temp_s1[0] & 0x40)) {
                    arg0->state = 0xFFU;
                    arg0->f0B = 0U;
                }
            }
            break;
        }
    }
    var_a2 = 6;
    if (!(temp_s1[0] & 0x400)) {
        var_a2 = 2;
    }
    func_8011D0E8(arg0, 2, var_a2);
}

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

void func_80120120(StgRec *, StgTabRec *);
typedef void StgFnT(StgRec *, StgTabRec *);
extern u32 D_80131B9C[];

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011F660);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011F720);

void func_80120434(StgRec *);
void func_80120348(StgRec *);
void func_801200DC();
extern u8 D_80131BBC[];

void func_8011F988(StgRec *arg0, void *arg1) {
    u8 *scene = D_800C4C48;

    if (arg0->f09 == 0) {
        *((u8 *)arg1 + 0x15) = 0;
        *((u8 *)arg1 + 0x14) = 0;
        func_801200DC(arg1, 0);
        func_80120348(arg0);
        func_800322A8((u8 *)arg0, (s32)D_80131BBC[arg0->f08], 0);
        arg0->f09 = (u8)(arg0->f09 + 1);
    } else {
        func_80032488(arg0);
    }
    if ((scene[9] == 0) && ((*(s32 *)&scene[0x10] == 0xE) || (*(s32 *)&scene[0x10] == 0x18) || (*(s32 *)&scene[0x10] == 0x28))) {
        func_801200DC(arg1, 1);
        func_80120434(arg0);
    }
    func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FA7C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FBA4);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FC88);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8011FD90);

void func_8011FEC8(StgRec *arg0, void *arg1) {
    s32 var_a1;
    u8 temp_v1;

    if (arg0->f09 == 0) {
        *(u16 *)&arg0->f56 += 0x200;
        func_801200DC(arg1, 6);
        func_800322A8((u8 *)arg0, (s32)D_80131BBC[arg0->f08], 0);
        *((u8 *)arg1 + 0x15) = 0;
        *((u8 *)arg1 + 0x16) = 0;
        arg0->f09 = (u8)(arg0->f09 + 1);
        return;
    }
    if (arg0->fA7 == -1) {
        arg0->f09 = 0;
        arg0->f08 = (u8)(arg0->f08 + 1);
    }
    temp_v1 = *((u8 *)arg1 + 0x16);
    switch (temp_v1) {
    case 0x41:
    case 0xAA:
    case 0x0:
        var_a1 = 4;
        func_801200DC(arg1, var_a1);
        break;
    case 0xFF:
    case 0xA5:
    case 0x3C:
        var_a1 = 6;
        func_801200DC(arg1, var_a1);
        break;
    }
    *((u8 *)arg1 + 0x16) += 1;
    if ((*((u8 *)arg1 + 0x15) < 0xAA) && (*((u8 *)arg0 + 0xA4) == 0xE)) {
        func_800322A8((u8 *)arg0, (s32)D_80131BBC[arg0->f08], 0xE);
        *((u8 *)arg1 + 0x15) += 1;
        return;
    }
    func_80032488(arg0);
}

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

extern u32 D_80131C64[];
extern u32 D_80131C80[];

void func_801200DC(u8 *arg0, s32 arg1) {
    *(u16 *)(arg0 + 0x4) = 0; /* PS1-layout */
    *(u16 *)(arg0 + 0x2) = 0; /* PS1-layout */
    *(u16 *)(arg0 + 0x0) = 0; /* PS1-layout */
    *(u16 *)(arg0 + 0xA) = 0; /* PS1-layout */
    *(u16 *)(arg0 + 0x8) = 0; /* PS1-layout */
    *(u16 *)(arg0 + 0x6) = 0; /* PS1-layout */
    *(u32 *)(arg0 + 0xC) = D_80131C64[arg1]; /* PS1-layout */
    *(u32 *)(arg0 + 0x10) = D_80131C80[arg1]; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80120120);

extern u8 D_80131C9C[];
extern u8 D_80131CA4[];

void func_80120268(StgRec *arg0) {
    s32 var_s1;
    StgRec *temp_v0;

    var_s1 = 0;
    do {
        temp_v0 = (StgRec *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->f00 = 1;
            temp_v0->f02 = 0xB;
            temp_v0->f03 = 1;
            temp_v0->f0C = 0;
            temp_v0->f0D = 0;
            *(s16 *)&temp_v0->f1C = (s16)(*(u16 *)&arg0->pos.x + (s8)D_80131C9C[var_s1]); /* PS1-layout */
            *(s16 *)((u8 *)&temp_v0->f1C + 2) = (s16)((*(u16 *)&arg0->pos.y + (rand() & 0x3F)) - 0x20); /* PS1-layout */
            *(s16 *)&temp_v0->f20 = (s16)(*(u16 *)&arg0->pos.z + (s8)D_80131CA4[var_s1]); /* PS1-layout */
            temp_v0->f09 = (u8)(rand() & 0xF);
        }
        var_s1 += 1;
    } while (var_s1 < 8);
}

extern u8 D_80131CAC[];
extern u8 D_80131CB4[];
extern u8 D_80131CBC[];

void func_80120348(StgRec *arg0) {
    s32 var_s1;
    StgRec *temp_v0;

    var_s1 = 0;
    do {
        temp_v0 = (StgRec *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->f00 = 1;
            temp_v0->f02 = 0xB;
            temp_v0->f03 = 1;
            temp_v0->f0C = 0;
            temp_v0->f0D = 0;
            *(s16 *)&temp_v0->f1C = (s16)(*(u16 *)&arg0->pos.x + (s8)D_80131CAC[var_s1]); /* PS1-layout */
            *(s16 *)((u8 *)&temp_v0->f1C + 2) = (s16)((*(u16 *)&arg0->pos.y + (s8)D_80131CB4[var_s1]) - 0x78); /* PS1-layout */
            *(s16 *)&temp_v0->f20 = (s16)(*(u16 *)&arg0->pos.z + (s8)D_80131CBC[var_s1]); /* PS1-layout */
            temp_v0->f09 = (u8)(rand() & 0xF);
        }
        var_s1 += 1;
    } while (var_s1 < 8);
}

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

extern u32 D_80132190[];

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

s32 func_8001E83C(s32, s32, s32, s32);
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
extern u32 D_80132288[];

void func_80124B7C(StgRec *arg0) {
    u32 temp_v1;
    u8 *temp_s1;

    temp_v1 = arg0->fE8;
    temp_s1 = (u8 *)arg0 + 0xCC; /* PS1-layout */
    if (temp_v1 != 0) {
        if (temp_v1 & 0x20000000) {
            arg0->f0C = 1;
            arg0->f09 = 2;
            arg0->f66 = func_8001E83C(0, 0, *(s16 *)&arg0->fF0, *(s16 *)&arg0->fF4); /* PS1-layout */
        }
        if (arg0->fE8 & 0x02000000) {
            arg0->f09 = 2;
        }
        temp_v1 = arg0->fE8;
        if ((temp_v1 & 0x08000000) && (temp_v1 & (~0U >> 8))) {
            arg0->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_80132288[arg0->f09])(arg0);
    func_800341BC((u8 *)arg0 + 0x14, 0x20, 0, 0x8000, arg0->f01, temp_s1 + 0x1C, 0x04080000, 0x800000, 0);
    *(u32 *)(temp_s1 + 0x1C) = 0; /* PS1-layout */
}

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

void func_80124E88(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_v0_2;
    s32 temp_v0_3;

    arg0->f00 |= 6;
    temp_v0 = (s32)((u32)((StgMove *)arg0)->pos.x << 16);
    ((StgMove *)arg0)->fix2.x = temp_v0;
    ((StgMove *)arg0)->fix.x = temp_v0;
    temp_v1 = (s32)((u32)((StgMove *)arg0)->pos.z << 16);
    ((StgMove *)arg0)->fix2.z = temp_v1;
    ((StgMove *)arg0)->fix.z = temp_v1;
    temp_v0_2 = func_80048E6C((u8 *)arg0);
    ((StgMove *)arg0)->pos.y = (s16)temp_v0_2;
    temp_v0_3 = (s32)((u32)temp_v0_2 << 16);
    ((StgMove *)arg0)->fix2.y = temp_v0_3;
    ((StgMove *)arg0)->fix.y = temp_v0_3;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    *(StgPos *)((u8 *)arg0 + 0xAC) /* PS1-layout */ = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->rot.x = 0;
    *(u32 *)&((StgMove *)arg0)->rot.z = 0;
    ((StgMove *)arg0)->ang.x = 0;
    ((StgMove *)arg0)->ang.y = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    *(u32 *)&arg0->fBC = 0; /* PS1-layout */
    func_80124E28((u8 *)arg0, 0x200);
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->fB4 = 0x808080;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80124F9C);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125124);

void func_801251FC(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    ((StgMove *)arg0)->rot.x = (s16)((u16)((StgMove *)arg0)->rot.x + 0x200);
    ((StgMove *)arg0)->rot.y = (s16)((u16)((StgMove *)arg0)->rot.y + 0x100);
    func_80124E28((u8 *)arg0, 0x200);
    arg0->f46 = (s16)((u16)arg0->f46 + (u16)arg0->f4E);
    ((StgMove *)arg0)->fix.x = ((StgMove *)arg0)->fix.x + (s32)((u32)arg0->f44 << 12);
    ((StgMove *)arg0)->fix.z = ((StgMove *)arg0)->fix.z + (s32)((u32)arg0->f48 << 12);
    ((StgMove *)arg0)->fix.y = ((StgMove *)arg0)->fix.y + (s32)((u32)arg0->f46 << 12);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)&((StgMove *)arg0)->pos);
    *(StgPos *)((u8 *)arg0 + 0xAC) /* PS1-layout */ = ((StgMove *)arg0)->pos;
    if (func_8004B414((u8 *)arg0) != 0) {
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f08 = (u8)(arg0->f08 + 1);
    }
}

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

/* ObjCallR handler (objhdr.h): no result. */
void func_8012563C(ObjHdr *h) {
    PS1_FN(StgFn, D_801322C4[((StgRec *)h)->f0C])((StgRec *)h);
}

extern u32 D_801323AC[];
typedef void StgFnA(StgRec *, u32);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80125678);

u16 func_8004920C(void *);
extern u16 D_8013231C[];
extern u16 D_8013231E[];
extern u16 D_80132320[];

void func_80125724(StgRec *arg0) {
    VECTOR sc;
    MATRIX *temp_s1;
    u16 temp_z;

    arg0->f00 |= 6;
    arg0->pos.x = (s16)D_8013231C[arg0->f03 * 4];
    arg0->pos.y = (s16)D_8013231E[arg0->f03 * 4];
    temp_z = D_80132320[arg0->f03 * 4];
    arg0->f1C = (s32)((u32)arg0->pos.x << 0x10);
    arg0->f4C = 0x10;
    arg0->f64 = 0x40;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->fCC = 0;
    arg0->f78 = 0;
    arg0->pos.z = temp_z;
    arg0->f20 = (s32)((u32)arg0->pos.y << 0x10);
    arg0->f24 = (s32)((u32)arg0->pos.z << 0x10);
    arg0->pos.y = func_8004920C((u8 *)arg0 + 0x14);
    *(StgPos *)((u8 *)arg0 + 0xAC) = arg0->pos; /* PS1-layout */
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrix((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1);
    sc.vx = 0x200;
    sc.vy = 0x200;
    sc.vz = 0x200;
    ScaleMatrix(temp_s1, &sc);
    arg0->fB4 = 0x808080;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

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

extern u8 D_801322CC[];
extern u8 D_801322CD[];
extern u8 D_801322E4[];

void func_80125E58(StgRec *arg0) {
    SVECTOR sp;
    u8 *temp_v1;
    s32 temp_v0;
    u8 temp_v0_2;

    temp_v1 = D_801322E4 + arg0->state * 4;
    sp.vx = D_801322CC[temp_v1[3] * 2] << 8;
    sp.vz = D_801322CD[temp_v1[3] * 2] << 8;
    sp.vy = *(u16 *)&arg0->pos.y; /* PS1-layout */
    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, &sp, arg0->f56, arg0->f64);
    *(u16 *)&arg0->f56 = (u16)((*(u16 *)&arg0->f56 + temp_v0) & 0xFFF); /* PS1-layout */
    if (temp_v0 == 0) {
        temp_v0_2 = arg0->state + 1;
        arg0->state = temp_v0_2;
        if ((temp_v0_2 & 0xFF) >= 0xE) {
            arg0->state = 0;
        }
        arg0->f09 = 1;
    }
}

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

void func_8012603C(StgRec *arg0) {
    s16 v = arg0->f44;

    if (v < 0x20) {
        arg0->f0B = arg0->f0B + 1;
        arg0->f44 = 0;
        arg0->f4C = 0;
    } else {
        arg0->f44 = v - 0x20;
    }
    if (arg0->f44 < 0x100) {
        if (v >= 0x101) {
            func_8001A050(0x18B, &arg0->pos);
        }
    }
    func_801267B0(arg0, 1);
}


void func_801260D0(StgRec *arg0) {
    StgRec *c;

    if ((*(u32 *)&arg0->fBC & 0x08FFFFFF) == 0x08000000) { /* PS1-layout */
        c = PS1_P(StgRec, arg0->fB8);
        c->f4C = 0;
        c->f44 = 0;
        PS1_P(StgRec, arg0->fB8)->f08 = 4;
        arg0->f44 = 0x300;
        arg0->f50 = 0;
        arg0->f4E = 0;
        arg0->f4C = 0;
        arg0->f0B = arg0->f0B + 1;
        func_8001A050(0x18A, &arg0->pos);
    }
    func_801267B0(arg0, 1);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80126160);

void func_80039820(void);

void func_80126440(StgRec *arg0) {
    if (*PS1_P(s8, arg0->fB8) == 0) {
        D_800A395C = 1;
        func_80039820();
        arg0->f0B = arg0->f0B + 1;
    }
}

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

/* ObjCallR handler (objhdr.h): no result. */
void func_80126940(ObjHdr *h) {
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

void func_801272B0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    PS1_FN(StgFn, D_80137618[arg0->f08])(arg0);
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

u8 *func_8002D22C(u32, u32);

#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))

/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the byte at +0xC, the colour 0x808080 at +0x40, and
 * (after the counter at +8 goes up by one) the table entry of the model at +0x14, whose words are filled with the colour pattern of kind +3 (0..3). */
void func_801272EC(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY(o->f0C << 10, (MATRIX *)o->m);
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

/* When the stage object's sector (func_80048C60 of its position +0x38) is the player's (D_800B51C4) and scenario flag 0x7B1 is set: sets +0x0B to 0x18 and advances +0x08. */
void func_801275A4(StgRec *arg0) {
    s32 a = func_80048C60((s16 *)&arg0->f38);
    s32 b = func_80048C60(D_800B51C4);

    if (a == b && func_8001DA58(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127610);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127738);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801277A4);

void func_801278C8(StgRec *arg0) {}

void func_801278D0(StgRec *arg0) {}

extern u32 D_80137644[];

void func_801278D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80137644[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127914);

void func_80051B68(u8 *, s32, s32, u32);

void func_801279A8(StgRec *arg0) {
    func_80051B68((u8 *)arg0, 7, 0, 0);
}

extern u32 D_8013764C[];

void func_801279D0(StgRec *arg0) {
    PS1_FN(StgFn, D_8013764C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127A0C);

extern u8 D_80137FA0[];
extern u16 D_80137FB0;

void func_80127AD0(StgRec *arg0) {
    MATRIX *temp_s0;
    s8 temp_v0;
    s8 temp_v0_2;
    u8 temp_a0;

    temp_a0 = arg0->f09;
    switch (temp_a0) {
    case 0:
        temp_v0 = (s8)arg0->f0E;
        if (temp_v0 != 0) {
            arg0->f0E = (u8)(temp_v0 - 1);
            D_80137FB0 -= 0x40;
        } else {
            arg0->f09 = 1;
        }
        break;
    case 1:
        if ((s8)arg0->f0F != 0) {
            arg0->f09 = 2;
            arg0->f0E = 8;
            arg0->f0F = 0;
        }
        break;
    case 2:
        temp_v0_2 = (s8)arg0->f0E;
        if (temp_v0_2 != 0) {
            arg0->f0E = (u8)(temp_v0_2 - 1);
            D_80137FB0 += 0x80;
        } else {
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    }
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x18) = 0x1000;
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    RotMatrixX((s32)(s16)D_80137FB0, temp_s0);
    ScaleMatrix(temp_s0, (VECTOR *)D_80137FA0);
}

void func_80127C28(u8 *arg0) {
    func_80031A4C(arg0);
}

/* The effect record func_80127C48 starts (PS1-layout, offsets in the comments): byte +1 is the effect's owner id, +8 the kind, +0x38 a position, +0x48 the word
 * func_800341BC writes its handle into. */
typedef struct {
    u8 pad0;
    u8 f01;       /* 0x01 */
    u8 pad02[6];
    u8 f08;       /* 0x08 */
    u8 pad09[0x2F];
    StgPos f38;   /* 0x38 */
    u32 f40;      /* 0x40 */
    u8 pad44[4];
    u32 f48;      /* 0x48 */
} St05Fx;
PS1_LAYOUT(St05Fx, 0x4C);
extern u32 D_80137658[];

/* Runs the kind handler D_80137658[+8] after func_80051B68(rec, 7, 0, 0), then starts the effect func_800341BC at the record's +0x38 position lowered by
 * 0x50 (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void func_80127C48(ObjHdr *h) {
    St05Fx *rec = (St05Fx *)h;
    StgPos p;

    func_80051B68((u8 *)rec, 7, 0, 0);
    PS1_FN(StgFn, D_80137658[rec->f08])((StgRec *)rec);
    p = rec->f38;
    p.y -= 0x50;
    func_800341BC((u8 *)&p, 0x64, 0, 0x8000, rec->f01, (u8 *)&rec->f48, 0x4000000, 0, 0x80);
    rec->f48 = 0;
}

/* The record func_80127D08 and func_80128B0C set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here). */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 pad0B;
    u8 f0C;
    s8 f0D;
    u8 pad0E;
    s8 f0F;
    u32 f10;      /* 0x10, the PS1 address of D_80137674 / D_801376B4 */
    u8 pad14[4];
    u32 m[8];     /* 0x18 */
    u8 pad38[6];
    s16 f3E;      /* 0x3E */
    u32 f40;      /* 0x40 */
    s32 f44;      /* 0x44 */
    u32 f48;      /* 0x48 */
    u32 f4C;      /* 0x4C */
} St05Orb;
PS1_LAYOUT(St05Orb, 0x50);

extern u8 D_80137674[];

/* The two set-ups view their StgRec parameter as the orb record through a macro, not a local: a pointer local changes the register allocation of the target (a second pseudo
 * for the same register). */
#define ORB ((St05Orb *)arg0)

/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the low two bits of +3, the colour 0x808080 at +0x40, the
 * table at +0x10 and the counter +8 up by one; on stage 0x105 the flags 0x681.. of the owner in +0xD decide: the first calls func_80031A4C, the second turns bit 1 of +0xC on and
 * moves +3 on by 4, the third sets bit 0 of +0xC. */
void func_80127D08(StgRec *arg0) {
    s32 pad[4]; /* unused: the original keeps 16 bytes of locals here (frame 0x30) */
    s32 t;

    ORB->f00 |= 6;
    func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((ORB->f03 & 3) << 10, (MATRIX *)ORB->m);
    ORB->f40 = 0x808080;
    ORB->f10 = PS1_A(D_80137674);
    ORB->f48 = 0;
    ORB->f4C = 0;
    ORB->f09 = 0;
    ORB->f0A = 0;
    ORB->f0C = 0;
    ORB->f0F = 0x28;
    ORB->f08 = ORB->f08 + 1;
    if (Game_stage == 0x105) {
        t = (s32)((u32)(s32)ORB->f0D << 2); /* the signed byte sign-extended, shifted unsigned (no left shift of a negative value) */
        if (func_8001DA58(t + 0x681) != 0) {
            func_80031A4C((u8 *)ORB);
            return;
        }
        if (func_8001DA58(t + 0x682) != 0) {
            ORB->f0C |= 2;
            ORB->f03 += 4;
            func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
            return;
        }
        if (func_8001DA58(t + 0x683) != 0) {
            ORB->f0C |= 1;
        }
    }
}

u8 func_80128930(StgRec *, StgRec *);
s32 func_8012897C(StgRec *);

/* The word at +0x48 (the s16 pair f48/f4A read together; PS1-layout, taken from the whole record's bytes, not from the two-byte field). */
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))

/* A stage object's hit test: when func_80128930 reports the player (D_800B51B0) in reach, func_8012897C may advance the state (+8); then the word at +0x48 with bit 29 set
 * sets the mode +9 = 3 and +0xA = 0 and advances +8, and with bit 31 set (a negative word) the mode +9 = 3, +0xA = 0x1E, bit 3 of +0xC and advances +8. */
void func_80127E64(StgRec *arg0) {
    if (func_80128930(arg0, (StgRec *)D_800B51B0) != 0) {
        if (func_8012897C(arg0) != 0) {
            arg0->f08 = arg0->f08 + 1;
        }
        if ((W48(arg0) & 0x20000000) != 0) {
            arg0->f09 = 3;
            arg0->state = 0;
            arg0->f08 = arg0->f08 + 1;
        }
    }
    if (W48(arg0) < 0) {
        arg0->f09 = 3;
        arg0->state = 0x1E;
        arg0->f0C |= 8;
        arg0->f08++;
    }
}

extern u32 D_80137664[];

void func_80127F1C(StgRec *arg0) {
    PS1_FN(StgFn, D_80137664[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80127F58);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801280A8);

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_801283B0);

/* Is the player (arg1, a record with the same layout) within reach of the stage object arg0's position (+0x38) in the direction its byte +3 gives (func_80031EF0, limits 0x1FF)? */
u8 func_80128930(StgRec *arg0, StgRec *pl) {
    return func_80031EF0((SVECTOR *)&arg0->f38, ((arg0->f03 << 10) - 0x400) & 0xC00, 0x1FF, (SVECTOR *)&pl->pos, pl->f56, 0x1FF);
}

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

extern u8 D_801376B4[];

/* Sets up the record like func_80127D08 (bits 1 and 2 of the first byte, the bank wrapper on +3, the identity matrix turned about Y by +0xF, the colour 0x808080, the table at
 * +0x10, the counter +8 up by one), but first, when +3 is zero, moves the halfword +0x3E into the word +0x44 and clears it. */
void func_80128B0C(StgRec *arg0) {
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */
    s32 h;

    ORB->f00 |= 6;
    if (ORB->f03 == 0) {
        h = ORB->f3E;
        ORB->f3E = 0;
        ORB->f44 = h;
    }
    func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((s32)((u32)(s32)ORB->f0F << 6), (MATRIX *)ORB->m);
    ORB->f40 = 0x808080;
    ORB->f10 = PS1_A(D_801376B4);
    ORB->f48 = 0;
    ORB->f4C = 0;
    ORB->f08 = ORB->f08 + 1;
}
#undef ORB

extern u32 D_8013769C[];

/* The twin of func_80127C48 for the stage object whose kind is the byte +3: runs the handler D_8013769C[+3], then, unless the kind is 2, func_80051B68(rec, 7, 0, 0) and starts the effect
 * func_800341BC at the record's +0x38 position lowered by 0x2D (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void func_80128BBC(StgRec *arg0) {
    StgPos p;

    PS1_FN(StgFn, D_8013769C[arg0->f03])(arg0);
    if (arg0->f03 != 2) {
        func_80051B68((u8 *)arg0, 7, 0, 0);
        p = arg0->f38;
        p.y -= 0x2D;
        func_800341BC((u8 *)&p, 0x28, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x4000000, 0, 0x80);
        W48(arg0) = 0;
    }
}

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

s32 func_801294C8(StgRec *);
void func_8012916C(StgRec *);

/* A stage object's state 0 of its kind-8 table: the player's grab target (D_800B5334) being this object sets mode 1 and clears +0xA; otherwise the word at +0x48 with bit 29
 * set picks mode 2 when func_801294C8 says so, else func_8012916C and the effect 0x13D at the position (+0x38); a negative word sets mode 0 and advances +8. */
void func_80128D44(StgRec *arg0) {
    s32 w;

    if (D_800B5334 == PS1_A(arg0)) {
        arg0->f09 = 1;
        arg0->state = 0;
        return;
    }
    w = W48(arg0);
    if ((w & 0x20000000) != 0) {
        if ((u8)func_801294C8(arg0) != 0) {
            arg0->f09 = 2;
            return;
        }
        func_8012916C(arg0);
        func_8001A050(0x13D, &arg0->f38);
        return;
    }
    if (w < 0) {
        arg0->f09 = 0;
        arg0->f08 = arg0->f08 + 1;
    }
}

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

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_8012AA30(StgRec *arg0) {
    u8 *pl = D_800B51B0;

    if (func_8001DA58(0x670) == 0) {
        if (arg0->f0D != 0) {
            arg0->f0D = arg0->f0D - 1;
        } else if (arg0->f0C == 0) {
            arg0->f09 = 0;
            arg0->f08 += 1;
            func_8001DA8C(0x670);
            return;
        } else {
            arg0->f0C = arg0->f0C - 1;
            arg0->f0D = 0x3C;
        }
    }
    if (PS1_P(StgRec, *(u32 *)&pl[0x184]) == arg0) {
        arg0->f09 = 0xA;
        arg0->f08 += 1;
        func_8001DA8C(0x670);
        return;
    }
    func_800341BC((u8 *)arg0 + 0x38, 0x28, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
}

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

extern u8 D_800B51B9;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern u16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55F0;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_80137A10[];
extern u8 D_80137A12[];
extern u8 D_80137A14[];

void func_8012B680(StgRec *arg0) {
    u16 temp_a1;
    u16 temp_v1;
    u16 temp_v0;

    *(u8 *)&D_800B51B8 = 3;
    D_800B51B9 = 1;
    D_800B526D |= 0x10;
    temp_a1 = *(u16 *)(D_80137A10 + (s8)arg0->f0F * 0x34);
    D_800B55EA = -1;
    D_800B55E8 = temp_a1;
    temp_v1 = *(u16 *)(D_80137A12 + (s8)arg0->f0F * 0x34);
    D_800B55D8 = (s32)((u32)temp_a1 << 0x10);
    D_800B55DC = 0xFFFF0000;
    D_800B55F0 = 0;
    D_800B55EC = (s16) temp_v1;
    D_800B55E0 = (s32)((u32)temp_v1 << 0x10);
    temp_v0 = *(u16 *)(D_80137A14 + (s8)arg0->f0F * 0x34);
    D_800B55F4 = 0;
    D_800B55F8 = 0;
    D_800B55F2 = temp_v0;
}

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

void func_8001D854(u8);
void func_8012BB3C(void);
extern u8 D_80098788;
extern s16 D_80098A72;
extern s16 D_800AD146;

void func_8012BBF8(StgRec *arg0) {
    switch (arg0->f09) {
    case 0:
        func_8001D854(0x10);
        func_8001DA8C(0x7E0);
        func_8012BB3C();
        arg0->f09 = (u8) (arg0->f09 + 1);
        return;
    case 1:
        if (func_80042238(D_800B51B0) != 0) {
            arg0->f09 = (u8) (arg0->f09 + 1);
        }
        return;
    case 2:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            D_800AD146 = 0x50;
            func_8001A008(0x1D, 1, 0);
            func_80053A08(0, 0x2F);
            arg0->f09 = (u8) (arg0->f09 + 1);
        }
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f0E = 0;
            arg0->f09 = 0;
            arg0->f08 = (u8) (arg0->f08 + 1);
        }
        return;
    }
}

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

void func_8005C230(s32);
extern u32 D_80137A98[];

void func_8012C9EC(StgRec *arg0) {
    PS1_FN(StgFn, D_80137A98[arg0->f09])(arg0);
    func_8005C230(*(s32 *)&arg0->f48); /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_8012CA40);

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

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
