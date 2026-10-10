#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"

extern u16 Game_stage;

void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80111EFC();

extern s32 D_800C4C58;

void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_801171D0;
extern StgEnt8 D_801171D8[];

void func_8010E7B8(StgRec *);
void func_8010E7F4(StgRec *);

void func_8010E6D8(StgRec *);

s16 func_8010378C(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_801099CC(void *arg0);

void func_80031988(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern s8 D_800B5320[];
extern u8 D_80116514[];
extern u8 D_801166A4[];
extern u8 D_801166D4[];
extern u8 D_8011671C[];
extern u8 D_8011679C[];
extern u8 D_801167A0[];

void func_8010055C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_80116514);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_801166A4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_801166D4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_8011671C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_8011679C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_801167A0);
    D_800B5320[0] = 0;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801005CC);

void func_80100780(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_801171D0, (u8 *)&D_801171D8[D_800C1B62]);
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u32 D_80116C20[];
extern u8 D_800989F8[];
void func_801007CC(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80116C20[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_80017C30(u32 a);
void func_8001D854(u8 a);
s32 func_8001DA58(u32 a);
extern s16 D_80098A72;
extern u8 D_800B526D;

void func_80100820(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x52) != 0) {
            u8 *flags = &D_800B526D;

            *flags |= 0x40;
            arg0->f04++;
        }
        break;
    case 1:
        func_8001D854(0x10);
        func_80017C30(0xD);
        arg0->f04++;
        break;
    case 2:
        if (D_80098A72 == 0) {
            func_8001DDE4(0x42);
            arg0->f04++;
        }
        break;
    }
}

s32 func_8001DA58(u32 arg0);

void func_801008F0(StgRec *arg0) {
    if (arg0->f04 == 0 && func_8001DA58(0x34) != 0) {
        func_8001DDE4(0x41);
        arg0->f04++;
    }
}

void func_8010094C(StgRec *arg0) {}

void func_8001DF10(void *);
extern u8 D_801171A8[];

void func_80100954(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801171A8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80117188[];

void func_801009A0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80117188);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_801171B0[];

void func_801009EC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801171B0);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80117190[];

void func_80100A38(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80117190);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_801171B8[];

void func_80100A84(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801171B8);
        arg0->f04 = 0xFF;
    }
}

void func_8001E20C(s32 arg0);
extern u8 D_80117198[];

void func_80100AD0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(&D_80117198);
        func_8001E20C(0xA);
        func_8001E20C(0xB);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80100B2C);

void func_8001DA8C(u32 arg0);

void func_80100C6C(StgRec *arg0) {
    if (arg0->f04 == 0 && func_8001DA58(0x34) == 0) {
        func_8001DA8C(0x34);
        func_8001DDE4(0x41);
        arg0->f04++;
    }
}

extern u8 D_801171C0;

void func_80100CD0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(func_8001DA58(0x52) != 0 ? &D_801171C0 : D_801171B8);
        arg0->f04 = 0xFF;
    }
}

void func_8001DF10(void *);
void func_8001E20C(s32);

void func_80100D34(StgRec *arg0) {
    s32 n;

    if (arg0->f04 == 0) {
        func_8001DF10(D_80117198);
        if (func_8001DA58(0x52) != 0) {
            func_8001E20C(0);
            func_8001E20C(1);
            func_8001E20C(6);
            func_8001E20C(7);
            func_8001E20C(8);
            n = 9;
        } else {
            func_8001E20C(0xA);
            func_8001E20C(0xB);
            n = 6;
        }
        func_8001E20C(n);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_801171C8[];

void func_80100DDC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801171C8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_801171A0[];

void func_80100E28(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801171A0);
        arg0->f04 = 0xFF;
    }
}

extern u32 D_80117794[];

void func_80100E74(StgRec *arg0) {
    PS1_FN(StgFn, D_80117794[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80100EB0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80101070);

void func_8010122C(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_801177C4[];

void func_8010124C(StgRec *arg0) {
    PS1_FN(StgFn, D_801177C4[arg0->state])(arg0);
}

extern u8 D_801177D4[][16];
s32 func_8010373C(s32);
void func_80101288(StgRec *arg0) {
    u8 *row = D_801177D4[arg0->f0E & 3];

    arg0->fAC = func_8010373C(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010369C(s32);

void func_801012F8(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010369C(arg0->f02);
        arg0->state++;
    }
}

void func_8010136C(StgRec *arg0) {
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

void func_801013D4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80117814[];

void func_801013F0(StgRec *arg0) {
    PS1_FN(StgFn, D_80117814[arg0->state])(arg0);
}

s16 func_8010378C(StgRec *, s32);

void func_8010142C(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010378C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80117880[][16];
extern u8 D_80117840[];
s32 func_8010374C(u8);
extern u8 D_801178A0[];
void func_80101484(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80117880[0];
    u8 *idx = D_80117840 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010374C(arg0->f02);
        arg0->f44 = func_8010378C(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010373C(arg0->f02);
        row = D_80117880[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010374C(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_801178A0;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_801037DC(StgRec *, s32, s32);
void func_801015E8(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_801037DC(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010373C(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_801016CC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_801016F4(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80101770(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010373C(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010369C(s32);

void func_801017EC(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010369C(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010374C(u8);
void func_80101850(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010373C(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010374C(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80101938(StgRec *arg0) {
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

u8 func_801037DC(StgRec *, s32, s32);
s32 func_8010374C(u8);
void func_801019F4(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_801037DC(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010374C(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010374C(u8);

void func_80101A98(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010374C(arg0->f02);
    }
}

extern u32 D_801178B0[];

void func_80101ADC(StgRec *arg0) {
    PS1_FN(StgFn, D_801178B0[arg0->state])(arg0);
}

void func_80101B18(StgRec *arg0) {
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

extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void func_80101B4C(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_801178DC[0];
    u8 sel = D_801178CC[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_8010378C(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_8010378C(arg0, 1);
            arg0->fAC = func_8010374C(arg0->f02);
        }
        row = D_801178DC[0];
        break;
    case 1:
        arg0->fAC = func_8010373C(arg0->f02);
        row = D_801178DC[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010374C(arg0->f02);
        row = D_801178DC[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80101CB8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80101E8C);

void func_80101FBC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80101FE4(StgRec *arg0) {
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

u8 func_801037DC(StgRec *, s32, s32);
void func_8010208C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_801037DC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010374C(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_8011790C[];

void func_80102118(StgRec *arg0) {
    PS1_FN(StgFn, D_8011790C[arg0->state])(arg0);
}

void func_80102154(StgRec *arg0) {
    arg0->f44 = func_8010378C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801021B0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801023D8);

void func_80102578(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801025A0(StgRec *arg0) {
    if (func_801037DC(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010373C(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80102648(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_801026AC(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010374C(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_80117978[];

void func_801026FC(StgRec *arg0) {
    PS1_FN(StgFn, D_80117978[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80102738(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010373C(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80102824(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010369C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010373C(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_801028F8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010373C(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010373C(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010299C);

u8 func_8010299C(StgRec *);
void func_80102A20(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010299C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80117988[];

void func_80102AE4(StgRec *arg0) {
    PS1_FN(StgFn, D_80117988[arg0->sub.cnt])(arg0);
}

void func_80102B20(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010373C(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80102C0C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010369C(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010373C(arg0->f02);
    }
}

void func_80102CE0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010299C(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80117994[];

void func_80102DA4(StgRec *arg0) {
    PS1_FN(StgFn, D_80117994[arg0->sub.cnt])(arg0);
}

void func_80102DE0(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_801037DC(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010373C(arg0->f02);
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

void func_80102F34(StgRec *arg0) {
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

s32 func_8010373C(s32);

void func_80102F84(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010373C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_801179AC[];

void func_80102FE8(StgRec *arg0) {
    PS1_FN(StgFn, D_801179AC[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80103024);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80103184(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010320C(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010373C(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_801032C4(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010331C(StgRec *arg0) {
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

extern u32 D_801179C0[];

void func_801033F0(StgRec *arg0) {
    PS1_FN(StgFn, D_801179C0[arg0->sub.cnt])(arg0);
}

void func_8010342C(StgRec *arg0) {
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

void func_80103514(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80103594(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010373C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_80103634(StgRec *arg0) {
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

s32 func_8010369C(s32 arg0) {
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

s32 func_8010373C(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010374C(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80117718[];

s16 func_8010378C(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80117718[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801037DC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80103884);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801039B8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80103B3C);

void func_80104104(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80104124);

void func_801044B4(u8 *arg0) {
    s16 temp_v0;
    s16 temp_v0_2;
    u8 *temp_a1;

    temp_v0 = *(s16 *)(arg0 + 0x330);
    temp_a1 = arg0 + 0x2C8;
    if (temp_v0 >= 0x801) {
        *(s16 *)(arg0 + 0x330) = (s16) ((temp_v0 + 0x20) & 0xFFF);
    } else {
        *(s16 *)(arg0 + 0x330) = 0;
        arg0[0x34A] = (u8) (arg0[0x34A] | 1);
    }
    temp_v0_2 = *(s16 *)(temp_a1 + 0x6A);
    if (temp_v0_2 >= 0x801) {
        *(s16 *)(temp_a1 + 0x6A) = (s16) ((temp_v0_2 + 0x20) & 0xFFF);
    } else {
        *(s16 *)(temp_a1 + 0x6A) = 0;
        temp_a1[0x82] = (u8) (temp_a1[0x82] | 2);
    }
    if (temp_a1[0x82] == 3) {
        temp_a1[0x82] = 0;
        temp_a1[0x81] = 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80104548);


/* The record's bytes 0x16 and 0x344..0x34F the handler reads and writes (PS1-layout; the fields are not understood yet). */
typedef struct {
    u8 pad0[0x16];
    s16 f16;
    u8 pad18[0x32C];
    u16 f344;
    u8 pad346[0x5];
    u8 f34B;
    u8 pad34C[0x1];
    u8 f34D;
    u8 pad34E[0x1];
    u8 f34F;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);

void func_8010464C(St19Rec344 *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f344;
    if (temp_v0 != 0) {
        arg0->f344 = (u16) (temp_v0 - 1);
        return;
    }
    if (D_800B51C6[0] <= arg0->f16) {
        arg0->f344 = 0;
        arg0->f34B = 1;
        arg0->f34F = 0;
        arg0->f34D = (u8) (arg0->f34D | 2);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801046A0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80104954);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80104B80);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80104D38);

void func_80104E94(StgRec *arg0) {
    arg0->fAC = 1;
    func_800322A8((u8 *)arg0, 1, 0);
    arg0->f09++;
    func_8001A050(0x1B4, &arg0->pos);
    if (((u8 *)&arg0->sub)[5] & 1) {
        func_800318D8(PS1_P(u8, *(u32 *)&arg0->f310)); /* PS1-layout */
    }
}

void func_80104F04(StgRec *arg0) {
    if (arg0->fA6 & 1) {
        arg0->f46 = 0;
        arg0->f4E = 0x40;
        arg0->f09 += 1;
    }
}

void func_800398F8();
s32 func_8004B414(u8 *);

void func_80104F34(StgRec *arg0) {
    StgPos *p;

    func_8002FEA4((u8 *)arg0, 0, arg0->f46, 0);
    arg0->f46 = (s16) ((u16) arg0->f46 + (u16) arg0->f4E);
    if (func_8004B414((u8 *)arg0) & 0x3000) {
        p = &arg0->pos;
        func_8001A050(0x1B5, p);
        arg0->fAC = 2;
        arg0->f09++;
        func_800322A8((u8 *)arg0, 2, 0);
        func_800398F8(0xF, 0x7D0, 0x1388, p);
        arg0->f334 = 0;
        arg0->pos.y = (s16) ((u16) arg0->pos.y + 0x120);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80104FE8);

void func_8010514C(void) {}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
extern u32 D_80117AB4[];

void func_80105154(ObjHdr *h) {
    PS1_FN(StgFn, D_80117AB4[((StgRec *)h)->f09])((StgRec *)h);
    *(P8 *)((u8 *)(StgRec *)h + 0x2C) = *(P8 *)((u8 *)(StgRec *)h + 0x14); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x34) = *(s32 *)((u8 *)(StgRec *)h + 0x1C); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x38) = *(s32 *)((u8 *)(StgRec *)h + 0x20); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x3C) = *(s32 *)((u8 *)(StgRec *)h + 0x24); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x40) = *(s32 *)((u8 *)(StgRec *)h + 0x28); /* PS1-layout */
    *(P8 *)((u8 *)(StgRec *)h + 0x5C) = *(P8 *)((u8 *)(StgRec *)h + 0x54); /* PS1-layout */
    if ((s8)((StgRec *)h)->f0D == 0) {
        func_80032488((u8 *)(StgRec *)h);
    } else {
        func_80033A28((u8 *)(StgRec *)h);
        func_8003346C((u8 *)(StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010522C);

void func_800334C4(StgRec *);

void func_801052E8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.y = -0x82;
        func_80032538(arg0);
        func_800334C4(arg0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010533C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80105390);

void func_801053B8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.x = -0x6A4;
        arg0->pos.y = -0x14;
        arg0->pos.z = -0x9F6;
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x2D) {
        arg0->f0D = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80105408);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80105474);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010556C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80105818);

void func_80105E10(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80105E30);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010601C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80106238);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801064A0);

s32 func_800302E4(u8 *, u8 *);
extern u8 D_80117AD8[];
extern u8 D_80117ADA[];

void func_801066C0(StgRec *arg0) {
    s32 temp_v0;
    u16 tx;
    u16 tz;
    u8 n;
    u16 tw;

    if (*(u8 *)((u8 *)arg0 + 0x363) & 2) { /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f30C = *(u16 *)(D_80117AD8 + (*(u8 *)((u8 *)arg0 + 0x367) << 2)); /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
        tz = *(u16 *)(D_80117ADA + (*(u8 *)((u8 *)arg0 + 0x367) << 2)); /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
        arg0->f30E = (u16)((StgMove *)arg0)->pos.y;
        arg0->f310 = tz;
        if (*(u8 *)((u8 *)arg0 + 0x363) & 8) { /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
            arg0->f344 = func_800302E4((u8 *)arg0 + 0x14, (u8 *)arg0 + 0x30C); /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
            *(u8 *)((u8 *)arg0 + 0x363) = *(u8 *)((u8 *)arg0 + 0x363) & 0xF7; /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
        }
        *(s32 *)((u8 *)arg0 + 0x348) = arg0->f344; /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
        temp_v0 = func_800302E4((u8 *)arg0 + 0x14, (u8 *)arg0 + 0x30C); /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
        arg0->f344 = temp_v0;
        if ((*(s32 *)((u8 *)arg0 + 0x348) - temp_v0) < 0) { /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
            tx = *(u16 *)(D_80117AD8 + (*(u8 *)((u8 *)arg0 + 0x367) << 2)); /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
            ((StgMove *)arg0)->pos.x = tx;
            n = *(u8 *)((u8 *)arg0 + 9);
            tw = *(u16 *)(D_80117ADA + (*(u8 *)((u8 *)arg0 + 0x367) << 2)); /* PS1-layout: byte views +0x363/+0x367, positions +0x14/+0x30C, word +0x348 */
            *(u8 *)((u8 *)arg0 + 9) = n + 1;
            ((StgMove *)arg0)->pos.z = tw;
        }
    }
}

void func_80032304(StgRec *, s32, s32);

void func_801067D0(StgRec *arg0) {
    if (arg0->fA6 & 0x10) {
        arg0->fAC = 5;
        func_80032304(arg0, 5, 0);
        arg0->f09 += 1;
    }
    if ((u8) arg0->fA6 & 0x20) {
        arg0->fAC = 4;
        func_80032304(arg0, 4, 0);
        arg0->f09 += 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80106860);

void func_80106A8C(StgRec *arg0) {
    u8 temp_a1;

    if (arg0->fA7 == -1) {
        temp_a1 = arg0->f09;
        if ((temp_a1 & 0xFF) == 6) {
            arg0->f09 = 1;
        } else {
            arg0->f09 = temp_a1 + 1;
        }
    }
}

void func_80106AC0(StgRec *arg0) {
    if (arg0->fA7 == -1) {
        arg0->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80106ADC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80106CF4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80107040);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80107090);

void func_80032304(StgRec *, s32, s32);
void func_8001A050(s16, StgPos *);

void func_801070FC(StgRec *arg0) {
    arg0->fAC = 6;
    func_80032304(arg0, 6, 0);
    arg0->f09 = (u8) (arg0->f09 + 1);
    func_8001A050(0x1B4, &arg0->pos);
}

void func_8010714C(StgRec *arg0) {
    if (arg0->fA6 & 1) {
        arg0->f44 = 0x4C;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

void func_8005D6E8(u8 *);

void func_80107178(StgRec *arg0) {
    if (arg0->fA7 != -1) {
        if ((u8) arg0->fA6 & 2) {
            arg0->f44 = 0x6C;
        }
        func_8002FFC4((s16 *)((u8 *)arg0 + 0x14), (s32 *)((u8 *)arg0 + 0x1C), (arg0->f56 + 0x800) & 0xFFF, arg0->f44, 0, 0);
        return;
    }
    arg0->f09 = (u8) (arg0->f09 + 1);
    func_8005D6E8((u8 *)arg0);
    arg0->f35E = 0x78;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010720C);

void func_801073C4(void) {}

extern u32 D_80117BD4[];

void func_801073CC(ObjHdr *h) {
    PS1_FN(StgFn, D_80117BD4[((StgRec *)h)->f09])((StgRec *)h);
    *(P8 *)((u8 *)(StgRec *)h + 0x2C) = *(P8 *)((u8 *)(StgRec *)h + 0x14); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x34) = *(s32 *)((u8 *)(StgRec *)h + 0x1C); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x38) = *(s32 *)((u8 *)(StgRec *)h + 0x20); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x3C) = *(s32 *)((u8 *)(StgRec *)h + 0x24); /* PS1-layout */
    *(s32 *)((u8 *)(StgRec *)h + 0x40) = *(s32 *)((u8 *)(StgRec *)h + 0x28); /* PS1-layout */
    *(P8 *)((u8 *)(StgRec *)h + 0x5C) = *(P8 *)((u8 *)(StgRec *)h + 0x54); /* PS1-layout */
    if ((s8)((StgRec *)h)->f0D == 0) {
        func_80032488((u8 *)(StgRec *)h);
    } else {
        func_80033A28((u8 *)(StgRec *)h);
        func_8003346C((u8 *)(StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801074A4);

void func_80107560(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.y = -0x50;
        func_80032538(arg0);
        func_800334C4(arg0);
        arg0->state += 1;
    }
}

void func_801075B4(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.y = 0;
        func_80032538(arg0);
        func_800334C4(arg0);
        arg0->state += 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80107608);

void func_80107630(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.x = -0x6A4;
        arg0->pos.y = 0;
        arg0->pos.z = -0x9F6;
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x2D) {
        arg0->f0D = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010767C);

extern u32 D_80117EBC[];

void func_801076E8(StgRec *arg0) {
    PS1_FN(StgFn, D_80117EBC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80107724);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80107898);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80107DD4);

void func_80108018(u8 *arg0) {
    func_80031824(arg0);
}

void func_80108038(StgRec *arg0) {
    arg0->f08 = 1;
}

void func_80108044(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f35E - 1;
    arg0->f35E = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        arg0->f08 = 1;
    }
}

void func_80108D18();

void func_8010806C(StgRec *arg0) {
    u16 temp_v1;

    temp_v1 = (u16)arg0->f35E;
    arg0->f35E = (s16)(temp_v1 + 1);
    if (temp_v1 != 0) {
        func_80108D18();
        if (arg0->fA7 < 0) {
            arg0->f08 = 1;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801080C0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108270);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108374);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801085A4);

void func_801086F0(StgRec *arg0) {
    s32 temp_v0;

    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f64);
    arg0->f56 = (s16) (((u16)arg0->f56 + temp_v0) & 0xFFF);
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->f08 = 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108750);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010896C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108CAC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108D18);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108DB4);

extern u32 D_8011804C[];

void func_80108F20(StgRec *arg0) {
    PS1_FN(StgFn, D_8011804C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80108F5C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80109304);

void func_8010977C(void) {}

void func_80109784(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

void func_801097A8(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_801097D8(void) {}

void func_801097E0(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

void func_80109834(void *arg0) {
    func_801099CC(arg0);
}

void func_80109854(void *arg0) {
    func_801099CC(arg0);
}

extern u8 D_80117F17[];
extern u8 D_80117F19[];
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_80109874(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, D_80117F17[arg0->f03 * 0x2C], 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xC4, /* PS1-layout */ D_80117F19[arg0->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    arg0->fC4 = 0;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010991C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801099CC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80109A38);

extern u32 D_80118070[];
void func_80109B18(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80118070[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80109BB4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80109D78);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80109FE0);

void func_8010A04C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8010A08C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80118094[];

void func_8010A0BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80118094[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A0F8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A1EC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A298);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A6D8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A78C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A86C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010A924);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010ABC0);

extern u32 D_80118164[];

void func_8010AEBC(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80118164[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010AEF8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B040);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B158);

void func_8010B320(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B340);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B474);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B4EC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B64C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010B7F4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010BC00);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010BD20);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010BD8C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010BE34);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010BF7C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C034);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C18C);

void func_8010C248(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_8011822C[];

void func_8010C268(StgRec *arg0) {
    PS1_FN(StgFn, D_8011822C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C2A4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C55C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C5C8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C6F0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C75C);

void func_8010C880(void) {}

void func_8010C888(void) {}

extern u32 D_80118258[];
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

void func_8010C890(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgPos p;

    func_80051B68((u8 *)arg0, 7, 0, 0);
    PS1_FN(StgFn, D_80118258[arg0->f08])(arg0);
    p = arg0->f38;
    p.y -= 0x50;
    func_800341BC((u8 *)&p, 0x64, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);
    *(u32 *)&arg0->f48 = 0;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010C950);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010CAAC);

extern u32 D_80118264[];

void func_8010CB64(StgRec *arg0) {
    PS1_FN(StgFn, D_80118264[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010CBA0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010CCF0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010CFF8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010D578);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010D5C4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010D62C);

void func_8010D6D8(u8 arg0, u8 arg1) {
    s32 t;
    if (Game_stage == 0x105) {
        t = arg0 * 4 + 0x681;
        func_8001DA8C(t + arg1);
    }
}

extern u32 D_80118290[];

void func_8010D718(StgRec *arg0) {
    PS1_FN(StgFn, D_80118290[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010D754);

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
extern u32 D_801182D0[];
extern u32 D_8011829C[];

void func_8010D804(StgRec *arg0) {
    P8 sp28;

    PS1_FN(StgFn, D_8011829C[arg0->f03])(arg0);
    if (arg0->f03 != 2) {
        func_80051B68((u8 *)arg0, 7, 0, 0);
        sp28 = *(P8 *)((u8 *)arg0 + 0x38); /* PS1-layout */
        sp28.b -= 0x2D;
        func_800341BC((u8 *)&sp28, 0x28, 0, 0x8000, ((u8 *)arg0)[1], (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
        *(s32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    }
}

void func_80031A4C(u8 *);
void func_8010D8D4(StgRec *arg0) {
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

extern u32 D_801182A8[];

void func_8010D950(StgRec *arg0) {
    PS1_FN(StgFn, D_801182A8[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010D98C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010DA30);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010DC10);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010DDB4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010DE8C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010DF18);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E110);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E198);


void func_8010E260(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    P8 sp28;

    func_80051B68((u8 *)arg0, 7, 0, 0);
    PS1_FN(StgFn, D_801182D0[arg0->f08])(arg0);
    sp28 = *(P8 *)((u8 *)arg0 + 0x38); /* PS1-layout */
    sp28.b -= 0x2D;
    func_800341BC((u8 *)&sp28, 0x32, 0, 0x8000, ((u8 *)arg0)[1], (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E320);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E3C4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E404);

void func_8010E5F0(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E66C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E6D8);

void func_8010E764(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_8010E6D8(arg0);
}

void func_8010E798(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_801182EC[];

void func_8010E7B8(StgRec *arg0) {
    PS1_FN(StgFn, D_801182EC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E7F4);

/* An object-loop handler (D_8011671C[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010E93C(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_8010E7B8((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_8010E7F4((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010E99C);

extern u32 D_801182F8[];
extern u32 D_80118300[];

void func_8010EAA4(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, D_80118300[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, D_801182F8[((StgRec *)h)->f08])((StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010EB10);

extern s32 D_80118308[];

void func_8010EC34(StgRec *arg0) {
    s32 *f18 = (s32 *)((u8 *)arg0 + 0x18); /* PS1-layout */

    switch (arg0->f03) {
    case 0:
        if (arg0->f0B < 0x3F) {
            if (arg0->f0B < 0x21) {
                *f18 -= D_80118308[(s8)arg0->f0E] * 4;
            }
        } else {
            *f18 += D_80118308[(s8)arg0->f0E] * 8;
        }
        break;
    case 1:
        if (arg0->f0B >= 0xE1) {
            *f18 += D_80118308[(s8)arg0->f0E] * 8;
        }
        break;
    }
    arg0->f0B--;
    if (arg0->f0B == 0) {
        arg0->f08++;
    }
}

void func_8010ED08(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

extern u32 D_80118328[];
extern u32 D_80118338[];

void func_8010ED28(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, D_80118328[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, D_80118338[((StgRec *)h)->f03])((StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010ED94);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010EE8C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010EFC8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F0EC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F22C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F354);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F404);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F530);

extern u32 D_80118348[];

void func_8010F5EC(StgRec *arg0) {
    PS1_FN(StgFn, D_80118348[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F628);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F8B8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010F91C);

void func_8010FA00(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010FA54);

extern u32 D_80118480[];

void func_8010FAC4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80118480[arg0->f3])(arg0);
}

extern u32 D_80118488[];

void func_8010FB00(StgRec *arg0) {
    PS1_FN(StgFn, D_80118488[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010FB3C);

extern u8 D_8011835C[];

void func_8010FBF4(StgRec *arg0) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
        arg0->f0E = (u8) (arg0->f0E + 1);
    }
    if (D_8011835C[arg0->f0C * 2] <= D_800C4C50) {
        arg0->f08 = 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010FC58);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010FCD4);

extern u32 D_80118494[];

void func_8010FE88(StgRec *arg0) {
    PS1_FN(StgFn, D_80118494[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8010FEC4);

extern u16 D_80118370[];

void func_8010FFB0(StgRec *arg0) {
    if ((u8)D_80118370[arg0->f0C] <= D_800C4C50) {
        arg0->f08 = 2;
        arg0->f00 = arg0->f00 | 6;
    }
}

extern u8 D_80118371[];

void func_8010FFF8(StgRec *arg0) {
    if (D_800C4C50 == D_80118371[arg0->f0C * 2]) {
        func_80031988((u8 *)arg0);
    }
}

extern u32 D_801184A0[];
extern u32 D_801184A8[];

void func_80110040(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, D_801184A0[((StgRec *)h)->f08])((StgRec *)h);
    } else {
        PS1_FN(StgFn, D_801184A8[((StgRec *)h)->f08])((StgRec *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801100AC);

void func_80110200(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110220);

void func_80110380(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

extern u32 D_80118510[];

void func_801103A0(StgRec *arg0) {
    PS1_FN(StgFn, D_80118510[arg0->f04])(arg0);
}

void Cd_enqueue_4_id(u32);
void func_8001B314(void);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001E6C0(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
void func_8002EE90(s32, s32);
void func_80111C08(s32);
s32 func_80042238(u8 *);
u8 *func_8001EAE8(u8 *);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern u8 D_800B55F8;
extern s8 D_800B5224;
extern s8 D_800B5226;
extern s16 D_800B55F0;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s32 D_800B55D8;
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u32 D_800BC7F0;
extern u8 D_80118544[];
extern s32 D_8011856C[0x14]; /* a camera script */
extern s32 D_801185BC[0x1F7]; /* a camera script */
extern u32 D_80118D98[];
extern u32 D_80118DA8[];

void func_801103DC(StgRec *arg0) {
    u8 *player = D_800B51B0;

    switch (arg0->f05) {
    case 0:
        func_8002EE90(0x7E, 0x80);
        func_8001B314();
        func_8001E6C0(0, 0, 0);
        arg0->state = 0x80;
        *(u32 *)&arg0->f0C = 0; /* PS1-layout */
        arg0->f0B = 0;
        D_800BC7F0 = PS1_A(&D_8011856C);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80118D98);
        func_8001EAE8(&D_80118544[0]);
        func_8001EAE8(&D_80118544[0x14]);
        arg0->f05++;
        break;
    case 1:
        if (func_80042238(player) != 0) {
            D_800B51B8 = 3;
            D_800B51B9 = 1;
            D_800B55F8 = 0x30;
            D_800B5226 = 0;
            D_800B5224 = 0;
            D_800B55E8 = 0;
            D_800B55EA = 0;
            D_800B55EC = 0;
            D_800B55D8 = 0;
            D_800B55DC = 0;
            D_800B55E0 = 0;
            D_800B55F0 = 0;
            D_800B55F2 = 0;
            D_800B55F4 = 0;
            D_800B526D |= 0x10;
            player[0] &= 0xFD;
            func_80111C08(0);
            arg0->f05++;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            Cd_enqueue_4_id(0x20000019);
            arg0->f05++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(&D_801185BC);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80118DA8);
            arg0->f05 = 0;
            arg0->f06 = 0;
            arg0->f07 = 0;
            arg0->state &= 3;
            arg0->f04++;
        }
        break;
    }
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110630);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801106C4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801108C8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801109C0);

void func_80110AB8(void) {}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110AC0);

u8 *func_8001EAE8(u8 *arg0);
extern s32 D_8011851C;
void func_80111C08();
void func_80111C6C();

void func_80110BD0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f2C)->f09 = 1;
        PS1_P(StgRec, arg0->f2C)->state = 0;
        PS1_P(StgRec, arg0->f30)->f09 = 1;
        PS1_P(StgRec, arg0->f30)->state = 0;
        func_80111C08(9);
        break;
    case 0x3A:
        func_8001EAE8((u8 *)&D_8011851C);
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        PS1_P(StgRec, arg0->f24)->state = 0;
        break;
    }
    func_80111C6C(D_800B51B0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110C88);

void func_80111C08(s32);
void func_80111C6C(u8 *);
extern u8 D_800B55F8;

void func_80110CCC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55F8 = 0x83;
        func_80111C08(0xA);
    }
    func_80111C6C(D_800B51B0);
}

void func_80110D14(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 v;

    v = arg0->f10;
    switch (v) {
    case 0:
        PS1_P(StgRec, arg0->f24)->f09 = 3;
        PS1_P(StgRec, arg0->f24)->state = 0;
        func_80111C08(0xA);
        break;
    case 10:
        D_800B55F8 = 0x84;
        func_80111C08(0xB);
        break;
    case 0x14:
        func_80111C08(0xC);
        break;
    }
    func_80111C6C(D_800B51B0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110DAC);

extern s32 D_800B55D8;
extern s16 D_800B55E8;

void func_80110DF0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E8 = -0xB4;
        D_800B55D8 = 0xFF4C0000;
        func_80111C08(0xE);
    }
    func_80111C6C(D_800B51B0);
}

extern s32 D_800B55DC;
extern s16 D_800B55EA;

void func_80110E44(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    switch (arg0->f10) {
    case 5:
        D_800B55EA = -7;
        D_800B55DC = 0xFFF90000;
        D_800B55F8 = 0x85;
        func_80111C08(0xF);
        PS1_P(StgRec, arg0->f24)->f09 = 5;
        PS1_P(StgRec, arg0->f24)->state = 0;
        break;
    case 0x0A:
        func_80111C08(0x10);
        break;
    case 0x5C:
        func_80111C08(0x11);
        break;
    }
    func_80111C6C(D_800B51B0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110F00);

void func_80110F44(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        D_800B55E8 = -0xB4;
        D_800B55D8 = 0xFF4C0000;
        D_800B55F8 = 0x86;
        func_80111C08(0x11);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 7;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        func_80111C08(0x12);
    }
    func_80111C6C(D_800B51B0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80110FE0);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111024);

extern s16 D_800B55E8;
extern s16 D_800B55EC;
extern s32 D_800B55D8;
extern s32 D_800B55E0;

void func_801110B4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E8 = -0xF0;
        D_800B55EC = 0x64;
        D_800B55D8 = -0xF00000;
        D_800B55E0 = 0x640000;
        func_80111C08(0);
        PS1_P(StgRec, arg0->f24)->f09 = 0xA;
        PS1_P(StgRec, arg0->f24)->state = 0;
    }
    func_80111C6C(D_800B51B0);
}

void func_80111144(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 0xB;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x82) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 0xC;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
}

extern u8 D_800B55F8;

void func_8011119C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 temp_v1;
    s32 var_a0;

    temp_v1 = arg0->f10;
    switch (temp_v1) {                              /* irregular */
    case 0x0:
        D_800B55F8 = 0x87;
        var_a0 = 0x14;
        func_80111C08(var_a0);
        break;
    case 0x18:
        func_80111C08(0x19);
        break;
    case 0x4A:
    case 0x64:
        func_80111C08(0x15);
        break;
    }
    func_80111C6C(D_800B51B0);
}

void func_8011122C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        PS1_P(StgRec, arg0->f24)->f09 = 0xD;
        PS1_P(StgRec, arg0->f24)->state = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_8011125C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801113C4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111458);

extern s32 D_800BC7D4;
extern s16 D_80118E88[];

void func_80111564(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f00 |= 2;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f00 |= 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f09 = 1;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f09 = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x3C) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f09 = 3;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 0;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111634);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801117A8);

void func_80111DE4(s32 arg0);
extern s32 D_800BC7D4;
extern s16 D_80118E88[];

void func_801119DC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 1) {
        func_80111DE4(1);
        PS1_P(StgRec, arg0->f2C)->f09 = 5;
        PS1_P(StgRec, arg0->f2C)->state = 0;
        PS1_P(StgRec, arg0->f30)->f09 = 5;
        PS1_P(StgRec, arg0->f30)->state = 0;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}

void func_8002EE90(s32 a, s32 b);

void func_80111A78(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8002EE90(0x60, 0x80);
        func_80111DE4(2);
    }
    if (((StgRec *)h)->f10 == 0x46) {
        ((StgRec *)h)->f06 = 0;
        D_800BC7D4 = 0;
    }
    if (((StgRec *)h)->f06 != 0) {
        D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 15);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111B1C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111C08);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111C6C);

u8 *func_80031418(void);

void func_80111D50(void) {
    u8 *temp_v0;

    temp_v0 = func_80031418();
    if (temp_v0 != 0) {
        temp_v0[0x0] = 1;
        temp_v0[0x2] = 0x41;
        *(s16 *)(temp_v0 + 0x14) = -0x3E8;
        *(s16 *)(temp_v0 + 0x16) = -1;
        *(s16 *)(temp_v0 + 0x18) = -0x99C;
        *(s16 *)(temp_v0 + 0x56) = 0x400;
        temp_v0[0x4] = 0;
        temp_v0[0x3] = 0;
        temp_v0[0xC] = 0;
        temp_v0[0xD] = 0;
        temp_v0[0xE] = 0;
        temp_v0[0xF] = 0;
        *(s32 *)(temp_v0 + 0x1C) = (s32) ((u32) *(s16 *)(temp_v0 + 0x14) << 16);
        *(s32 *)(temp_v0 + 0x20) = (s32) ((u32) *(s16 *)(temp_v0 + 0x16) << 16);
        *(s32 *)(temp_v0 + 0x24) = (s32) ((u32) *(s16 *)(temp_v0 + 0x18) << 16);
    }
}

extern u32 D_8011F4A8[];

void func_80111DE4(s32 arg0) {
    s32 i;
    StgRec *rec;

    i = 0;
    do {
        rec = (StgRec *)func_80031618();
        if (rec != NULL) {
            D_8011F4A8[i] = PS1_A(rec);
            rec->f00 = 1;
            rec->f02 = 0x1F;
            rec->f03 = arg0;
            rec->f0C = i;
            rec->f0D = 0;
            rec->f0E = 0;
            rec->f0F = 1;
            rec->f09 = i;
            rec->state = 0;
        }
        i++;
    } while (i < 2);
}

extern u8 D_8011F4D6;
extern u8 D_8011F4D4;
extern s8 D_8011F4D5;
extern u32 D_801196B0[];
extern u32 D_8011F4CC;
void func_80111E84(s32 arg0) {
    u32 *p = &D_801196B0[arg0];

    D_8011F4D6 = 0;
    D_8011F4D4 = 0;
    D_8011F4D5 = -1;
    D_8011F4CC = *p;
}

extern u8 D_8011F4D9;
extern u8 D_8011F4D7;
extern s8 D_8011F4D8;
extern u32 D_801197A8[];
extern u32 D_8011F4D0;
void func_80111EC0(s32 arg0) {
    u32 *p = &D_801197A8[arg0];

    D_8011F4D9 = 0;
    D_8011F4D7 = 0;
    D_8011F4D8 = -1;
    D_8011F4D0 = *p;
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111EFC);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80111FE4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80112048);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80112328);

void func_801123F8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80111E84(0);
        func_80111EC0(0);
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        func_80111E84(0);
        func_80111EC0(0);
    }
    func_80111EFC();
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80112464);

void func_8011251C(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 4;
        temp_v1->state = 0;
    }
}

void func_80111EFC();

void func_80112544(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0xA) {
        func_80111E84(2);
    }
    if (arg0->f10 == 0x19) {
        func_80111EC0(2);
        D_800B55F8 = 0x83;
    }
    func_80111EFC();
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801125AC);

void func_801126CC(StgHdlRec *h) {
    StgRec *temp_a1;

    if (((StgRec *)h)->f10 == 0) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f2C);
        temp_a1->f09 = 2;
        temp_a1->state = 0;
        temp_a1->f00 = (u8) (temp_a1->f00 | 2);
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a1->f09 = 0xA;
        temp_a1->state = 0;
    }
    if (((StgRec *)h)->f10 == 5) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a1->state = 2;
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f2C);
        temp_a1->state = 2;
    }
}

void func_80112738(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 0xB;
        temp_v1->state = 0;
    }
    if (arg0->f10 == 0xA) {
        PS1_P(StgRec, arg0->f28)->state = 2;
    }
}

void func_8011277C(StgHdlRec *h) {
    StgRec *c;

    if (((StgRec *)h)->f10 == 0) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f09 = 0xC;
        c->state = 0;
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 3;
        c->state = 0;
        c = PS1_P(StgRec, ((StgRec *)h)->f30);
        c->f09 = 1;
        c->state = 0;
        c->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 8) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f10C = 0x14;
        c->pad115[0x03] = 0x15;
    }
    if (((StgRec *)h)->f10 == 0x50) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f09 = 0xD;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x55) {
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 4;
        c->state = 0;
        c = PS1_P(StgRec, ((StgRec *)h)->f30);
        c->state = 2;
    }
    if (((StgRec *)h)->f10 == 0x58) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f10C = 5;
        c->pad115[0x03] = 8;
    }
    if (((StgRec *)h)->f10 == 0x62) {
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 5;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x6D) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f09 = 0xE;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x82) {
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 6;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x98) {
        c = PS1_P(StgRec, ((StgRec *)h)->f30);
        c->f09 = 2;
        c->state = 0;
    }
}

void func_80111E84(s32 a);
void func_80111EC0(s32 a);
extern u8 D_800B55F8;

void func_801128E8(StgHdlRec *h) {
    StgRec *r;

    if (((StgRec *)h)->f10 == 0) {
        D_800B55F8 = 0x80;
    }
    if (((StgRec *)h)->f10 == 1) {
        func_80111E84(3);
        func_80111EC0(0);
    }
    if (((StgRec *)h)->f10 == 0xA) {
        func_80111E84(4);
    }
    if (((StgRec *)h)->f10 == 0x28) {
        func_80111EC0(4);
        D_800B55F8 = 0x84;
    }
    if (((StgRec *)h)->f10 == 0x190) {
        r = PS1_P(StgRec, ((StgRec *)h)->f28);
        r->f09 = 0xF;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f09 = 7;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f30);
        r->f09 = 3;
        r->state = 0;
    }
    func_80111EFC();
}

void func_801129C8(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;
    StgRec *temp_v1_3;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 0xF;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f2C);
        temp_v1_2->f09 = 7;
        temp_v1_2->state = 0;
        temp_v1_3 = PS1_P(StgRec, arg0->f30);
        temp_v1_3->f09 = 3;
        temp_v1_3->state = 0;
    }
}

void func_80112A10(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 8;
        temp_v1->state = 0;
    }
}

void func_80112A38(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 0x10;
        temp_v1->state = 0;
    }
}

void func_80112A60(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 9;
        temp_v1->state = 0;
    }
}

void func_80112A88(StgHdlRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (((StgRec *)arg0)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)arg0)->f28);
        temp_v1->f09 = 0x11;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, ((StgRec *)arg0)->f30);
        temp_v1_2->f09 = 4;
        temp_v1_2->state = 0;
    }
    if (((StgRec *)arg0)->f10 == 0x6E) {
        PS1_P(StgRec, ((StgRec *)arg0)->f30)->state = 2;
    }
}

void func_80112ADC(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 0xA;
        temp_v1->state = 0;
    }
}

void func_80112B04(StgHdlRec *h) {
    StgRec *r;

    if (((StgRec *)h)->f10 == 0) {
        r = PS1_P(StgRec, ((StgRec *)h)->f28);
        r->f09 = 0x12;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f09 = 0xB;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f30);
        r->f09 = 5;
        r->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xA0) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->state = 1;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 3;
    }
    if (((StgRec *)h)->f10 == 0xB9) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->state = 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 1;
    }
    if (((StgRec *)h)->f10 == 0xC8) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->state = 2;
    }
    if (((StgRec *)h)->f10 == 0xE6) {
        r = PS1_P(StgRec, ((StgRec *)h)->f30);
        r->f09 = 5;
        r->state = 0;
    }
}

extern u32 D_800BC7F0;
extern u8 D_801190D8[];
extern u8 D_801197C0[];
extern u8 D_8011909C[];

void func_80112BD8(StgHdlRec *arg0) {
    s32 i;
    StgRec *p;
    u8 *s;

    D_800BC7F0 = PS1_A(&D_801190D8);
    arg0->fA4 = PS1_A(&D_801197C0);
    i = 0;
    do {
        p = (StgRec *)func_80031618();
        if (p != 0) {
            p->f00 = 1;
            p->f02 = 0x1B;
            p->f03 = 0;
            p->f0C = i;
        }
        i += 1;
    } while (i < 9);
    i = 0;
    do {
        p = (StgRec *)func_80031618();
        if (p != 0) {
            p->f00 = 1;
            p->f02 = 0x1B;
            p->f03 = 1;
            p->f0C = i;
        }
        i += 1;
    } while (i < 0xC);
    i = 0;
    s = D_8011909C;
    do {
        func_8001EAE8(s);
        i += 1;
        s += 0x14;
    } while (i < 3);
}

void func_80112CC0(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80112D00);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80113048);

void func_8002F9C4(u8 *a, u8 *b);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
/* A 0x14-byte record the caller allocates (PS1-layout: the offsets are in the names; the fields are not understood yet). */
typedef struct {
    s16 f00;
    s16 f02;
    s16 f04;
    s16 f06;
    s16 f08;
    s16 f0A;
    s32 f0C;
    s32 f10;
} St19Rec14;
PS1_LAYOUT(St19Rec14, 0x14);
void func_801139E4(void *, St19Rec14 *, s32);

void func_80113134(StgRec *arg0) {
    u8 *sub = arg0->f4E0;

    if (arg0->state == 0) {
        arg0->f54 = 0;
        arg0->f56 = 0;
        arg0->f58 = 0;
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, &arg0->f03);
        func_800322A8((u8 *)arg0, 2, 0);
        func_801139E4((u8 *)arg0, (St19Rec14 *)sub, 0);
        arg0->f0D = 0;
        arg0->f0E++;
        arg0->f09++;
        arg0->state++;
    }
}

extern s32 D_800C4C58;

void func_801131F0(u8 *arg0) {
    u8 *buf;

    buf = arg0 + 0x4E0;
    switch (D_800C4C58) {
    case 0x5A:
        func_801139E4(arg0, (St19Rec14 *)buf, 1);
        *(s8 *)(arg0 + 0x0E) = 0;
        break;
    case 0x9B:
        func_800322A8(arg0, 3, 0);
        break;
    }
    if (*(s8 *)(arg0 + 0x0E) != 0) {
        *(u16 *)(arg0 + 0x18) = (u16)(*(u16 *)(arg0 + 0x18) - 3);
    }
}

void func_8011327C(StgRec *arg0) {
    s32 *mode;
    u8 *s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        func_801139E4(arg0, (St19Rec14 *)s1, 4);
        arg0->f108 = 0x13;
        arg0->pos.x = -100;
        *(s16 *)((u8 *)arg0 + 0x18) = 100; /* PS1-layout */
        arg0->f56 = 0x400;
        arg0->f0D = 0;
        arg0->state++;
    }
    mode = &D_800C4C58;
    if (*mode == 0xA) {
        func_801139E4(arg0, (St19Rec14 *)s1, 8);
    }
    if (*mode == 0x16) {
        func_801139E4(arg0, (St19Rec14 *)s1, 7);
    }
}

void func_80113350(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->f108 = 4;
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 7);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    if (D_800C4C58 == 0xA) {
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 8);
    }
}


void func_801133E0(void *arg0) {
    s32 var_a2;
    u8 *var_a1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */

    switch (D_800C4C58) {
    case 0x28:
    case 5:
        var_a2 = 0xB;
        break;
    case 0x14:
        var_a2 = 0xC;
        break;
    case 0x5A:
        var_a2 = 0xD;
        break;
    case 0x69:
        var_a2 = 0xE;
        break;
    default:
        return;
    }
    func_801139E4(arg0, (St19Rec14 *)var_a1, var_a2);
}

void func_80113460(StgRec *arg0) {
    u8 *var_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->f0D = 0;
        arg0->state++;
    }
    if (D_800C4C58 == 0xA || D_800C4C58 == 0x1E) {
        func_801139E4(arg0, (St19Rec14 *)var_s1, 0xF);
    }
}

void func_801134E4(StgRec *arg0) {
    u8 *sub = arg0->f4E0;
    s32 stage = D_800C4C58;

    if (stage == 0x1E || (stage < 0x1F ? stage == 1 : (stage == 0x32 || stage == 0x50))) {
        func_801139E4((u8 *)arg0, (St19Rec14 *)sub, 0x11);
    }
}

void func_80113548(StgRec *arg0) {
    u8 *temp_s1;
    s32 *temp_s2;

    temp_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x12);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    temp_s2 = &D_800C4C58;
    if (*temp_s2 == 5) {
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x13);
    }
    if (*temp_s2 == 0x3C) {
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x12);
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801135FC);

void func_801136DC(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.z = 0x12C;
        arg0->f0D = 0;
        arg0->state += 1;
    }
}

void func_80113708(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 9, 0);
        func_801139E4(arg0, (St19Rec14 *)t, 0x18);
        arg0->pos.z = 0x64;
        arg0->f0D = 0;
        arg0->state++;
    }
    switch (D_800C4C58) {
    case 0x69:
    case 0xA:
        func_801139E4(arg0, (St19Rec14 *)t, 0x19);
        break;
    case 0x50:
        func_801139E4(arg0, (St19Rec14 *)t, 0x1A);
        break;
    case 0xAA:
        func_801139E4(arg0, (St19Rec14 *)t, 0x18);
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801137F0);

void func_80113874(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    switch (D_800C4C58) {
    case 0x9B:
        func_800322A8((u8 *)arg0, 0xB, 0);
        arg0->f114 = 0x14;
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x1B);
        arg0->f0D = 0;
        break;
    case 0xAA:
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x1C);
        break;
    case 0xC8:
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x1D);
        break;
    }
}

void func_80113930(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    if (arg0->state == 0) {
        arg0->pos.x = 0x3C;
        arg0->pos.y = 0;
        arg0->pos.z = 0x96;
        arg0->f56 = 0;
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f114 = 7;
        func_801139E4(arg0, (St19Rec14 *)temp_s1, 0x1F);
        arg0->f0D = 0;
        arg0->f0E = (u8) (arg0->f0E + 1);
        arg0->state = (u8) (arg0->state + 1);
    }
    if ((s8) arg0->f0E != 0) {
        arg0->pos.z = (s16) (arg0->pos.z - 8);
    }
}

extern s32 D_80119AE0[];
extern s32 D_80119B60[];

void func_801139E4(void *arg0, St19Rec14 *arg1, s32 arg2) {
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f0C = D_80119AE0[arg2];
    arg1->f10 = D_80119B60[arg2];
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80113A2C);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80113B78);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80113BDC);

void func_80113C30(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x5A;
        arg0->pos.y = -0x23;
        arg0->pos.z = 0x154;
        arg0->f56 = -0x1C0;
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_80113CEC(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    u8 temp_v1;

    temp_v1 = arg0[0x0A];
    switch (temp_v1) {                              /* irregular */
    case 0:
        *(s16 *)(arg0 + 0x14) = -0x1E;
        *(s16 *)(arg0 + 0x16) = -1;
        *(s16 *)(arg0 + 0x18) = 0x122;
        *(s16 *)(arg0 + 0x56) = -0x200;
        func_800322A8(arg0, 3, 0);
        arg0[0x0A] = (u8) (arg0[0x0A] + 1);
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        return;
    }
}

void func_80113D78(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    u8 temp_v1;

    temp_v1 = arg0[0x0A];
    switch (temp_v1) {                              /* irregular */
    case 0:
        *(s16 *)(arg0 + 0x14) = -0x1E;
        *(s16 *)(arg0 + 0x16) = -1;
        *(s16 *)(arg0 + 0x18) = 0x122;
        *(s16 *)(arg0 + 0x56) = -0x3C0;
        func_800322A8(arg0, 4, 0);
        arg0[0x0A] = (u8) (arg0[0x0A] + 1);
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        return;
    }
}

void func_80113E04(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    u8 temp_v1;

    temp_v1 = arg0[0x0A];
    switch (temp_v1) {                              /* irregular */
    case 0:
        *(s16 *)(arg0 + 0x14) = -0x1E;
        *(s16 *)(arg0 + 0x16) = -1;
        *(s16 *)(arg0 + 0x18) = 0x122;
        *(s16 *)(arg0 + 0x56) = 0x400;
        func_800322A8(arg0, 5, 0);
        arg0[0x0A] = (u8) (arg0[0x0A] + 1);
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        return;
    }
}

void func_80113E90(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x1E;
        arg0->pos.y = -1;
        arg0->pos.z = 0x122;
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x -= 2;
        return;
    }
}

void func_80113F24(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x4B0;
        func_80032488(arg0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x--;
        return;
    }
}

void func_80113FA0(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)arg0);
        return;
    }
}

void func_8011400C(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)arg0);
        return;
    }
}

void func_80114078(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 9, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)arg0);
        return;
    }
}

void func_801140E4(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0xA5A;
        arg0->f56 = 0x4FC;
        *(s16 *)((u8 *)arg0 + 0x18) = 0x15E; /* PS1-layout */
        func_800322A8((u8 *)arg0, 0xA, 0);
        arg0->state = 2;
        break;
    case 1:
        func_800322A8((u8 *)arg0, 0xB, 0);
        arg0->state = 3;
        break;
    case 2:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        break;
    case 3:
        func_80032488((u8 *)arg0);
        break;
    }
}

extern u32 D_80119D20[];

void func_801141B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80119D20[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801141F4);

extern u32 D_80119CCC[];
void func_80114668(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80119CCC[arg2];
}

extern u32 D_80119D00[];
void func_80114690(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80119D00[arg2];
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801146B8);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80114800);

void func_80114864(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x50;
        arg0->pos.y = -1;
        arg0->pos.z = 0x258;
        arg0->f56 = -0x300;
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_80114920(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x50;
        arg0->pos.y = -1;
        arg0->pos.z = 0x258;
        arg0->f56 = 0x480;
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x -= 2;
        return;
    }
}

void func_801149BC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x514;
        func_80032488(arg0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x--;
        return;
    }
}

void func_80114A38(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x672;
        arg0->pos.y = -0xA;
        arg0->pos.z = 0x28A;
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_80114AEC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x9F6;
        arg0->pos.z = 0x186;
        arg0->f56 = 0x200;
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

extern u32 D_80119D50[];

void func_80114BA0(StgRec *arg0) {
    PS1_FN(StgFn, D_80119D50[arg0->f09])(arg0);
}

void func_8002F9C4(u8 *a, u8 *b);

void func_80114BDC(ObjHdr *h) {
    u8 *b = (u8 *)(StgRec *)h; /* PS1-layout */

    *(P8 *)(b + 0x2C) = *(P8 *)(b + 0x14);
    *(s32 *)(b + 0x34) = *(s32 *)(b + 0x1C);
    *(s32 *)(b + 0x38) = *(s32 *)(b + 0x20);
    *(s32 *)(b + 0x3C) = *(s32 *)(b + 0x24);
    *(s32 *)(b + 0x40) = *(s32 *)(b + 0x28);
    *(P8 *)(b + 0x5C) = *(P8 *)(b + 0x54);
    b[0xAD] = b[0xAC];
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)(StgRec *)h, (u8 *)0);
        *(u32 *)(b + 0x158) = 0x2000200;
        *(s32 *)(b + 0x15C) = 0x200;
        *(s16 *)(b + 0x15E) = 0x4210;
        *(s32 *)(b + 0x78) = 0;
        b[0xAC] = 0;
        b[0xAD] = 0xFF;
        ((StgRec *)h)->f08++;
    }
    func_80114BA0((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80114CC0);

void func_80114FC4();

void func_80114DAC(StgRec *arg0) {
    u8 *sub = arg0->f4E0;

    if (arg0->state == 0) {
        arg0->f54 = 0;
        arg0->f56 = 0x400;
        arg0->f58 = 0;
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        func_800322A8((u8 *)arg0, 1, 0);
        func_80114FC4((u8 *)arg0, sub, 1);
        arg0->f0D = 0;
        arg0->f09++;
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80114E60);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80114FC4);

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80115008);

void func_80115154(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->f56 = -0x380;
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80033A28((u8 *)arg0);
    func_8003346C((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801151B8);

void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);

void func_8011520C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state += 1;
    }
    func_80032488(arg0);
}

void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);

void func_80115260(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->f56 = -0x400;
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80032488(arg0);
}

void func_801152BC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80032488(arg0);
}

void func_80115310(void) {}

void func_80115318(void) {}

void func_80115320(void) {}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80115328);

void func_801153D4(void) {}

void func_801153DC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = -0x200;
        func_800322A8((u8 *)arg0, 0xB, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_80033A28(u8 *arg0);
void func_8003346C(u8 *arg0);

void func_80115480(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0xC, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_8011551C(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = -0x300;
        func_800322A8((u8 *)arg0, 0xD, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_801155C0(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = -0x300;
        func_800322A8((u8 *)arg0, 0xE, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        return;
    }
}

void func_80115634(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = 0x480;
        func_800322A8((u8 *)arg0, 0xF, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x -= 2;
        return;
    }
}

void func_801156B8(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x4E2;
        func_80032488(arg0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x--;
        return;
    }
}

void func_80115734(u8 *arg0) {
    func_80033A28(arg0);
    func_8003346C(arg0);
}

void func_80115764(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)arg0);
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801157D0);

extern u32 D_8011A3A8[];

void func_80115888(StgRec *arg0) {
    PS1_FN(StgFn, D_8011A3A8[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_801158C4);

extern u32 D_8011A308[];
void func_80116038(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011A308[arg2];
}

extern u32 D_8011A378[];
void func_80116060(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011A378[arg2];
}

INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text", func_80116088);
