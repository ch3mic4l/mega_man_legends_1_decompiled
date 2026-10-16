#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"

void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern u8 D_8010CB98[8];
extern StgEnt8 D_8010CBA0[];

void func_80108B10(StgRec *);

s16 func_801055D0(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_80031988(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_8010C0BC[];
extern u8 D_8010C1FC[];
extern u8 D_8010C200[];
extern u8 D_8010C2BC[];
extern u8 D_8010C2FC[];
extern u8 D_8010C300[];
void func_80100BB0(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010C0BC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010C1FC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010C200);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010C2BC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010C2FC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010C300);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80100C18);

void func_80100DE8(void) {
    func_8001DEE4();
    func_8001E4C4(D_8010CB98, (u8 *)&D_8010CBA0[D_800C1B62]);
    D_800989FC = 0;
}

extern u8 D_800989F8[];
extern u32 D_8010C848[];
extern u32 D_8010C888[];
s32 func_8001DA58(u32 arg0);

/* The handlers of D_8010C888 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

void func_80100E34(void) {
    if (func_8001DA58(0x1FF) == 0) {
        PS1_FN(StgFnR, D_8010C888[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (func_8001DA58(0x1FF) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_8010C848[D_800C1B62])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

u8 *func_8001EAE8(u8 *rec);
extern u8 D_8010CB70[];

void func_80100ED4(StgRec *arg0) {
    s16 sp10[3];
    u8 *obj;

    if (arg0->f04 == 0) {
        obj = func_8001EAE8(D_8010CB70);
        obj[6] &= 0xDF; /* PS1-layout */
        sp10[0] = 0xB00;
        sp10[1] = 0;
        sp10[2] = 0x900;
        func_8003AC9C(func_80048C60(sp10), 0xE0100);
        arg0->f04 = 0xFF;
    }
}

void func_8001DF10(void *);
extern u8 D_8010CB40[];

void func_80100F58(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB40);
        arg0->f04 = 0xFF;
    }
}

void func_80100FA4(StgRec *arg0) {}

void func_80100FAC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB40);
        arg0->f04 = 0xFF;
    }
}

void func_80100FF8(StgRec *arg0) {}

extern u8 D_8010CBC0[];
void func_8003786C(s32);

void func_80101000(StgRec *arg0) {
    s32 s = arg0->f04; /* signed: the asm compares with slti */

    if (s != 1) {
        /* the compare chain of a two-case switch without a jump table */
        if (s >= 2) {
            return;
        }
        if (s != 0) {
            return;
        }
        if (func_8001DA58(0x30) == 0) {
            func_8001DDE4(0x1E);
            arg0->f04 = arg0->f04 + 1;
        } else {
            /* the increment is in both arms, as in the original (the load is repeated in each) */
            arg0->f04 = arg0->f04 + 1;
        }
    } else {
        if (func_8001DA58(0x30) != 0) {
            func_8003786C(0x19D);
            func_8001E4C4(D_8010CB98, D_8010CBC0);
            arg0->f04 = 0xFF;
        }
    }
}

s32 func_8001DA58(u32 arg0);

void func_801010AC(StgRec *arg0) {
    if (func_8001DA58(0x28) != 0) {
        func_8001DDE4(0x18);
    }
}

extern u8 D_8010CB48[];

void func_801010DC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB48);
        func_8003786C(0x19D);
        arg0->f04 = 0xFF;
    }
}

void func_80101130(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB48);
        func_8003786C(0x19D);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010CB50[];
void func_80101184(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB50);
        func_8003786C(0x19D);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010CB58[];
void func_801011D8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB58);
        func_8003786C(0x19D);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010CB60[];
void func_8010122C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB60);
        func_8003786C(0x19D);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_8010CB68[];
void func_80101280(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_8010CB68);
        func_8003786C(0x19D);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801012D4);

s32 func_80101330(StgRec *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern s8 Game_stage[];
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80101350(s32 arg0) {
    u8 stage = *Game_stage;

    D_800C356C = -1;
    D_800C356F = (s8) arg0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C356E = stage;
}

void func_80101398(StgRec *arg0) {
    if (arg0->f0D == 0) {
        *(u8 *)((u8 *)arg0 + 0x448) = 0; /* PS1-layout: byte at +0x448 of the stage record */
        arg0->f0D = (s8)((u8)arg0->f0D + 1);
    }
}

void func_801013C0(StgRec *arg0) {
    s8 temp_v1;

    temp_v1 = arg0->f0D;
    switch (temp_v1) {
    case 0:
        *(u8 *)((u8 *)arg0 + 0x448) = 0xD; /* PS1-layout */
        arg0->f0E = 0;
        arg0->f0D = (s8) ((u8) arg0->f0D + 1);
        return;
    case 1:
        arg0->f0E = (u8) (arg0->f0E + 1);
        *(s32 *)((u8 *)arg0 + 0x430) = (s32) (*(s32 *)((u8 *)arg0 + 0x430) + 0xFFFB0000); /* PS1-layout */
        if ((s8) arg0->f0E == 0x1E) {
            arg0->f0C = 0;
            arg0->f0D = 0;
        }
        return;
    }
}

void func_8010143C(StgRec *arg0) {
    s8 temp_v1;

    temp_v1 = arg0->f0D;
    switch (temp_v1) {
    case 0:
        *(u8 *)((u8 *)arg0 + 0x448) /* PS1-layout */ = 0xC;
        arg0->f0D = (s8)((u8)arg0->f0D + 1);
        return;
    case 1:
        *(s32 *)((u8 *)arg0 + 0x430) /* PS1-layout */ += 0x50000;
        return;
    }
}

void func_8010148C(StgRec *arg0) {
    if (arg0->f0D == 0) {
        *(u8 *)((u8 *)arg0 + 0x448) /* PS1-layout */ = 0x80;
        *(u8 *)((u8 *)arg0 + 0x168) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)arg0 + 0x169) /* PS1-layout */ = 0;
        arg0->f0D = (s8)((u8)arg0->f0D + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801014BC);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010151C);

void func_80101350(s32 arg0);

void func_801015E0(StgHdlRec *h) {
    s32 stage_arg;
    StgFx *fx;
    StgRec *obj;

    if (((StgRec *)h)->f10 == 0) {
        stage_arg = 1;
        if (Game_stage[0] == 0xB) {
            stage_arg = 6;
        }
        func_80101350(stage_arg);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 5) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x85;
            fx->f1E = -0x16E;
            fx->f0D = 0;
            fx->f20 = -0xC8;
        }
    }
    if (((StgRec *)h)->f10 == 0x72) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 1;
    }
    if (((StgRec *)h)->f10 == 0xAC) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 0;
    }
}

void func_801016DC(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (((StgRec *)h)->f10 == 0) {
        if (Game_stage[0] == 0xB) {
            func_80101350(2);
        } else {
            func_80101350(0);
        }
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 &= 0xFD;
        pl->f0C = 3;
        pl->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 1) {
        pl->f00 &= 0xFE;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        pl->f00 |= 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801017A0);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010189C);

void func_80101968(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801019A8);

typedef void StgU8Fn(u8 *);
extern u32 D_8010CE74[];

void func_80101CB8(ObjHdr *arg0) {
    PS1_FN(StgU8Fn, D_8010CE74[((StgRec *)arg0)->f08])((u8 *)arg0);
    *(u32 *)&((StgRec *)arg0)->f35C = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80101D04);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80101E90);

void func_80102114(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80102134);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801021A0);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80102370);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80102568);

void func_801028DC(StgRec *arg0) {
    StgSub *s2 = &arg0->sub;
    s32 hit;
    s16 d;
    u8 st;
    PL_WORK *pl;
    StgPos *v;

    st = arg0->state;
    pl = (PL_WORK *)D_800B51B0; /* read after st: matching order */
    if (st != 0) {
        if (st == 1) {
            goto steer;
        }
        return;
    }
    arg0->state = 1;
    arg0->f44 = 0xC0;
    arg0->f66 = 0x18;
    arg0->fAC = 9;
steer: /* shared tail of the first-call setup and state 1 */
    v = &pl->pos;
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)v, (SVECTOR *)&arg0->pos, arg0->f56, 0x18)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    hit = func_8004B414((u8 *)arg0);
    d = func_80048E6C((u8 *)arg0);
    arg0->pos.y = d;
    arg0->f20 = (u32)(s32)d << 16;
    if ((hit & 0xF00) == 0) {
        if ((s32)(arg0->pos.y - ((StgMove *)arg0)->pos2.y) >= 0) {
            if ((s32)(arg0->pos.y - ((StgMove *)arg0)->pos2.y) >= 0x11) {
                goto turn;
            }
        } else if ((s32)(((StgMove *)arg0)->pos2.y - arg0->pos.y) >= 0x11) {
            goto turn;
        }
    } else {
turn: /* shared: snap back to the saved position and half-turn */
        ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
        ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
    }
    if ((*(u16 *)((u8 *)s2 + 2) /* PS1-layout */ & 0x1FF) == 0) {
        arg0->f09 = 1;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: halfword store over state and f0B */
    }
}

s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void func_8001A050(s16 id, StgPos *pos);
extern u32 D_80098844;
extern u8 D_8010CEB4[4];

s32 func_80102A60(StgRec *arg0) {
    StgDamageTail *t = (StgDamageTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    s32 s2;
    s16 i; /* matching form: a narrow loop index (an s32 index changes 59 lines: sign extension and register allocation) */
    u16 nw;
    StgFx *fx;
    s32 r;

    s2 = *(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & ((1u << 24) - 1);
    if (s2 != 0) {
        if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 0x38000000) {
            arg0->fB2 = arg0->f6E;
            nw = arg0->f6E - s2;
            arg0->f6E = nw;
            if ((s16)nw <= 0) {
                arg0->fB2 = -1;
                arg0->f6E = -1;
                arg0->sub.flags = arg0->sub.flags & 0xFFF3;
                i = 0;
                s2 = PS1_P(u8, *PS1_P(u32, D_80098844 + arg0->f02 * 4))[0x19]; /* PS1-layout */
                do {
                    fx = (StgFx *)func_80031618();
                    if (fx == NULL) {
                        break;
                    }
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 3;
                    fx->f1C = (u16)arg0->f180[D_8010CEB4[i]].vx;
                    fx->f1E = (u16)arg0->f180[D_8010CEB4[i]].vy - i * 0xC;
                    fx->f20 = (u16)arg0->f180[D_8010CEB4[i]].vz;
                    i++;
                } while (i < 4);
                arg0->f09 = 3;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            }
            if (((StgSub *)t)->flags & 8) {
                t->fA = t->fA + s2;
                if ((*(u32 *)((u8 *)t + 0x14) /* PS1-layout */ & 0x20000000) || ((s16)t->fA >= PS1_P(u8, *PS1_P(u32, D_80098844 + arg0->f02 * 4))[0x19] /* PS1-layout */)) {
                    func_8001A050(0xA2, &arg0->pos);
                    r = func_80031F84(&arg0->pos, (u8 *)t + 0x1C /* PS1-layout */, arg0->f56, 0);
                    arg0->f56 = r + 0x800;
                    if (r & 0xFFFF0000) {
                        arg0->f09 = 1;
                    } else {
                        arg0->f09 = 2;
                    }
                    t->fA = 0;
                }
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            } else {
                func_8001A050(0xA0, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_8010D414[];

void func_80102CB8(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D414[arg0->f08])(arg0);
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
extern u8 D_8010D408[];
void func_800322A8(u8 *, s32, s32);
void func_80102EB4(StgRec *);
void func_80102CF4(StgRec *arg0) {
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
    arg0->f10 = PS1_A(D_8010D408);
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
    func_80102EB4(arg0);
}

extern s32 D_8010CEB8[][3];
extern u32 D_8010D420[];
u8 func_80105620(StgRec *, s32, s32);
void func_80105478(StgRec *);
s32 func_80048E6C(u8 *);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80051B68(u8 *, s32, s32, u32);

void func_80102EB4(StgRec *arg0) {
    s32 *ent = D_8010CEB8[arg0->f02];
    StgSub *sub = &arg0->sub;
    s32 y;

    if (func_80105620(arg0, 0, arg0->f368) & 0xFF) {
        arg0->fAD = arg0->fAC;
        ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
        ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
        ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
        arg0->f15E = 0x4210;
        if (sub->flags & 2) {
            func_80105478(arg0);
        }
        PS1_FN(StgFn, D_8010D420[arg0->f09])(arg0);
        if (!(arg0->f0D & 0x20)) {
            y = func_80048E6C((u8 *)arg0);
            arg0->pos.y = y;
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        }
        if (arg0->fAD != (u8)arg0->fAC) {
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        } else {
            func_80032488(arg0);
        }
        if (arg0->f00 & 2) {
            func_8002C8CC((u8 *)arg0, ent[0], ent[1], ent[2]);
        }
        /* matching form: the call is written in each arm (one call with a conditional second argument changes six lines) */
        if (sub->flags & 2) {
            func_80051B68((u8 *)arg0, 1, -1, 0);
        } else {
            func_80051B68((u8 *)arg0, 3, -1, 0);
        }
    }
}

void func_80103070(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_8010D444[];

void func_80103090(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D444[arg0->state])(arg0);
}

extern u8 D_8010D454[][16];
s32 func_80105580(s32);
void func_801030CC(StgRec *arg0) {
    u8 *row = D_8010D454[arg0->f0E & 3];

    arg0->fAC = func_80105580(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_801054E0(s32);

void func_8010313C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_801054E0(arg0->f02);
        arg0->state++;
    }
}

void func_801031B0(StgRec *arg0) {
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

void func_80103218(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010D494[];

void func_80103234(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D494[arg0->state])(arg0);
}

s16 func_801055D0(StgRec *, s32);

void func_80103270(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_801055D0(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8010D500[][16];
extern u8 D_8010D4C0[];
s32 func_80105590(u8);
extern u8 D_8010D520[];
void func_801032C8(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010D500[0];
    u8 *idx = D_8010D4C0 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80105590(arg0->f02);
        arg0->f44 = func_801055D0(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80105580(arg0->f02);
        row = D_8010D500[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80105590(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8010D520;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

void func_8010342C(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80105620(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80105580(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80103510(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80103538(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_801035B4(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_80105580(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_801054E0(s32);

void func_80103630(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_801054E0(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_80105590(u8);
void func_80103694(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80105580(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80105590(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_8010377C(StgRec *arg0) {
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

s32 func_80105590(u8);
void func_80103838(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80105620(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_80105590(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_80105590(u8);

void func_801038DC(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_80105590(arg0->f02);
    }
}

extern u32 D_8010D530[];

void func_80103920(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D530[arg0->state])(arg0);
}

void func_8010395C(StgRec *arg0) {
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

extern u8 D_8010D55C[][16];
extern u8 D_8010D54C[];
void func_80103990(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010D55C[0];
    u8 sel = D_8010D54C[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_801055D0(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_801055D0(arg0, 1);
            arg0->fAC = func_80105590(arg0->f02);
        }
        row = D_8010D55C[0];
        break;
    case 1:
        arg0->fAC = func_80105580(arg0->f02);
        row = D_8010D55C[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_80105590(arg0->f02);
        row = D_8010D55C[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

void func_80103AFC(StgRec *arg0) {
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
        } else if (func_80105620(arg0, 0x40, 0x64) & 0xFF) {
            arg0->fAC = func_80105580(arg0->f02);
            tail->f8 = 0x3C;
            arg0->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80105620(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_80105580(f02),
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
    } else if (func_80105620(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_80105580(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

void func_80103E00(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80103E28(StgRec *arg0) {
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

void func_80103ED0(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80105620(arg0, 0x40, 0x64)) {
            arg0->fAC = func_80105590(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8010D58C[];

void func_80103F5C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D58C[arg0->state])(arg0);
}

void func_80103F98(StgRec *arg0) {
    arg0->f44 = func_801055D0(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80103FF4);

void func_8010421C(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_80105620(arg0, 0x40, 0x64) & 0xFF) {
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

void func_801043BC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801043E4(StgRec *arg0) {
    if (func_80105620(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80105580(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_8010448C(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_801044F0(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_80105590(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8010D5F8[];

void func_80104540(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D5F8[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_8010457C(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80105580(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80104668(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_801054E0(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80105580(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_8010473C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80105580(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80105580(arg0->f02);
    }
}

u8 func_801047E0(StgRec *arg0) {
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

u8 func_801047E0(StgRec *arg0);
void func_80104864(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_801047E0(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010D608[];

void func_80104928(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D608[arg0->sub.cnt])(arg0);
}

void func_80104964(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_80105580(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80104A50(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_801054E0(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_80105580(arg0->f02);
    }
}

void func_80104B24(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_801047E0(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8010D614[];

void func_80104BE8(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D614[arg0->sub.cnt])(arg0);
}

void func_80104C24(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80105620(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80105580(arg0->f02);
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

void func_80104D78(StgRec *arg0) {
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

s32 func_80105580(s32);

void func_80104DC8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80105580(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_8010D62C[];

void func_80104E2C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D62C[arg0->sub.cnt])(arg0);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80039FAC(s32 *, s32, s32, s32);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void func_80104E68(StgRec *arg0) {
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
    arg0->fAC = func_80105580(arg0->f02);
    sub = &arg0->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3);
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80104FC8(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80105050(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_80105580(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80105108(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

void func_80105160(StgRec *arg0) {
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

extern u32 D_8010D640[];

void func_80105234(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D640[arg0->sub.cnt])(arg0);
}

void func_80105270(StgRec *arg0) {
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

void func_80105358(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_801053D8(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_80105580(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80105478(StgRec *arg0) {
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

s32 func_801054E0(s32 arg0) {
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

s32 func_80105580(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_80105590(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8010D398[];

s16 func_801055D0(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8010D398[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80105620);

extern u32 D_8010D64C[];

void func_801056C8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D64C[arg0->f03])(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80105794);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80105868);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80105CA8);

void func_80105E10(StgRec *arg0, s32 arg1) {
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

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80105E98);

void func_80105F60(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80105F80(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80105FA8);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801060D8);

s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);
s32 func_8010614C(StgRec *arg0, u32 *arg1) {
    func_8002FEA4(&arg0->f00, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824(&arg0->f00);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801061BC);

extern u32 D_8010D654[];
void func_80106220(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D654[arg0->f08])(arg0);
}

void func_80105794(void);
void func_800322A8(u8 *, s32, s32);
void func_801062BC(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_80105794();
    func_800322A8(&arg0->f00, 3, rand() & 3);
    func_80105F80(&arg0->f00, 1U);
    func_80105F60(&arg0->f00, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

s32 func_8010614C(StgRec *arg0, u32 *arg1);
void func_80106350(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_8010614C(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

extern u32 D_8010D674[];

void func_801063C8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    arg0->f15E = 0x4210;
    PS1_FN(StgU8Fn, D_8010D674[arg0->f08])((u8 *)arg0);
    *(u32 *)((u8 *)arg0 + 0x2F0) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80106478);

/* The block at 0x2E8 of the record as func_801065E4 keeps its address in a register (PS1-layout: offsets from 0x2E8 in the comments; StgRec's f2F0, f328, f32A,
 * f32C, f332, f333 and f334). The word at +8 collects the damage taken (low 24 bits). */
typedef struct {
    u16 f00;        /* 0x00 (the effect position x, copied from f180[0]) */
    u16 f02;        /* 0x02 (y) */
    u16 f04;        /* 0x04 (z) */
    u8 pad06[2];
    u32 f08;        /* 0x08 (StgRec f2F0) */
    u8 pad0C[0x34];
    u16 f40;        /* 0x40 (StgRec f328): hit counter */
    u16 f42;        /* 0x42 */
    u16 f44;        /* 0x44 (StgRec f32C), copied to the scratchpad halfword 0x132 */
    u8 pad46[4];
    u8 f4A;         /* 0x4A (StgRec f332): flag bits */
    u8 f4B;         /* 0x4B */
    u8 f4C;         /* 0x4C */
    u8 pad4D[3];
} StgBlk2E8;
STATIC_ASSERT(sizeof(StgBlk2E8) == 0x50, stgblk2e8_size);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801065E4);

void func_801068D8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801068F8(StgRec *arg0) {
    if (!(arg0->f03 & 0xF0)) {
        if (*((u8 *)arg0 + 0x332) & 0x10) { /* PS1-layout */
            arg0->f09 = 1;
        }
    } else if (*((u8 *)arg0 + 0x332) & 0x10) { /* PS1-layout */
        arg0->f09 = 2;
        arg0->f32E = (u16) (s16) (arg0->f0D * 0x3C);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010695C);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80106E8C);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80106FAC);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801072D0);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801073A4);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80107530);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80107640);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80107838);

void func_80017684(s32 *src, s32 *dst, s32 count);
void func_8003346C(u8 *);
extern u32 D_8010D69C[];

void func_80107A58(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s = (u8 *)arg0 + 0x308; /* PS1-layout */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = *(StgPos *)((u8 *)arg0 + 0x320); /* PS1-layout */
    arg0->f15E = 0x4210;
    PS1_FN(StgFn, D_8010D69C[arg0->f08])(arg0);
    func_80017684((s32 *)((u8 *)arg0 + 0x310), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 8); /* PS1-layout */
    func_8003346C((u8 *)arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x50, 0x200, 0);
    }
    if (*(u8 *)&arg0->f36A & 8) {
        if (*(s32 *)((u8 *)arg0 + 0x5C) != *(s32 *)&arg0->f320) { /* PS1-layout */
            if (*(s8 *)&arg0->f370 == 0) {
                func_8001A050(0x147, &arg0->pos);
                *(s8 *)&arg0->f370 = 0xA;
            } else {
                *(s8 *)&arg0->f370 = *(s8 *)&arg0->f370 - 1;
            }
        } else {
            *(s8 *)&arg0->f370 = 0;
        }
        *(StgPos *)s = *(StgPos *)((u8 *)arg0 + 0x190); /* PS1-layout */
        func_800341BC(s, 0xA0, 0, 0x8000, arg0->f01, s + 0x28 /* PS1-layout */,
                     *(u16 *)(s + 0x5C) /* PS1-layout */ | 0x4080000, 0, 0);
    }
    *(u32 *)(s + 0x28) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80107C1C);

extern u32 D_8010D6A8[];

void func_80107D58(StgRec *arg0) {
    u8 *g = (u8 *)arg0 + 0x308; /* PS1-layout */
    u32 dmg;

    if (func_800364B0((u8 *)arg0 + 0x338 /* PS1-layout */, (u8 *)arg0, arg0->f56 + arg0->f320.vy) == 0) {
        *(u8 *)&arg0->f36A = *(u8 *)&arg0->f36A & 0xEF;
    } else {
        *(u8 *)&arg0->f36A = (*(u8 *)&arg0->f36A | 0x10) & 0xFB;
    }
    if ((dmg = *(u32 *)(g + 0x28) & 0x00FFFFFF) != 0) { /* PS1-layout */
        arg0->f15E = 0x7FFF;
        arg0->fB2 = arg0->f6E;
        arg0->f6E = arg0->f6E - dmg;
        g[0x62] |= 4; /* PS1-layout */
        if (arg0->f6E <= 0) {
            arg0->f09 = 3;
            arg0->state = 0;
            g[0x62] &= 0xF7; /* PS1-layout */
        } else {
            func_8001A050(0xA0, &arg0->pos);
        }
    }
    PS1_FN(StgFn, D_8010D6A8[arg0->f09])(arg0);
}

void func_80107E64(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80107E84);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80108028);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801082F4);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801083C4);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801084C8);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80108690);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_801086E8);

void func_80108740(StgRec *arg0, s16 arg1, s16 arg2) {
    s32 d = arg1 - arg2;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (arg2 < arg1) {
            arg0->f328 = arg1 + 0x20;
        } else {
            arg0->f328 = arg1 - 0x20;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80108784);

extern u32 D_8010D6B8[];

void func_801087C8(ObjHdr *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D6B8[((StgRec *)arg0)->f08])((StgRec *)arg0);
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
    if (((StgRec *)arg0)->f0B != 0) {
        func_80032488(arg0);
    } else {
        ((StgRec *)arg0)->f0B++;
    }
}

void func_801088B8(StgRec *arg0) {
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

void func_801089B8(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80108B10(arg0);
}

s32 func_800302E4(u8 *, u8 *);
void func_80108BEC(StgRec *arg0);
void func_80108A10(StgRec *arg0) {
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
        func_80108BEC(arg0);
        arg0->f08 = 1;
        arg0->f09 = 0;
        break;
    }
    func_80108B10(arg0);
}

void func_80108AF0(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80108B10);

void func_80108BEC(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

extern u32 D_8010D6F0[];
void func_80108C40(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D6F0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80108CDC);

void func_8002CA10(void *, s32, s32, s32);
void func_80037738(s32 a, s32 b);
extern u8 D_8010D6D8[12];
extern u8 D_8010D6E4[12];
extern u8 D_8010D6D9[11]; /* PS1-layout: elements 1, 3, .. 11 of the 12-byte pair table D_8010D6D8 */
extern u8 D_8010D6E5[11]; /* PS1-layout: the same for the table D_8010D6E4 */

void func_80108EA0(StgRec *arg0) {
    s32 r;
    s32 idx;
    s32 cnt;
    u8 flags;

    cnt = arg0->f0B - 1;
    arg0->f0B = cnt;
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_8010D6D8[(u32)idx << 1]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8010D6D9[(u32)idx << 1]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_8010D6E4[(u32)idx << 1]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8010D6E5[(u32)idx << 1]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if ((arg0->f0B != 0) && (arg0->pos.y < 0)) {
        arg0->f44 = arg0->f44 + arg0->f4C;
        arg0->f46 = arg0->f46 + arg0->f4E;
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C = arg0->f1C + (s32)((u32)arg0->f44 << 8);
        arg0->f20 = arg0->f20 + (s32)((u32)arg0->f46 << 8);
        arg0->f24 = arg0->f24 + (s32)((u32)arg0->f48 << 8);
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)&arg0->pos);
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ & 0x02000000) {
        *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, (u16)arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, (s8)arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    r = func_80049C24((u8 *)arg0);
    if (r != 0) {
        arg0->f08 = arg0->f08 + 1;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(r, 0x28);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80109108);

void func_80109174(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_801091B4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_8010D6FC[];

void func_801091E4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8010D6FC[arg0->f3])(arg0);
}

extern u32 D_8010D704[];

void func_80109220(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D704[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgRec *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000008);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_8010D7AC[];
extern u8 D_8010D7B8[];
void func_80109480(StgRec *);
void func_8010A0B4(StgRec *);
void func_80109368(StgRec *arg0) {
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
    arg0->f78 = (s32)PS1_A(D_8010D7AC);
    arg0->f10 = (s32)PS1_A(D_8010D7B8);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_80109480(arg0);
}

s32 func_80042238(u8 *);
extern u8 D_8010D7A8[];
extern u32 D_8010D714[];

void func_80109480(StgRec *arg0) {
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 cnt;

    if (arg0->f0C == 0) {
        func_8010A0B4(arg0);
        PS1_FN(StgFn, D_8010D714[arg0->f09])(arg0);
        if ((u8)arg0->fF0 == 0 && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < pl->fB0 / 2 && !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *(u8 *)&arg0->fF0 = 1;
        }
        if (sub->f25 != 0) {
            if (pl->f71 >= 0) {
                sub->f25 = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
                func_80053A08(0, D_8010D7A8[sub->f26]);
                cnt = sub->f26;
                sub->f25 = 1;
                if (cnt != 2) {
                    sub->f26 = cnt + 1;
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

void func_80109648(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80109668);

extern u8 D_8010D738[];
void func_8010979C(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_8010D738 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_8010D738 + temp_a1 - 8, D_8010D738 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_8010A048(StgMove *arg0);
void func_80109814(StgRec *arg0) {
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
    func_8010A048((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_8010D738 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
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
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_8010D738 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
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

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80109974);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_80109B1C);

extern u8 D_8010D740[];
void func_80109F28(StgRec *r) {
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
    func_8010A048((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_8010D740 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_8010D740 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_8001DA8C(u32 n);
void func_8010A048(StgMove *arg0) {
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

void func_8010A0B4(StgRec *arg0) {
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

extern u32 D_8010D728[];

void func_8010A15C(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D728[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgRec *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010A2A4);

extern u16 D_800B5206;
extern s8 D_800C1B91;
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

void func_8010A4B4(StgRec *arg0) {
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

void func_8010A570(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80051BAC(u8 *rec);
extern u32 D_8010D7D0[];

/* ObjCallR handler (objhdr.h): no result. */
void func_8010A590(ObjHdr *h) {
    PS1_FN(StgFn, D_8010D7D0[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)(StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010A5E0);

void func_8010ACA4(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

void func_8010A9E8(StgRec *r) {
    u16 x;
    u16 y;
    u16 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        func_8010ACA4(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
            return;
        }
        func_80031930((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;

/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010ACA4);

extern u32 D_8010D7D8[];
extern u32 D_8010D7E0[];

void func_8010ADA4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 handler;

    if (arg0->f0D == 0) {
        handler = D_8010D7E0[arg0->f03];
    } else {
        handler = D_8010D7D8[arg0->f08];
    }
    PS1_FN(StgFn, handler)(arg0);
}

void func_8010AE10(StgRec *arg0) {
    StgFx *a = (StgFx *)arg0;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)func_80031618();
        n->kind = 3;
        n->f2 = a->f0C;
        n->f3 = a->f3;
        n->f0C = a->f0C;
        n->f0D = 1;
        n->f0E = a->f0E;
        n->f1C = a->f1C;
        n->f1E = a->f1E;
        n->f20 = a->f20;
        if ((s8)n->f0E == 7) {
            n->f14 = 0x3D48000E;
        } else {
            n->f14 = 0x3D48002E;
        }
        n->f18 = 0x2E000000;
        n->f22 = 0xA0;
        n->f23 = 0x60;
        n->f24 = 0x10;
        if (n->f3 == 0) {
            n->f0B = 0x4E;
        } else {
            n->f0B = 0xF0;
        }
    }
    if (a->f0B >= 0x10) {
        func_80031988((u8 *)a);
    }
    a->f0B++;
}

extern s32 D_8010D7E8[];

void func_8010AF34(StgRec *arg0) {
    StgFx *fx = (StgFx *)arg0;

    switch (fx->f3) {
    case 0:
        if (fx->f0B < 0x3F) {
            if (fx->f0B < 0x21) {
                fx->f18 -= D_8010D7E8[(s8)fx->f0E] * 4;
            }
        } else {
            fx->f18 += D_8010D7E8[(s8)fx->f0E] * 8;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1) {
            fx->f18 += D_8010D7E8[(s8)fx->f0E] * 8;
        }
        break;
    }
    fx->f0B--;
    if (fx->f0B == 0) {
        fx->f08++;
    }
}

void func_8010B008(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

extern u32 D_8010D808[];

void func_8010B028(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D808[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010B064);

void func_8010B2F4(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010B358);

void func_8010B43C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_80031988(u8 *arg0);

void func_8010B490(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

void func_8010B500(void) {}

void func_8010B508(StgRec *arg0) {
    u16 x = arg0->f38.x + 2;
    s16 y = arg0->f38.y - 1;

    arg0->f38.y = y;
    arg0->f38.x = x;
    if (y == -100) {
        arg0->f09++;
    }
}

void func_8010B54C(void) {}

void func_8010B554(StgRec *arg0) {
    u16 x = arg0->f38.x;
    s16 y;

    arg0->f38.x = x - 2;
    y = arg0->f38.y + 1;
    arg0->f38.y = y;
    if ((u16) y == 0) {
        arg0->f09 = 0;
    }
}

extern u32 D_8010D81C[];

void func_8010B580(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D81C[arg0->f09])(arg0);
}

void func_8010B5BC(void) {}

void func_8010B5C4(StgRec *r) {
    u16 temp_v0;
    s16 temp_v1;

    temp_v0 = (u16) (r->f38.x - 2);
    temp_v1 = (s16) (r->f38.y + 1);
    r->f38.y = temp_v1;
    r->f38.x = (s16) temp_v0;
    if (temp_v1 == 0x64) {
        r->f09 = (u8) (r->f09 + 1);
    }
}

void func_8010B608(void) {}

void func_8010B610(StgRec *arg0) {
    arg0->f38.x = (s16)((u16)arg0->f38.x + 2);
    arg0->f38.y = (s16)((u16)arg0->f38.y - 1);
    if (arg0->f38.x == 0) {
        arg0->f09 = 0;
    }
}

extern u32 D_8010D82C[];

void func_8010B640(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D82C[arg0->f09])(arg0);
}

void func_8010B67C(void) {}

void func_8010B684(StgRec *arg0) {
    *(s16 *)((u8 *)arg0 + 0x0C) += 0x11; /* PS1-layout */
}

void func_8010B698(StgRec *r) {
    if (r->f09 == 0) {
        func_8010B67C();
    } else {
        func_8010B684(r);
    }
}

extern u32 D_8010D83C[];

void func_8010B6D8(ObjHdr *arg0) {
    u8 *mat;
    VECTOR sv;
    s32 gap[2]; /* unused frame space (the frame has room the locals do not use) */
    s32 rm[8]; /* the rotation matrix as 8 words */
    s32 pad[16]; /* unused frame space */

    if (((StgRec *)arg0)->f08 == 0) {
        ((StgRec *)arg0)->f00 |= 4;
        func_8002F9C4((u8 *)arg0, &((StgRec *)arg0)->f03);
        *(u16 *)&((StgRec *)arg0)->f10 = 0;
        ((StgRec *)arg0)->f40 = 0x808080;
        ((StgRec *)arg0)->f08++;
    }
    PS1_FN(StgFn, D_8010D83C[((StgRec *)arg0)->f03])((StgRec *)arg0);
    mat = (u8 *)arg0 + 0x18; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
    *(u32 *)(mat + 0x00) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x04) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x08) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x0C) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x10) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x14) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x18) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x1C) = 0; /* PS1-layout */
    /* Matching form: the scale vector is stored z, y, x (x, y, z order swaps two stack-store offsets). */
    sv.vz = 0x1000;
    sv.vy = 0x1000;
    sv.vx = 0x1000;
    ScaleMatrix((MATRIX *)mat, &sv);
    /* Matching form: initialize the matrix with word stores; typed MATRIX halfword initialization changes 44 listing lines. */
    rm[0] = 0x1000;
    rm[2] = 0x1000;
    rm[4] = 0x1000;
    rm[1] = 0;
    rm[3] = 0;
    rm[5] = 0;
    rm[6] = 0;
    rm[7] = 0;
    RotMatrixZ(*(s16 *)((u8 *)arg0 + 0xC) /* PS1-layout */, (MATRIX *)rm);
    MulMatrix((MATRIX *)mat, (MATRIX *)rm);
}

extern u32 D_8010D848[];

void func_8010B7EC(ObjHdr *arg0) {
    PS1_FN(StgFn, D_8010D848[((StgRec *)arg0)->f08])((StgRec *)arg0);
    *(u32 *)&((StgRec *)arg0)->f48 = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010B838);

void func_8010BE64(StgFx *fx);
void func_8010BAE8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(arg0)) {
        arg0->f08++;
    }
    if (arg0->f3 == 0) {
        sp = arg0->f38;
    } else {
        sp.x = arg0->f1C;
        sp.y = arg0->f1E;
        sp.z = arg0->f20;
        sp.w = 0;
        if (arg0->f3 != 3) {
            func_8010BE64(arg0);
        }
    }
    func_800341BC((u8 *)&sp, 0x28, 0, 0x8000, arg0->pad1, (u8 *)(StgRec *)arg0 + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", func_8010BBD4);

void func_8010BE64(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}
