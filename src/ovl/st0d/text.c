#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"

void func_8001DEE4(void);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_8010C7D8;
extern StgEnt8 D_8010C7E0[];

s16 func_80107CE4(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80017C30(u32);
s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32);
void func_8001E390(s32);

extern u8 D_8010BC98[];
extern u8 D_8010BDF0[];
extern u8 D_8010BE2C[];
extern u8 D_8010BEC4[];
extern u8 D_8010BF1C[];
extern u8 D_8010BF30[];
void func_80100184(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010BC98);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010BDF0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010BE2C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010BEC4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010BF1C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010BF30);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801001EC);

void func_80100358(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_8010C7D8, (u8 *)&D_8010C7E0[D_800C1B62]);
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u32 D_8010C3FC[];
extern u8 D_800989F8[];
void func_801003A4(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8010C3FC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801003F8);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100454);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801004D8);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100534);

void func_8001DCD0(u32 arg0);
void func_8001DF10(void *);
void func_80100BA4(s32);
void func_80100D54(s8, s8);
extern s32 D_8010C780;
extern u32 D_80098A58;

void func_801005B8(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(&D_8010C780);
        func_80100BA4(1);
        arg0->f04++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000) && func_8001DA58(0x606) != 0) {
            func_8001DCD0(0x606);
            func_80100D54(0xD, 4);
            arg0->f04++;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100668);

void func_801006EC(StgRec *arg0) {
    if (func_8001DA58(0x11) == 0) {
        func_8001DA8C(0x11);
        func_8001DDE4(0x20);
        func_8001E390(0x2EA);
    }
}

extern u32 D_8010C788[2]; /* a scene descriptor: the count word, the PS1 address word */

void func_8010072C(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        func_8001DF10(D_8010C788);
        func_80100BA4(2);
        arg0->f04 = 1;
        return;
    case 1:
        if (func_8001DA58(0x605U) != 0) {
            func_8001DDE4(0x22);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801007B0);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100834);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100890);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801008E4);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100940);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100994);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801009F0);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100A44);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100AA0);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100AF4);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100B50);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100BA4);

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

void func_80100D54(s8 arg0, s8 arg1) {
    D_800C356C = 2;
    D_800C356E = arg0;
    D_800C356F = arg1;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xA;
    D_800C3570 = 2;
}

extern u32 D_8010C840[];

void func_80100DB4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010C840[arg0->f04])(arg0);
}

void Cd_enqueue_4_id(u32);
void func_8001D854(u8);
void func_8001E6C0(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_80042238(u8 *);
extern u32 D_800BC7F0;
extern u8 D_8010C84C[0x28]; /* two 0x14-byte scene records */
extern s32 D_8010C8B0[0x13]; /* the script words */
extern u32 D_8010C8FC[4]; /* the handler table */
extern s8 D_800B51B8;
extern u8 D_800B51B9;
u8 *func_8001EAE8(u8 *arg0);

void func_80100DF0(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->f05;
    switch (temp_v1) {
    case 0:
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_8010C8B0);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_8010C8FC);
        *(u32 *)&arg0->f0C = 0; /* PS1-layout */
        func_8001EAE8(D_8010C84C);
        func_8001EAE8(D_8010C84C + 0x14);
        func_8001D854(0x10);
        arg0->f05 = (u8)(arg0->f05 + 1);
        /* fallthrough */
    case 1:
        if (func_80042238(D_800B51B0) != 0) {
            D_800B51B8 = 3;
            D_800B51B9 = 0;
            D_800B51B0[0] &= 0xFD;
            arg0->state = 0;
            Cd_enqueue_4_id(0x20000012);
            arg0->f05 = 0U;
            arg0->f04 = (u8)(arg0->f04 + 1);
        }
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100F00);

void Cd_enqueue_2(s32, s32, s32);
void func_8001D974(void);
void func_8002EE90(s32 a, s32 b);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
extern s8 D_800A395C;

void func_80101034(StgRec *arg0) {
    s8 *temp_s1;
    u8 temp_v1;

    temp_v1 = arg0->f05;
    switch (temp_v1) {
    case 0:
        func_8002EE90(0x56, 0x80);
        func_8003697C();
        Cd_enqueue_2(0, 1, 0);
        arg0->f05 = (u8)(arg0->f05 + 1);
        break;
    case 1:
        temp_s1 = &D_800C356C;
        if (*temp_s1 == 2) {
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            func_8001D974();
            arg0->f00 = 0;
            *temp_s1 = (u8)*temp_s1 + 1;
        }
        break;
    }
}

void func_80101110(void) {}

void func_80101548(s32, s32);

void func_80101118(StgRec *arg0) {
    StgRec *t;

    if (arg0->f10 == 0) {
        t = PS1_P(StgRec, arg0->f24);
        t->pos.x = 0xAE;
        t->pos.y = -0x18A;
        t->pos.z = -0x105;
        ((StgPos32 *)((u8 *)t + 0x1C))->x = 0xAE0000; /* PS1-layout: the 16.16 position at +0x1C */
        ((StgPos32 *)((u8 *)t + 0x1C))->y = 0xFE760000;
        ((StgPos32 *)((u8 *)t + 0x1C))->z = 0xFEFB0000;
        t->f56 = 0x400;
        t = PS1_P(StgRec, arg0->f28);
        t->pos.x = 0x56;
        t->pos.y = -0x1DD;
        t->pos.z = -0x14B;
        ((StgPos32 *)((u8 *)t + 0x1C))->x = 0x560000;
        ((StgPos32 *)((u8 *)t + 0x1C))->y = 0xFE230000;
        ((StgPos32 *)((u8 *)t + 0x1C))->z = 0xFEB50000;
        t->f56 = 0x400;
        func_80101548(0, 2);
    }
}

void func_801011BC(void) {}

void func_801011C4(void) {}

extern u8 D_8010C874;
extern u8 D_8010C89C;
u8 *func_8001EAE8(u8 *arg0);

void func_801011CC(StgRec *arg0) {
    StgRec *t;

    if (arg0->f10 == 0) {
        t = PS1_P(StgRec, arg0->f24);
        t->pos.x = 0x84;
        t->pos.y = -0x1DD;
        t->pos.z = -0x104;
        ((StgPos32 *)((u8 *)t + 0x1C))->x = 0x840000; /* PS1-layout: the 16.16 position at +0x1C */
        ((StgPos32 *)((u8 *)t + 0x1C))->y = 0xFE230000;
        ((StgPos32 *)((u8 *)t + 0x1C))->z = 0xFEFC0000;
        t->f56 = 0x5C7;
        func_8001EAE8(&D_8010C874);
    }
    if (arg0->f10 == 0x5A) {
        func_8001EAE8(&D_8010C89C);
    }
}

void func_80101268(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f34));
    }
}

void func_8010129C(StgRec *arg0) {
    if (arg0->f10 == 0x1E) {
        arg0->state = (u8)(arg0->state | 0x80);
        func_80017C30(0xA);
    }
}

u8 *func_8001EAE8(u8 *arg0);
extern s16 D_80098A72;
extern s32 D_8010C888;

void func_801012DC(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8001EAE8((u8 *)&D_8010C888);
        func_80017C30(2U);
    }
    if (D_80098A72 == 0) {
        arg0->state = (u8)(arg0->state & 0x7F);
    }
}

void func_800318D8(u8 *rec);

void func_8010134C(StgRec *arg0) {
    StgRec *t;

    if (arg0->f10 == 0) {
        t = PS1_P(StgRec, arg0->f24);
        t->pos.x = 0x30;
        t->pos.z = -0x122;
        t->f1C = 0x300000;
        t->f24 = 0xFEDE0000;
        t->pos.y = -0x1DD;
        t->f20 = 0xFE230000;
        t->f56 = 0x4E3;
        t = PS1_P(StgRec, arg0->f28);
        t->pos.y = -0x17D;
        t->pos.z = -0xA0;
        t->f20 = 0xFE830000;
        t->f24 = 0xFF600000;
        t->pos.x = 0;
        t->f1C = 0;
        t->f56 = 0xC00;
        t = PS1_P(StgRec, arg0->f2C);
        t->pos.x = -0x16;
        t->pos.z = -0x14C;
        t->f1C = 0xFFEA0000;
        t->f24 = 0xFEB40000;
        t->pos.y = -0x1DD;
        t->f20 = 0xFE230000;
        t->f56 = 0x7D0;
        func_800318D8(PS1_P(u8, arg0->f30));
    }
    if (arg0->f10 == 0x82) {
        t = PS1_P(StgRec, arg0->f28);
        t->pos.y = -0x1DD;
        t->pos.z = -0x7A;
        t->f20 = 0xFE230000;
        t->pos.x = 0;
        t->f1C = 0;
        t->f24 = 0xFF860000;
        t->f56 = 0;
    }
}

void func_8010146C(StgRec *arg0) {
    u8 *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(u8, arg0->f28);
        *temp_v1 &= 0xFD;
        PS1_P(StgRec, arg0->f2C)->f56 = 0x872;
    }
}

void func_801014A8(StgRec *arg0) {
    u8 *temp_v1;
    u8 *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(u8, arg0->f28);
        *temp_v1 |= 2;
        temp_v1_2 = PS1_P(u8, arg0->f2C);
        *temp_v1_2 &= 0xFD;
    }
}

void func_80101548(s32, s32);

void func_801014F0(StgRec *arg0) {
    u8 *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(u8, arg0->f28);
        *temp_v1 &= 0xFD;
    }
    if (arg0->f10 == 0x3C) {
        func_80101548(2, 0);
    }
}

/* The request record at D_800C3558 (PS1-layout, the same bytes as main's Stg_req in game_800485E4.c). */
typedef struct {
    s16 pos[4];  /* 0x00 */
    s16 dst[4];  /* 0x08, D_800C3560 */
    u16 h10;     /* 0x10 */
    u16 ang;     /* 0x12, D_800C356A */
    s8 mode;     /* 0x14, D_800C356C */
    s8 b15;      /* 0x15, D_800C356D */
    u8 b16;      /* 0x16, D_800C356E */
    u8 b17;      /* 0x17, D_800C356F */
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St0dReq;

extern u8 D_800C3558[];

void func_80101548(s32 arg0, s32 arg1) {
    St0dReq *req = (St0dReq *)D_800C3558;

    switch (arg0) {
    case 0:
        D_800C356C = -1;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        break;
    case 1:
        D_800C356C = 1;
        D_800C3571 = 8;
        D_800C3570 = 2;
        break;
    case 2:
        D_800C356C = 1;
        D_800C3571 = 0xA;
        D_800C3570 = 2;
        break;
    }
    req->b16 = 0xD;
    req->dst[0] = 0x708;
    req->dst[1] = -0x81;
    req->b17 = arg1;
    req->dst[2] = -0x28;
    req->ang = 0;
    req->b15 = 0;
}

extern u32 D_8010CF54[];

void func_80101608(StgRec *arg0) {
    PS1_FN(StgFn, D_8010CF54[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80101644);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801019B4);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80101A60);

void func_80101BE0(void) {}

extern s32 D_8010CF74;
void func_80101E04(s8 arg0);

void func_80101BE8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_800B51B0[0] &= 0xFD;
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80031824(PS1_P(u8, arg0->f30));
        func_8001EAE8((u8 *)&D_8010CF74);
        func_80101E04(3);
    }
}

void func_8003187C(u8 *);

extern u8 D_8010CFB0[];
extern u8 D_8010CFD8[];

void func_80101C64(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_800B51B0[0] |= 2;
        func_8003187C(PS1_P(u8, arg0->f28));
        func_8001EAE8(D_8010CFB0);
        func_8001EAE8(D_8010CFB0 + 0x14);
        PS1_P(StgRec, arg0->f24)->f09 = 1;
        func_80101E04(5);
    } else if (arg0->f10 == 0x5A) {
        func_8001EAE8(D_8010CFD8);
        func_8001EAE8(D_8010CFD8 + 0x14);
    } else if (arg0->f10 == 0xFE) {
        arg0->state |= 0x80;
        func_80017C30(0xA);
    }
}

extern u8 D_8010CFB0[];
extern u8 D_8010CFD8[];

void func_80101D3C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_800B51B0[0] |= 2;
        func_8001EAE8(D_8010CFB0);
        func_8001EAE8(D_8010CFB0 + 0x14);
        PS1_P(u8, arg0->f24)[9] = 1;
        func_80101E04(5);
    } else if (arg0->f10 == 0x5A) {
        func_8001EAE8(D_8010CFD8);
        func_8001EAE8(D_8010CFD8 + 0x14);
    } else if (arg0->f10 == 0xDD) {
        arg0->state |= 0x80;
        func_80017C30(0xA);
    }
}

void func_80101E04(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 0xD;
    D_800C3560 = 0x700;
    D_800C3562 = -0x25C;
    D_800C3564 = -0x4AA;
    D_800C356F = arg0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern u8 D_800B526D;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 D_800B55F0;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_800B55F8;

void func_80101E74(void) {
    u8 flags;

    flags = D_800B526D;
    D_800B51B8 = 3;
    D_800B51B9 = 1;
    D_800B55E8 = -0x19F;
    D_800B55EA = -0x81;
    D_800B55EC = -0xED;
    D_800B55D8 = 0xFE610000;
    D_800B55DC = 0xFF7F0000;
    D_800B55E0 = 0xFF130000;
    D_800B55F0 = 0;
    D_800B55F2 = 0x400;
    D_800B55F4 = 0;
    D_800B55F8 = 0;
    D_800B526D = flags | 0x10;
}

u8 *func_80031418(void);
extern s32 D_800BC740;
extern s32 D_800BC744;
extern s32 D_800BC748;
extern s32 D_800BC770;
extern s32 D_800BC774;
extern s32 D_800BC778;

void func_80101F14(StgRec *arg0) {
    u8 *p;

    switch (arg0->f04) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_80017C30(9U);
            arg0->f04 = arg0->f04 + 1;
        }
        break;
    case 1:
        if (D_80098A72 == 0) {
            p = func_80031418();
            if (p != NULL) {
                p[0] = 1;
                p[2] = 0x55;
            }
            func_80101E74();
            func_8001E6C0(0, 0, 0);
            D_800BC740 = 0xFE610000;
            D_800BC744 = 0xFEE90000;
            D_800BC748 = 0xFF130000;
            D_800BC770 = 0x0C000000;
            D_800BC774 = 0x01500000;
            D_800BC778 = 0x02000000;
            func_80017C30(1U);
            arg0->f04 = arg0->f04 + 1;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            arg0->f04 = arg0->f04 + 1;
        }
        break;
    }
}

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8010288C(u8 *, void *);
extern u32 D_8010D440[];
extern u8 D_800C4C48[];
typedef void StgFnInit(StgRec *, s32, StgInitA *);

void func_80102068(ObjHdr *h) {
    u8 temp_a1;
    StgInitA *temp_s0;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->fAD = (u8)((StgRec *)h)->fAC;
    temp_s0 = (StgInitA *)((u8 *)h + 0x4E0); /* PS1-layout: sub-record at +0x4E0 */
    PS1_FN(StgFnInit, D_8010D440[((StgRec *)h)->f08])((StgRec *)h, (s32)PS1_A(D_800C4C48), temp_s0);
    func_8010288C((u8 *)h, temp_s0);
    temp_a1 = (u8)((StgRec *)h)->fAC;
    if (temp_a1 != ((StgRec *)h)->fAD) {
        func_800322A8((u8 *)h, (s32)temp_a1, (s32)*(s16 *)((u8 *)h + 0x4E2) /* PS1-layout */);
        return;
    }
    func_80032488(h);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);

void func_8010283C(void *arg0, StgInitA *arg1, s32 arg2);
void func_80102864(void *arg0, StgInitB *arg1, s32 arg2);

void func_80102168(StgRec *arg0, s32 arg1, StgInitA *arg2) {
    arg0->f00 = (u8)(arg0->f00 | 2);
    func_8002F9C4((u8 *)arg0, (u8 *)0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: one word over f15C and f15E */
    arg0->f15E = 0x4210;
    arg0->fAC = 0x10;
    arg0->f78 = 0;
    arg0->fAD = 0xFF;
    *(u16 *)&arg2->pad0[2] = 0; /* PS1-layout: a halfword of the entry at +2 */
    func_8010283C(arg0, arg2, 0);
    func_80102864(arg0, (StgInitB *)arg2, 0);
    arg0->f09 = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80102210);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80102628);

extern u32 D_8010D570[];
void func_8010283C(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8010D570[arg2];
}

extern u32 D_8010D5A8[];
void func_80102864(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8010D5A8[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010288C);

void func_801036E0(u8 *, void *);
extern u32 D_8010D5D8[];

typedef void StgFn3(StgRec *, s32 *, u8 *);

void func_801029D4(ObjHdr *h) {
    u8 temp_a1;
    u8 *temp_s0;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->fAD = (u8)((StgRec *)h)->fAC;
    temp_s0 = (u8 *)h + 0x4E0; /* PS1-layout: sub-record at +0x4E0 */
    PS1_FN(StgFn3, D_8010D5D8[((StgRec *)h)->f03])((StgRec *)h, (s32 *)D_800C4C48, temp_s0);
    func_801036E0((u8 *)h, temp_s0);
    temp_a1 = (u8)((StgRec *)h)->fAC;
    if (temp_a1 != ((StgRec *)h)->fAD) {
        func_800322A8((u8 *)h, (s32)temp_a1, (s32)*(s16 *)((u8 *)h + 0x4E2) /* PS1-layout */);
        return;
    }
    func_80032488(h);
}

extern u32 D_8010D5E0[];
void func_80102AD4(StgRec *arg0, s32 *arg1, u8 *arg2) {
    PS1_FN(StgFn2, D_8010D5E0[arg0->f08])(arg0, (s32 *)D_800C4C48);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80102B14);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80102C00);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80102F88);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80103474);

extern u32 D_8010D714[];
void func_80103690(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8010D714[arg2];
}

extern u32 D_8010D748[];
void func_801036B8(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8010D748[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801036E0);

void func_8010390C(StgRec *, s32, StgInitA *);
void func_80103CB8(StgRec *, StgInitA *);

void func_80103828(ObjHdr *h) {
    StgInitA *temp_s0;
    u8 temp_a1;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->fAD = (u8)((StgRec *)h)->fAC;
    temp_s0 = (StgInitA *)((u8 *)h + 0x4E0); /* PS1-layout: sub-record at +0x4E0 */
    func_8010390C((StgRec *)h, (s32)PS1_A(D_800C4C48), temp_s0);
    func_80103CB8((StgRec *)h, temp_s0);
    temp_a1 = (u8)((StgRec *)h)->fAC;
    if (temp_a1 != ((StgRec *)h)->fAD) {
        func_800322A8((u8 *)h, (s32)temp_a1, 0);
        return;
    }
    func_80032488(h);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010390C);

extern u32 D_8010D7B8[];
void func_80103C90(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8010D7B8[arg2];
}

void func_8002D320(u32 arg0, u32 arg1, s32 arg2);
s32 func_8002D404(u32 arg0, s32 arg1, s32 arg2, u32 arg3);

void func_80103CB8(StgRec *arg0, StgInitA *arg1) {
    s8 idx;
    s8 next;
    u8 b;

    idx = (s8)arg1->fE;
    next = (s8)PS1_P(u8, arg1->f04)[idx + 1];
    if (next != 0x7E) {
        if (next == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    b = PS1_P(u8, arg1->f04)[(s8)arg1->fE];
    arg1->fC = b;
    if ((s8)b != arg1->fD) {
        func_8002D320(arg0->f88, 0xC000B, func_8002D404((s8)b, 0x1F, 0x21, 8));
    }
    arg1->fD = (s8)arg1->fC;
}

extern u32 D_8010DBCC[];
/* ObjCallR handler (objhdr.h): no result. */
void func_80103D74(ObjHdr *h) {
    PS1_FN(StgFn2, D_8010DBCC[((StgRec *)h)->f03])((StgRec *)h, (s32 *)((u8 *)(StgRec *)h + 0xCC));
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern VECTOR D_801000F0;
extern u32 D_8010DBE0[];

void func_80103DB0(StgRec *arg0, s32 *arg1) {
    StgMove *m = (StgMove *)arg0;
    VECTOR sp10;
    MATRIX *temp_s1;

    sp10 = D_801000F0;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFn2, D_8010DBE0[arg0->f08])(arg0, arg1);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&m->rot, temp_s1);
    ScaleMatrix(temp_s1, &sp10);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    func_80051B68((u8 *)arg0, 1, -1, 0U);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80103EDC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80103FF4);

void func_8010494C(StgRec *arg0, s32 *arg1);
extern u32 D_8010DBE8[];

void func_80104184(StgRec *arg0, s32 *arg1) {
    StgMove *m = (StgMove *)arg0;
    VECTOR sp10;
    MATRIX *temp_s1;
    s32 *temp_s2;

    sp10 = D_801000F0;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    temp_s2 = (s32 *)((u8 *)arg0 + 0xCC);
    PS1_FN(StgFn2, D_8010DBE8[arg0->f08])(arg0, temp_s2);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&m->rot, temp_s1);
    ScaleMatrix(temp_s1, &sp10);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    func_80051B68((u8 *)arg0, 1, -1, 0U);
    func_8010494C(arg0, temp_s2);
    *(u32 *)&arg0->fBC = 0; /* PS1-layout */
    arg0->fC4 = 0;
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801042D0);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104444);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104800);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010494C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104A48);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104BE0);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104C9C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104F40);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80105058);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801050E8);

void func_801053C4(void) {}

extern u32 D_8010E1E4[];

void func_801053CC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E1E4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80105408);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801055C8);

void func_80105784(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8010E214[];

void func_801057A4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E214[arg0->state])(arg0);
}

extern u8 D_8010E224[][16];
s32 func_80107C94(s32);
void func_801057E0(StgRec *arg0) {
    u8 *row = D_8010E224[arg0->f0E & 3];

    arg0->fAC = func_80107C94(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80107BF4(s32);

void func_80105850(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80107BF4(arg0->f02);
        arg0->state++;
    }
}

void func_801058C4(StgRec *arg0) {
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

void func_8010592C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010E264[];

void func_80105948(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E264[arg0->state])(arg0);
}

s16 func_80107CE4(StgRec *, s32);

void func_80105984(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80107CE4(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8010E2D0[][16];
extern u8 D_8010E290[];
s32 func_80107CA4(u8);
extern u8 D_8010E2F0[];
void func_801059DC(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010E2D0[0];
    u8 *idx = D_8010E290 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80107CA4(arg0->f02);
        arg0->f44 = func_80107CE4(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80107C94(arg0->f02);
        row = D_8010E2D0[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80107CA4(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8010E2F0;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_80107D34(StgRec *, s32, s32);
void func_80105B40(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80107D34(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80107C94(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80105C24(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80105C4C(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80105CC8(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80107C94(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80107BF4(s32);

void func_80105D44(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80107BF4(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80107CA4(u8);
void func_80105DA8(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80107C94(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80107CA4(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80105E90(StgRec *arg0) {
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

u8 func_80107D34(StgRec *, s32, s32);
s32 func_80107CA4(u8);
void func_80105F4C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80107D34(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80107CA4(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80107CA4(u8);

void func_80105FF0(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80107CA4(arg0->f02);
    }
}

extern u32 D_8010E300[];

void func_80106034(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E300[arg0->state])(arg0);
}

void func_80106070(StgRec *arg0) {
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

extern u8 D_8010E32C[][16];
extern u8 D_8010E31C[];
void func_801060A4(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010E32C[0];
    u8 sel = D_8010E31C[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80107CE4(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80107CE4(arg0, 1);
            arg0->fAC = func_80107CA4(arg0->f02);
        }
        row = D_8010E32C[0];
        break;
    case 1:
        arg0->fAC = func_80107C94(arg0->f02);
        row = D_8010E32C[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80107CA4(arg0->f02);
        row = D_8010E32C[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80106210);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801063E4);

void func_80106514(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010653C(StgRec *arg0) {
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

u8 func_80107D34(StgRec *, s32, s32);
void func_801065E4(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80107D34(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80107CA4(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8010E35C[];

void func_80106670(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E35C[arg0->state])(arg0);
}

void func_801066AC(StgRec *arg0) {
    arg0->f44 = func_80107CE4(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80106708);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80106930);

void func_80106AD0(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80106AF8(StgRec *arg0) {
    if (func_80107D34(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80107C94(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80106BA0(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80106C04(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80107CA4(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8010E3C8[];

void func_80106C54(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E3C8[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80106C90(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80107C94(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80106D7C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80107BF4(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80107C94(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_80106E50(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80107C94(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80107C94(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80106EF4);

u8 func_80106EF4(StgRec *);
void func_80106F78(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80106EF4(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010E3D8[];

void func_8010703C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E3D8[arg0->sub.cnt])(arg0);
}

void func_80107078(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80107C94(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80107164(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80107BF4(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80107C94(arg0->f02);
    }
}

void func_80107238(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80106EF4(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010E3E4[];

void func_801072FC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E3E4[arg0->sub.cnt])(arg0);
}

void func_80107338(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80107D34(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80107C94(arg0->f02);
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

void func_8010748C(StgRec *arg0) {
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

s32 func_80107C94(s32);

void func_801074DC(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80107C94(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8010E3FC[];

void func_80107540(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E3FC[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010757C);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_801076DC(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80107764(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80107C94(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_8010781C(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80107874(StgRec *arg0) {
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

extern u32 D_8010E410[];

void func_80107948(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E410[arg0->sub.cnt])(arg0);
}

void func_80107984(StgRec *arg0) {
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

void func_80107A6C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80107AEC(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80107C94(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80107B8C(StgRec *arg0) {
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

s32 func_80107BF4(s32 arg0) {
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

s32 func_80107C94(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80107CA4(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8010E168[];

s16 func_80107CE4(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8010E168[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80107D34);

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_80107EF8(void *, void *);
void func_80108040(void *, void *);

void func_80107DDC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;
    u8 temp_a1;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    arg0->fAD = arg0->fAC;
    if (arg0->f08 == 0) {
        func_80107EF8(arg0, (u8 *)arg0 + 0x348);
    } else {
        func_80108040(arg0, (u8 *)arg0 + 0x348);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
        return;
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80107EF8);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108040);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108468);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801085AC);

void func_80108758(StgRec89 *arg0, s32 arg1) {
    arg0->f89 = arg1 & 0x3F;
}

extern u32 D_8010E490[];
void func_80108764(StgRec *arg0) {
    PS1_FN(StgFn2, D_8010E490[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801087A0);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801088C8);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108A8C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108C48);

extern u32 D_8010E4A0[];
extern u32 D_8010E4B4[];

typedef void StgFnRecPos(StgRec *, StgPos *);
typedef void StgFnPosS32(StgPos *, s32);

void func_80108D10(StgRec *arg0, s32 arg1, s32 arg2) {
    StgPos *pos;

    /* PS1-layout: the position array of the record (rows of 0x80 bytes, entries of 0x10), indexed from the record's pos */
    pos = PS1_P(StgPos, PS1_A(&arg0->pos) + ((arg1 & 0xFF) << 7) + ((arg2 & 0xFF) << 4));
    PS1_FN(StgFnRecPos, D_8010E4A0[(s8)arg0->f00])(arg0, pos);
    if (((s32)arg0->f01 >> (arg1 & 0xFF)) & 1) {
        PS1_FN(StgFnPosS32, D_8010E4B4[(s8)arg0->f0B])(pos, arg0->f10);
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108DBC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108EC4);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80108FEC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109114);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109204);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109324);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_801093C8);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109498);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010957C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010964C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109714);

void func_80109834(ObjHdr *h) {
    u8 temp_a1;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->fAD = (u8)((StgRec *)h)->fAC;
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 = (u8)(((StgRec *)h)->f00 | 2);
        func_8002F9C4((u8 *)h, (u8 *)0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->fAC = 0;
        ((StgRec *)h)->fAD = 0xFF;
        ((StgRec *)h)->f08 = (u8)(((StgRec *)h)->f08 + 1);
    }
    temp_a1 = (u8)((StgRec *)h)->fAC;
    if (temp_a1 != ((StgRec *)h)->fAD) {
        func_800322A8((u8 *)h, (s32)temp_a1, 0);
        return;
    }
    func_80032488(h);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109944);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109A38);

extern u32 D_8010E4D4[];

void func_80109BB0(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E4D4[arg0->f08])(arg0);
}

extern u32 D_8010E7A4[];

void func_80109BEC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E7A4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109C28);

s32 func_80109F20(void);
void func_800319F4(u8 *);
void func_80109D2C(StgRec *);
void func_80109CC4(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80109F20()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80109D2C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109D2C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80109F20);

extern u32 D_8011244C[];

void func_80109FD4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011244C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A010);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A0C0);

void func_80031A4C(u8 *);
void func_8010A190(StgRec *arg0) {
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

extern u32 D_80112464[];

void func_8010A20C(StgRec *arg0) {
    PS1_FN(StgFn, D_80112464[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A248);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A2EC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A4CC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A670);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A748);

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_80031A4C(u8 *rec);
void func_8010AA54(StgRec *);
extern s16 D_8011247C[];

void func_8010A7D4(StgRec *arg0) {
    StgRec *temp_s2;
    u8 *temp_s0;
    u8 *temp_s0_2;
    u16 temp_a0;
    s32 temp_v1;

    temp_s2 = PS1_P(StgRec, *(u32 *)&arg0->f44);
    switch (arg0->f09) {
    case 0:
        *(s32 *)&arg0->f4C = 0x200000;
        arg0->f09 = 1;
        *(s32 *)&arg0->f48 = (s32)((u32)arg0->f38.y << 0x10);
        /* fallthrough */
    case 1:
        if ((*(u32 *)&temp_s2->f0C & 0xFFFF00) == 0x100100) {
            func_8010AA54(temp_s2);
        }
        arg0->f09 = (u8)(arg0->f09 + 1);
        /* fallthrough */
    case 2:
        temp_v1 = (s16)((u16)temp_s2->f38.y - 0x50);
        *(s32 *)&arg0->f48 = *(s32 *)&arg0->f48 - *(s32 *)&arg0->f4C;
        temp_a0 = arg0->f4A;
        arg0->f38.y = (s16)temp_a0;
        *(s32 *)&arg0->f4C = *(s32 *)&arg0->f4C + 0xFFFC0000;
        if (temp_v1 < (s16)temp_a0) {
            temp_s2->f03 = 0;
            temp_s2->f08 = 1;
            temp_s2->f09 = 0;
            *(s32 *)&temp_s2->f48 = 0;
            *(s32 *)&temp_s2->f4C = 0;
            func_8002F9C4((u8 *)temp_s2, (u8 *)temp_s2 + 3);
            temp_s0 = (u8 *)temp_s2 + 0x18; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x18) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x1C) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x20) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x24) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x28) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x2C) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x30) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            *(u32 *)((u8 *)temp_s2 + 0x34) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            RotMatrixX(0, (MATRIX *)temp_s0); /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            RotMatrixY((u32)temp_s2->f0B << 6, (MATRIX *)temp_s0); /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            RotMatrixZ(0, (MATRIX *)temp_s0); /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
            func_80031A4C((u8 *)arg0);
            return;
        }
        *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x2C) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        *(u32 *)((u8 *)arg0 + 0x34) = 0; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        temp_s0_2 = (u8 *)arg0 + 0x18; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        RotMatrixZ(D_8011247C[temp_s2->f0B & 7], (MATRIX *)temp_s0_2); /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        RotMatrixY((s32)((u32)(s8)arg0->f0F << 6), (MATRIX *)temp_s0_2); /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
        temp_s2->f0B = (u8)(temp_s2->f0B + 1);
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010A9CC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010AA54);

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
extern u32 D_8011248C[];

void func_8010AB1C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgPos p;

    func_80051B68((u8 *)arg0, 7, 0, 0U);
    PS1_FN(StgFn, D_8011248C[arg0->f08])(arg0);
    p = arg0->f38;
    p.y -= 0x2D;
    func_800341BC((u8 *)&p, 0x32, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80); /* PS1-layout: +0x48 block passed to func_800341BC (reads/writes block +4) */
    *(u32 *)&arg0->f48 = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010ABDC);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010AC80);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010ACC0);

void func_8010AEAC(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010AF28);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010AF94);

extern u32 D_801124CC[];

void func_8010B010(StgRec *arg0) {
    PS1_FN(StgFn, D_801124CC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010B04C);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010B08C);

void func_8010B27C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010B29C);

extern u32 D_801124D8[];

void func_8010B508(StgRec *arg0) {
    PS1_FN(StgFn, D_801124D8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010B544);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010B6E8);

extern u32 D_801124E4[];

void func_8010B97C(StgRec *arg0) {
    PS1_FN(StgFn, D_801124E4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010B9B8);

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_8010BB48);
