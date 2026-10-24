#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"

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
void func_8001DF10(void *);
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

void func_80100358(void);
extern u32 D_8010BFA4[], D_8010C0D4[], D_8010C1DC[], D_8010C2F4[];
extern u8 D_8010C1F4[], D_8010C2E4[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D;
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st0d's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after func_80022FD4 on the entry's list;
 * D_800B55FE is set to 0; then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10(0) (the scene word D_800989FC is cleared in place) and the controller's next step func_80100358 follow. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_8010BFA4[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_8010C1DC[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_8010C0D4[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_8010C2E4[D_8010C2F4[entry] * 8], &D_8010C1F4[entry * 40]);
    func_8005DC10(0);
    D_800989FC = 0;
    func_80100358();
}

void func_80100358(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_8010C7D8, (u8 *)&D_8010C7E0[D_800C1B62]);
    D_800989FC = 0;
}

extern u32 D_8010C3FC[];
extern u8 D_800989F8[];
void func_801003A4(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8010C3FC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

extern u8 D_8010C770[];
void func_80100BA4(s32);

void func_801003F8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C770);
        func_80100BA4(0);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

extern u8 D_8010C778[];

void func_80100454(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(&D_8010C778);
        if (func_8001DA58(0x31U) == 0) {
            func_8001DA8C(0x7E1U);
        }
        if (func_8001DA58(0x32U) == 0) {
            func_8001DA8C(0x7E3U);
        }
        arg0->f05 = (u8) (arg0->f05 + 1);
    }
}

void func_801004D8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C770);
        func_80100BA4(0);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

void func_80100534(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(&D_8010C778);
        if (func_8001DA58(0x31U) == 0) {
            func_8001DA8C(0x7E1U);
        }
        if (func_8001DA58(0x32U) == 0) {
            func_8001DA8C(0x7E3U);
        }
        arg0->f05 = (u8) (arg0->f05 + 1);
    }
}

void func_8001DCD0(u32 arg0);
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

void func_80100668(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(&D_8010C778);
        if (func_8001DA58(0x31U) == 0) {
            func_8001DA8C(0x7E1U);
        }
        if (func_8001DA58(0x32U) == 0) {
            func_8001DA8C(0x7E3U);
        }
        arg0->f05 = (u8) (arg0->f05 + 1);
    }
}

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

extern u8 D_8010C790[];
void func_801007B0(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(&D_8010C790);
        if (func_8001DA58(0x31U) == 0) {
            func_8001DA8C(0x7E1U);
        }
        if (func_8001DA58(0x32U) == 0) {
            func_8001DA8C(0x7E3U);
        }
        arg0->f05 = (u8) (arg0->f05 + 1);
    }
}

extern u8 D_8010C798[];

void func_80100834(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C798);
        func_80100BA4(3);
        arg0->f04++;
    }
}

extern u8 D_8010C7A0[];

void func_80100890(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(D_8010C7A0);
        arg0->f05++;
    }
}

void func_801008E4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C798);
        func_80100BA4(3);
        arg0->f04++;
    }
}

void func_80100940(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(D_8010C7A0);
        arg0->f05++;
    }
}

extern u8 D_8010C7A8[];
void func_80100994(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C7A8);
        func_80100BA4(3);
        arg0->f04++;
    }
}

extern u8 D_8010C7B0[];
void func_801009F0(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(D_8010C7B0);
        arg0->f05++;
    }
}

extern u8 D_8010C7B8[];
void func_80100A44(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C7B8);
        func_80100BA4(3);
        arg0->f04++;
    }
}

extern u8 D_8010C7C0[];
void func_80100AA0(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(D_8010C7C0);
        arg0->f05++;
    }
}

extern u8 D_8010C7C8[];
void func_80100AF4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010C7C8);
        func_80100BA4(3);
        arg0->f04++;
    }
}

extern u8 D_8010C7D0[];
void func_80100B50(StgRec *arg0) {
    if (arg0->f05 == 0) {
        func_8001DF10(D_8010C7D0);
        arg0->f05++;
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80100BA4);

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80100D54(s8 arg0, s8 arg1) {
    D_800C356C = 2;
    D_800C356E[0] = arg0;
    D_800C356F[0] = arg1;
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
        arg0->f05 = arg0->f05 + 1;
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
        arg0->f05 = arg0->f05 + 1;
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

extern u8 D_80098788;

void func_80101A60(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8002EE90(0x56, 0x80);
        Cd_enqueue_2(0, 1, 0);
        if (arg0->state & 1) {
            func_8003697C();
        }
        arg0->f05 = arg0->f05 + 1;
        break;
    case 1:
        if (D_80098788 == 0 && D_80098A72 == 0) {
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            arg0->f05 = arg0->f05 + 1;
        }
        break;
    case 2:
        /* D_800C356C is stored first: in the original order (after 356E/3560/3562) the 2 for it is
         * loaded after the 0xB instead of in the branch delay slot */
        D_800C356C = 2;
        D_800C356E[0] = 0xB;
        D_800C3560 = 0x3200;
        D_800C3562 = -0x262;
        D_800C356F[0] = 2;
        D_800C3564 = 0x400;
        D_800C356A = 0x400;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        ((PL_WORK *)D_800B51B0)->f76 = 0;
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
        arg0->f00 = 0;
        break;
    }
}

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
    D_800C356E[0] = 0xD;
    D_800C3560 = 0x700;
    D_800C3562 = -0x25C;
    D_800C3564 = -0x4AA;
    D_800C356F[0] = arg0;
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
void func_8010288C(u8 *rec, void *cur);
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
    arg2->f02 = 0;
    func_8010283C(arg0, arg2, 0);
    func_80102864(arg0, (StgInitB *)arg2, 0);
    arg0->f09 = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

/* Init-state handler: steps arg0->f09 through the scripted states (0..10) as the scene record's halfword at +4, byte at +8/+9 and word at +0x10 reach their trigger values. */
void func_80102210(StgRec *arg0, s32 arg1, StgInitA *arg2) {
    /* The scene record is re-translated with PS1_P at each access: a `u8 *` local for it changes the prologue's register save order. */
    switch (arg0->f09) {
    case 0:
        arg0->fAD = 0xFF;
        if (*(u16 *)(PS1_P(u8, arg1) + 4) != 0x101) { /* PS1-layout */
            return;
        }
        arg0->f09 = (u8)(arg0->f09 + 1);
        return;
    case 1:
        func_8002FEA4((u8 *)arg0, 0, -0x24, 0);
        if (PS1_P(u8, arg1)[9] == 1 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 1) { /* PS1-layout */
            arg0->fAC = 0x11;
            arg2->f02 = 0;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        return;
    case 2:
        if (arg0->fA4 < 0x37U) {
            func_8002FEA4((u8 *)arg0, 8, -0x18, 0);
        }
        if (PS1_P(u8, arg1)[9] == 1) { /* PS1-layout: scene byte +9 */
            s32 sel = *(s32 *)(PS1_P(u8, arg1) + 0x10); /* PS1-layout */
            if (sel == 0x4B) {
                func_8010283C(arg0, arg2, 8);
                return;
            }
            if (sel == 0xAA) {
                func_8010283C(arg0, arg2, 9);
                func_80102864(arg0, (StgInitB *)arg2, 1);
                arg0->fAC = 0x12;
                arg2->f02 = 0;
                arg0->f09 = (u8)(arg0->f09 + 1);
                return;
            }
        }
        break;
    case 3:
        if (PS1_P(u8, arg1)[9] == 3 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 0x2D) { /* PS1-layout */
            func_8010283C(arg0, arg2, 2);
            func_80102864(arg0, (StgInitB *)arg2, 2);
            arg0->fAC = 0x13;
            arg2->f02 = 0;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 4:
        if (PS1_P(u8, arg1)[9] == 3) { /* PS1-layout: scene byte +9 */
            s32 sel = *(s32 *)(PS1_P(u8, arg1) + 0x10); /* PS1-layout */
            if (sel == 0x55) {
                func_80102864(arg0, (StgInitB *)arg2, 6);
            } else if (sel == 0xB4) {
                func_8010283C(arg0, arg2, 0xA);
                func_80102864(arg0, (StgInitB *)arg2, 2);
            }
        }
        if (PS1_P(u8, arg1)[9] == 4 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 1) { /* PS1-layout */
            func_8010283C(arg0, arg2, 0xB);
            func_80102864(arg0, (StgInitB *)arg2, 9);
            arg0->fAC = 0x14;
            arg2->f02 = 0;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 5:
        if (arg0->fA4 == 0x19) {
            arg0->fAC = 0x14;
            arg0->fAD = 0xFF;
            arg2->f02 = 0x19;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 6:
        arg0->fAD = 0xFF;
        arg2->f02 = 0x19;
        if (PS1_P(u8, arg1)[9] == 4 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 0x28) { /* PS1-layout */
            func_8010283C(arg0, arg2, 3);
            func_80102864(arg0, (StgInitB *)arg2, 8);
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 7:
        if (PS1_P(u8, arg1)[9] == 4 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 0x46) { /* PS1-layout */
            func_80102864(arg0, (StgInitB *)arg2, 3);
            return;
        }
        if (PS1_P(u8, arg1)[9] == 5 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 1) { /* PS1-layout */
            func_8010283C(arg0, arg2, 1);
            func_80102864(arg0, (StgInitB *)arg2, 4);
            arg0->fAC = 0x15;
            arg2->f02 = 0;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 8:
        if (PS1_P(u8, arg1)[9] == 5 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 0x14) { /* PS1-layout */
            func_8010283C(arg0, arg2, 0xC);
            return;
        }
        if (PS1_P(u8, arg1)[9] == 6 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 2) { /* PS1-layout */
            arg0->fAC = 0;
            arg2->f02 = 0;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 9:
        if (PS1_P(u8, arg1)[9] == 6 && *(s32 *)(PS1_P(u8, arg1) + 0x10) == 0xA) { /* PS1-layout */
            arg0->fAC = 2;
            arg2->f02 = 0;
            arg0->f09 = (u8)(arg0->f09 + 1);
        }
        break;
    case 10:
        func_8002FEA4((u8 *)arg0, 0x30, 0, 0);
        if (PS1_P(u8, arg1)[8] == 1) { /* PS1-layout: scene byte +8 */
            func_8010283C(arg0, arg2, 0);
            func_80102864(arg0, (StgInitB *)arg2, 0);
            arg0->fAC = 0x16;
            arg0->f09 = 0;
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    }
}

void func_80102628(StgRec *arg0, s32 arg1, StgInitA *arg2) {
    StgRec *sc = PS1_P(StgRec, arg1); /* PS1-layout: the scene record */

    switch (arg0->f09) {
    case 0:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 1:
        if ((sc->f09 == 2) && (sc->f10 == 1)) {
            func_8010283C(arg0, arg2, 5);
            func_80102864(arg0, (StgInitB *)arg2, 5);
            arg0->fAC = 0x17;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        if ((sc->f09 == 3) && (sc->f10 == 0x14)) {
            func_80102864(arg0, (StgInitB *)arg2, 0xB);
            arg0->fAC = 0x18;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 3:
        if (arg0->fA4 == 0xB) {
            arg0->fAC = 0x18;
            arg0->fAD = 0xFF;
            arg2->f02 = 0xB;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 4:
        arg0->fAD = 0xFF;
        arg2->f02 = 0xB;
        if (sc->f09 == 3) {
            if (sc->f10 == 0x50) {
                func_80102864(arg0, (StgInitB *)arg2, 5);
            } else if (sc->f10 == 0x64) {
                func_8010283C(arg0, arg2, 0xD);
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 5:
        if ((sc->f09 == 3) && (sc->f10 == 0xA0)) {
            arg0->fAC = 0x1A;
            arg2->f02 = 0;
            func_8010283C(arg0, arg2, 0xD);
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 6:
        if ((sc->f09 == 4) && (sc->f10 == 1)) {
            func_8010283C(arg0, arg2, 7);
            func_80102864(arg0, (StgInitB *)arg2, 4);
            arg0->fAC = 0x19;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 7:
        break;
    }
}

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

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);

void func_8002D320(u32 arg0, u32 arg1, s32 arg2);
s32 func_8002D404(u32 arg0, s32 arg1, s32 arg2, u32 arg3);

void func_8010288C(u8 *rec, void *cur) {
    StgRec *arg0 = (StgRec *)rec;
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx;
    s8 idx2;

    idx = arg1->fE;
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x2A, 0x33, 6));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x2A, 0x33, 6));
    }
    arg1->f10 = arg1->fF;
}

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
    PS1_FN(StgFn3, D_8010D5E0[arg0->f08])(arg0, (s32 *)D_800C4C48, arg2);
}

void func_80103690(void *arg0, StgInitA *arg1, s32 arg2);
void func_801036B8(void *arg0, StgInitB *arg1, s32 arg2);

/* The record seen as its 18 eight-byte vectors from 0x180 (StgRec's f180 holds 11; the rest runs into the 0x210 entries): PS1-layout. */
typedef struct {
    u8 pad0[0x180];
    SVECTOR v[18]; /* 0x180 */
} Stg18Vec;
PS1_LAYOUT(Stg18Vec, 0x210);

void func_80102B14(StgRec *arg0, s32 *arg1, u8 *h) {
    StgInitA *arg2 = (StgInitA *)h;
    s8 i; /* s8 counter: the original shifts it by 24 each pass; an s32 changes 16 lines and shrinks the function from 236 to 212 bytes */

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x2000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0;
    for (i = 0; i < 0x12; i++) {
        ((Stg18Vec *)arg0)->v[i].pad = 0x4210;
    }
    *(u16 *)((u8 *)arg0 + 0x216) = 0x4210; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x21E) = -0x3DF0; /* PS1-layout */
    arg0->fAC = 1;
    arg0->f78 = 0;
    arg0->fAD = 0xFF;
    arg2->f02 = 0;
    arg2->f00 = 0;
    func_80103690(arg0, arg2, 0);
    func_801036B8(arg0, (StgInitB *)arg2, 0);
    arg0->f09 = 0;
    arg0->f08 = arg0->f08 + 1;
}

void func_80102C00(StgRec *arg0, s32 *arg1, u8 *h) {
    StgRec *sc = (StgRec *)arg1;
    StgInitA *arg2 = (StgInitA *)h;

    switch (arg0->f09) {
    case 0:
        arg0->fAD = 0xFF;
        if (*(u16 *)((u8 *)sc + 4) == 0x101) { /* PS1-layout */
            arg0->f09++;
        }
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (sc->f09 == 1) {
            switch (sc->f10) {
            case 1:
                func_80103690(arg0, arg2, 4);
                break;
            case 10:
                func_801036B8(arg0, (StgInitB *)arg2, 7);
                break;
            case 0x28:
                func_801036B8(arg0, (StgInitB *)arg2, 0);
                break;
            case 0x32:
                func_801036B8(arg0, (StgInitB *)arg2, 7);
                arg0->f09++;
                break;
            }
        }
        break;
    case 2:
        if (sc->f09 == 1) {
            switch (sc->f10) {
            case 0x6E:
                func_801036B8(arg0, (StgInitB *)arg2, 0);
                break;
            case 0x78:
                func_80103690(arg0, arg2, 1);
                func_801036B8(arg0, (StgInitB *)arg2, 2);
                break;
            case 0x96:
                arg0->fAC = 2;
                arg2->f02 = 0;
                arg0->f09++;
                break;
            }
        }
        break;
    case 3:
        if (arg0->fA7 == -1) {
            arg0->f44 = 0;
            arg0->f48 = 0;
            arg0->fAC = 3;
            arg2->f02 = 0;
            arg0->f09++;
        }
        break;
    case 4:
        if (arg0->fA4 == 4) {
            func_80103690(arg0, arg2, 0);
            func_801036B8(arg0, (StgInitB *)arg2, 7);
            arg0->fAC = 3;
            arg0->fAD = 0xFF;
            arg2->f02 = 4;
            arg0->f09++;
        }
        break;
    case 5:
        arg0->fAD = 0xFF;
        arg2->f02 = 4;
        if (sc->f09 == 1) {
            if (sc->f10 == 0xAF) {
                func_801036B8(arg0, (StgInitB *)arg2, 0);
            }
        } else if (sc->f09 == 3) {
            if (sc->f10 == 1) {
                func_801036B8(arg0, (StgInitB *)arg2, 0);
            } else if (sc->f10 == 10) {
                func_80103690(arg0, arg2, 5);
                arg0->f09++;
            }
        }
        break;
    case 6:
        if (arg0->fA4 == 5) {
            arg0->f44 = 0x56;
            arg0->f48 = -0x6B;
        } else if (arg0->fA4 == 0x14) {
            arg0->f44 = 0;
            arg0->f48 = 0;
        } else if (arg0->fA4 == 0x34) {
            arg0->f44 = 0;
            arg0->f48 = -0x80;
        } else if (arg0->fA7 == -1) {
            *(s8 *)((u8 *)arg0 + 0x143) = -1; /* PS1-layout: a byte of pad115 */
            *(s8 *)((u8 *)arg0 + 0x147) = -1; /* PS1-layout: a byte of pad115 */
            arg0->f00 &= 0xFD;
            arg0->f09++;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, arg0->f48);
        break;
    case 7:
        if (*(u16 *)((u8 *)sc + 8) == 1) { /* PS1-layout */
            arg0->fAC = 5;
            arg0->f00 |= 2;
            arg2->f02 = 0;
            func_80103690(arg0, arg2, 2);
            func_801036B8(arg0, (StgInitB *)arg2, 3);
            arg0->f09 = 0;
            arg0->f08++;
        }
        break;
    }
}

void func_80102F88(StgRec *arg0, s32 *arg1, u8 *h) {
    StgRec *sc = (StgRec *)arg1;
    StgInitA *arg2 = (StgInitA *)h;

    switch (arg0->f09) {
    case 0:
        arg0->fAD = 0xFF;
        if ((sc->f09 == 1) && (sc->f10 == 1)) {
            arg0->f09++;
        }
        break;
    case 1:
        if ((arg0->fA4 >= 0x11) && (arg0->fA7 != -1)) {
            ((StgMove *)arg0)->pos.z--;
            ((StgMove *)arg0)->fix.z = (u32)((StgMove *)arg0)->pos.z << 16;
        }
        if (sc->f09 == 1) {
            switch (sc->f10) {
            case 0x5:
                func_801036B8(arg0, (StgInitB *)arg2, 8);
                break;
            case 0x28:
                func_801036B8(arg0, (StgInitB *)arg2, 6);
                break;
            case 0x32:
                func_80103690(arg0, arg2, 6);
                func_801036B8(arg0, (StgInitB *)arg2, 9);
                break;
            case 0x82:
                func_80103690(arg0, arg2, 3);
                func_801036B8(arg0, (StgInitB *)arg2, 4);
                arg0->fAC = 6;
                arg2->f02 = 9;
                arg2->f00 = 0;
                arg0->f09++;
                break;
            }
        }
        break;
    case 2:
        if (arg2->f00 < 0x26) {
            func_8002FEA4((u8 *)arg0, 0x21, 0, 0);
            arg2->f00++;
            return;
        }
        arg0->fAC = 7;
        arg2->f02 = 0;
        arg2->f00 = 0;
        arg0->f09++;
        break;
    case 3:
        if ((sc->f09 == 1) && (sc->f10 == 0xD7)) {
            arg0->fAC = 8;
            arg2->f02 = 0;
            arg0->f09++;
        }
        break;
    case 4:
        if ((sc->f09 == 1) && (sc->f10 == 0x19A)) {
            arg0->fAC = 9;
            arg2->f02 = 0;
            arg0->f09++;
        }
        break;
    case 5:
        if (arg0->fA4 == 0xA) {
            func_80103690(arg0, arg2, 7);
            arg0->fAC = 9;
            arg0->fAD = 0xFF;
            arg2->f02 = 0xA;
            arg0->f09++;
        }
        break;
    case 6:
        arg0->fAD = 0xFF;
        arg2->f02 = 0xA;
        if ((sc->f09 == 1) && (sc->f10 == 0x1C7)) {
            func_80103690(arg0, arg2, 7);
            arg0->f09++;
        }
        break;
    case 7:
        if (sc->f09 == 1) {
            if ((sc->f10 == 0x203) || (sc->f10 == 0x230)) {
                func_80103690(arg0, arg2, 7);
            }
        }
        if ((sc->f09 == 2) && (sc->f10 == 1)) {
            func_80103690(arg0, arg2, 2);
            func_801036B8(arg0, (StgInitB *)arg2, 3);
            arg0->fAC = 0xA;
            arg2->f02 = 0;
            arg0->f09++;
        }
        break;
    case 8:
        arg0->fAD = 0xFF;
        if ((sc->f09 == 3) && (sc->f10 == 0x64)) {
            func_80103690(arg0, arg2, 8);
            arg0->f09++;
        }
        break;
    case 9:
        if (sc->f10 == 0x78) {
            func_801036B8(arg0, (StgInitB *)arg2, 0xA);
        }
        if (arg0->fA4 == 0x23) {
            arg0->fAC = 0xA;
            arg0->fAD = 0xFF;
            arg2->f02 = 0x23;
            arg0->f09++;
        }
        break;
    case 10:
        arg0->fAD = 0xFF;
        arg2->f02 = 0x23;
        if (sc->f09 == 3) {
            switch (sc->f10) {
            case 0xA5:
                func_80103690(arg0, arg2, 8);
                break;
            case 0x9B:
                func_801036B8(arg0, (StgInitB *)arg2, 3);
                break;
            case 0xAF:
                arg0->f09++;
                break;
            }
        }
        break;
    case 11:
        switch (sc->f10) {
        /* the cases with equal bodies stay apart, in this order: the block order of the original */
        case 0xB4:
            func_801036B8(arg0, (StgInitB *)arg2, 0xA);
            break;
        case 0xFF:
            func_801036B8(arg0, (StgInitB *)arg2, 0xA);
            break;
        case 0x145:
            func_80103690(arg0, arg2, 8);
            break;
        case 0x140:
            func_801036B8(arg0, (StgInitB *)arg2, 0xA);
            break;
        case 0x12C:
        case 0xF5:
        case 0x159:
            func_801036B8(arg0, (StgInitB *)arg2, 3);
            break;
        }
        break;
    }
}

void func_80103474(StgRec *arg0, s32 *arg1, u8 *h) {
    StgInitA *arg2 = (StgInitA *)h;

    switch (arg0->f08) {
    case 0:
        arg0->f00 = arg0->f00 | 2;
        func_8002F9C4((u8 *)arg0, (u8 *)0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: one word over f15C and f15E */
        arg0->f15E = 0x4210;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg2->f02 = 0;
        arg0->fAD = 0xFF;
        func_80103690(arg0, arg2, 9);
        func_801036B8(arg0, (StgInitB *)arg2, 0xB);
        arg0->f08 = arg0->f08 + 1;
        break;
    case 1:
        if (arg0->fA7 == -1) {
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        arg0->fAC = 2;
        arg2->f02 = 0;
        arg0->f08 = arg0->f08 + 1;
        break;
    }
    switch (((StgRec *)arg1)->f10) {
    case 0x14:
        func_801036B8(arg0, (StgInitB *)arg2, 0xE);
        break;
    case 0x23:
        func_801036B8(arg0, (StgInitB *)arg2, 0xB);
        break;
    case 0x32:
        func_801036B8(arg0, (StgInitB *)arg2, 0xE);
        break;
    case 0x4B:
        func_801036B8(arg0, (StgInitB *)arg2, 0xB);
        break;
    case 0x4D:
        func_80103690(arg0, arg2, 0xB);
        break;
    case 0x78:
        func_80103690(arg0, arg2, 0xC);
        func_801036B8(arg0, (StgInitB *)arg2, 0xF);
        break;
    case 0x82:
        func_801036B8(arg0, (StgInitB *)arg2, 0xD);
        break;
    }
}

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


void func_801036E0(u8 *arg0, void *arg1) {
    s8 idx;
    s8 next;
    u8 b;
    s8 idx2; /* second cursor in its own locals: sharing idx/next/b with the first changes the load scheduling */
    s8 next2;
    u8 b2;

    idx = (s8)((StgInitA *)arg1)->fE;
    next = (s8)PS1_P(u8, ((StgInitA *)arg1)->f04)[idx + 1];
    if (next != 0x3F) {
        if (next == 0x7F) {
            ((StgInitA *)arg1)->fE = 0;
        } else {
            ((StgInitA *)arg1)->fE = idx + 1;
        }
    }
    b = PS1_P(u8, ((StgInitA *)arg1)->f04)[(s8)((StgInitA *)arg1)->fE];
    ((StgInitA *)arg1)->fC = b;
    if ((s8)b != ((StgInitA *)arg1)->fD) {
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s8)b, 0x33, 0x37, 5));
    }
    ((StgInitA *)arg1)->fD = (s8)((StgInitA *)arg1)->fC;
    idx2 = (s8)((StgInitB *)arg1)->f11;
    next2 = (s8)PS1_P(u8, ((StgInitB *)arg1)->f08)[idx2 + 1];
    if (next2 != 0x3F) {
        if (next2 == 0x7F) {
            ((StgInitB *)arg1)->f11 = 0;
        } else {
            ((StgInitB *)arg1)->f11 = idx2 + 1;
        }
    }
    b2 = PS1_P(u8, ((StgInitB *)arg1)->f08)[(s8)((StgInitB *)arg1)->f11];
    ((StgInitB *)arg1)->fF = b2;
    if ((s8)b2 != ((StgInitB *)arg1)->f10) {
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s8)b2, 0x33, 0x37, 5));
    }
    ((StgInitB *)arg1)->f10 = (s8)((StgInitB *)arg1)->fF;
}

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

void func_80103C90(void *arg0, StgInitA *arg1, s32 arg2);

/* arg1 is the address of the scene record (u16 at +8, u8 at +9, the word at +0x10 are read); the state byte f08 steps the object's animation script. */
void func_8010390C(StgRec *arg0, s32 arg1, StgInitA *arg2) {
    StgPos32 v;
    StgPos p;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C/f15E, then f15E set below; storing f15C alone instead changes an instruction */
        arg0->f15E = 0x4210;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        func_80103C90(arg0, arg2, 0);
        arg0->f08 = (u8)(arg0->f08 + 1);
        break;
    case 1:
        func_8002FEA4((u8 *)arg0, 0x2E, 0, 0);
        if (*(s32 *)(PS1_P(u8, arg1) + 0x10) >= 0xD) { /* PS1-layout */
            arg0->f56 = (u16)arg0->f56 - 0x16;
        }
        if (*(s32 *)(PS1_P(u8, arg1) + 0x10) == 0x20) { /* PS1-layout */
            arg0->fAC = 2;
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    case 2:
        if (arg0->fA4 < 0x11U) {
            func_80030058((s32 *)&v, arg0->f56 - 0x1B8, 0x2E, 0, 0);
            func_80030150((s32 *)&v, (s16 *)&p);
            arg0->pos.x = (u16)arg0->pos.x + (u16)p.x;
            arg0->pos.z = (u16)arg0->pos.z + (u16)p.z;
            ((StgMove *)arg0)->fix.x += v.x;
            ((StgMove *)arg0)->fix.z += v.z;
        }
        if (PS1_P(u8, arg1)[9] == 4) { /* PS1-layout: scene record */
            s32 sel = *(s32 *)(PS1_P(u8, arg1) + 0x10); /* PS1-layout */
            if (sel == 0x69) {
                func_80103C90(arg0, arg2, 1);
                return;
            }
            if (sel == 0xB4) {
                arg0->fAC = 3;
                arg0->f08 = (u8)(arg0->f08 + 1);
            }
        }
        break;
    case 3:
        if (arg0->fA4 == 0x19) {
            func_80103C90(arg0, arg2, 2);
        } else if (arg0->fA4 == 0x1A) {
            func_80103C90(arg0, arg2, 3);
        }
        if (*(u16 *)(PS1_P(u8, arg1) + 8) == 1) { /* PS1-layout */
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    case 4:
        if (PS1_P(u8, arg1)[9] == 1) { /* PS1-layout: scene record */
            switch (*(s32 *)(PS1_P(u8, arg1) + 0x10)) { /* PS1-layout */
            case 0x78:
            case 0xB4:
            case 0x10E:
                func_80103C90(arg0, arg2, 4);
                return;
            case 0x118:
                arg0->f08 = (u8)(arg0->f08 + 1);
                break;
            }
        }
        break;
    case 5:
        if ((PS1_P(u8, arg1)[9] == 2) && (*(s32 *)(PS1_P(u8, arg1) + 0x10) == 1)) { /* PS1-layout */
            arg0->fAC = 6;
            *(s16 *)((u8 *)arg2 + 2) = 0; /* PS1-layout */
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    case 6:
        arg0->fAD = 0xFF;
        if (PS1_P(u8, arg1)[9] == 2) { /* PS1-layout: scene record */
            s32 sel = *(s32 *)(PS1_P(u8, arg1) + 0x10); /* PS1-layout */
            if ((sel == 0x23) || (sel == 0x46)) {
                func_80103C90(arg0, arg2, 4);
                return;
            }
            if (sel == 0x96) {
                arg0->f08 = (u8)(arg0->f08 + 1);
            }
        }
        break;
    case 7:
        if ((PS1_P(u8, arg1)[9] == 2) && (*(s32 *)(PS1_P(u8, arg1) + 0x10) == 0xE6)) { /* PS1-layout */
            arg0->fAC = 4;
            *(s16 *)((u8 *)arg2 + 2) = 0; /* PS1-layout */
            func_80103C90(arg0, arg2, 5);
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    case 8:
        if (arg0->fA7 == -1) {
            arg0->f08 = (u8)(arg0->f08 + 1);
        }
        break;
    case 9:
        func_80103C90(arg0, arg2, 5);
        arg0->f08 = (u8)(arg0->f08 + 1);
        break;
    case 10:
        break;
    }
}

extern u32 D_8010D7B8[];
void func_80103C90(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8010D7B8[arg2];
}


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

extern s16 D_800BBCF8[];
void func_80103FF4(StgRec *r, s32 *h) {
    u8 *scene = D_800C4C48; /* PS1-layout: scene[0x10] is the scene counter word, read as an s32 */
    u16 base_y;

    switch (r->f09) {
    case 0:
        ((StgMove *)r)->pos.y = ((u16 *)h)[1] + ((D_800BBCF8[((u16 *)h)[0] & 0x3F] * 5) >> 12);
        ((u16 *)h)[0] = ((u16 *)h)[0] + 1;
        ((StgMove *)r)->fix.y = (u32)((StgMove *)r)->pos.y << 16;
        break;
    case 1:
        r->f0C = 1;
        base_y = ((u16 *)h)[1];
        ((StgMove *)r)->pos.y = base_y;
        ((StgMove *)r)->fix.y = (u32)base_y << 16;
        r->f09++;
        /* fall through */
    case 2:
        if (r->f44 < 0x190) {
            r->f44 += 8;
        }
        if ((u32)(*(s32 *)&scene[0x10] - 0x14) < 0x64) {
            r->f56 += 8;
        } else if (*(s32 *)&scene[0x10] == 0x78) {
            r->f09++;
        }
        break;
    case 3:
        if (r->f44 < 0x300) {
            r->f44 += 0x10;
        }
        break;
    }
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    func_80030150((s32 *)&((StgMove *)r)->fix, (s16 *)&((StgMove *)r)->pos);
}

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

/* The sub-record at +0xCC of a record, as the aim step sees it: the halfword copies at 4..0xC, the per-step deltas at 0x18, 0x1C and 0x24, the entry address at 0x2C (PS1-layout). */
typedef struct {
    u8 pad0[0x4];
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    s16 f0C;        /* 0x0C */
    u8 pad0E[0xA];
    s32 f18;        /* 0x18 */
    s32 f1C;        /* 0x1C */
    u8 pad20[0x4];
    s32 f24;        /* 0x24 */
    u8 pad28[0x4];
    u32 f2C;        /* 0x2C */
} StgAimRec;
PS1_LAYOUT(StgAimRec, 0x30);
/* The four halfwords an aim record copies from the table entry it points to (PS1-layout, entry offsets 2..0xB). */
typedef struct {
    u8 pad0[0x2];
    u16 f02;        /* 0x02 */
    u16 f04;        /* 0x04 */
    u16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
    u16 f0A;        /* 0x0A */
} StgAimSrc;
PS1_LAYOUT(StgAimSrc, 0xC);
void func_80104800(StgRec *arg0, StgAimRec *arg1) {
    StgAimSrc *src;
    s32 a;

    src = PS1_P(StgAimSrc, arg1->f2C);
    arg1->f04 = src->f08;
    arg1->f06 = src->f02;
    arg1->f08 = src->f04;
    arg1->f0A = src->f06;
    arg1->f0C = src->f0A;
    arg1->f18 = (s32)((u32)(arg1->f06 - arg0->f44) << 0x10) / arg1->f04;
    arg1->f1C = (s32)((u32)(arg1->f08 - arg0->f48) << 0x10) / arg1->f04;
    a = (arg1->f0A - arg0->f56) & 0xFFF;
    if (a >= 0x801) {
        a -= 0x1000;
    }
    if (a < -0x800) {
        a = 0x1000 - a;
    }
    arg1->f24 = (s32)((u32)a << 0x10) / arg1->f04;
}

void func_8010494C(StgRec *arg0, s32 *arg1) {
    u8 *sub = (u8 *)arg1;

    if (arg0->f00 & 1) {
        *(StgPos *)(sub + 0x38) = *(StgPos *)((u8 *)arg0 + 0x14); /* PS1-layout: pos at +0x14 */
        *(StgPos *)(sub + 0x30) = *(StgPos *)(sub + 0x38); /* PS1-layout */
        ((StgPos *)(sub + 0x38))->y -= 0x280;
        func_800341BC(sub + 0x30, 0x100, 0, 0, arg0->f01, (u8 *)arg0 + 0xBC, 0x02000000, 0, 0); /* PS1-layout */
        func_800341BC(sub + 0x38, 0x60, 0, 0, arg0->f01, (u8 *)arg0 + 0xC4, 0x02000000, 0, 0); /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st0d/nonmatchings/text", func_80104A48);

extern s8 Game_stage[];
void func_8002F9EC(u8 *, u8 *);
extern u8 D_8010DC08[];
void func_80104BE0(StgRec *arg0, s16 *arg1) {
    arg0->f00 |= 6;
    if (Game_stage[0] == 0xD) {
        func_8002F9EC((u8 *)arg0, NULL);
    } else {
        func_8002F9C4((u8 *)arg0, NULL);
    }
    arg0->fB4 = 0x808080;
    arg0->f10 = (s32)PS1_A(&D_8010DC08);
    arg0->f0C = 0;
    arg0->f0E = 1;
    arg1[0] = 0;
    arg1[1] = arg0->pos.y;
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f09 = 0;
    arg0->f08++;
}

INCLUDE_RODATA("asm/us/ovl/st0d/nonmatchings/text", D_801000F0);
