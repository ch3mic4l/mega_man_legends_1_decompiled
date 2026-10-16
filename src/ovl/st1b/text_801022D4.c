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
void func_801007A8(void);
void func_80100A20(void);
extern u8 D_800989F8[];
extern u32 D_8010D204[];
extern u32 D_8010D950[];
typedef s32 StgFnR(StgRec *);
s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);
void func_80100A6C(void);
void func_80100B30(StgRec *arg0);
void func_80017C30(u32);
extern s32 D_8010D940;
extern u32 D_80098A58;
void func_80100B84(StgRec *arg0);
void func_8001E20C(s32);
extern s32 D_8010D948;
void func_80100C68(StgRec *arg0);
void func_80100CE4(StgRec *arg0);
void func_80100CEC(StgRec *arg0);
void func_80100CF4(StgRec *arg0);
void func_80100CFC(StgRec *arg0);
void func_80100D68(StgRec *arg0);
void func_80100D70(StgRec *arg0);
extern u8 D_8010D8C0[];
void func_80100D78(StgRec *arg0);
extern u8 D_8010D8E0[];
void func_80100DC4(StgRec *arg0);
extern u8 D_8010D900[];
void func_80100E10(StgRec *arg0);
void func_80100E5C(StgRec *arg0);
extern s32 D_8010D920;
void func_80100E64(StgRec *arg0);
extern u8 D_8010D928[];
void func_80100EE8(StgRec *arg0);
void func_80100F34(StgRec *arg0);
extern u8 D_8010D8C8[];
void func_80100F3C(StgRec *arg0);
extern u8 D_8010D8E8[];
void func_80100F88(StgRec *arg0);
extern u8 D_8010D908[];
void func_80100FD4(StgRec *arg0);
extern u8 D_8010D8D0[];
void func_80101020(StgRec *arg0);
extern u8 D_8010D8F0[];
void func_8010106C(StgRec *arg0);
extern u8 D_8010D910[];
void func_801010B8(StgRec *arg0);
void func_80101104(StgRec *arg0);
void func_80101120(StgRec *arg0);
extern u8 D_8010D8D8[];
void func_8010116C(StgRec *arg0);
extern u8 D_8010D8F8[];
void func_801011B8(StgRec *arg0);
extern u8 D_8010D918[];
void func_80101204(StgRec *arg0);
void func_8001EB98(u8 *);
extern u8 D_8010D974[];
s32 func_80101250(StgRec *arg0);
s32 func_80101340(StgRec *arg0);
s32 func_801013A0(StgRec *arg0);
void func_8001DCD0(u32 arg0);
void func_8010157C(void);
s32 func_801014E4(StgRec *arg0);
s32 func_8010155C(StgRec *arg0);
extern u16 D_800C1B72[];
extern u8 D_8010DB08[];
extern u8 D_8010DB0C[];
void func_80101724(StgRec *arg0);
void func_801017B0(StgRec *arg0);
void func_801017E8(StgRec *arg0);
void func_801018AC(StgRec *arg0);
void func_801018E8(StgRec *arg0);
void func_80101920(StgRec *arg0);
void func_80101984(StgRec *arg0);
void func_80101A1C(StgRec *arg0);
void func_80101A9C(StgRec *arg0);
void func_80101AF8(StgRec *arg0);
void func_80101B30(StgRec *arg0);
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *rec);
void func_8001F20C(u8 *, u8 *);
extern u8 D_8010DB10[];
extern u8 D_8010DCF0[];
extern u8 D_8010DD68[];
void func_80101C00(void);
void func_80101C70(StgHdlRec *arg0);
void func_80101EFC(StgRec *arg0);
void func_80101FBC(StgRec *arg0);
void func_8010208C(StgRec *arg0);
void func_80102148(StgRec *arg0);
void func_8010218C(StgRec *arg0);
void func_8001E068();
extern u32 D_800C1B1C;
extern u32 D_800C1B24;
extern u16 D_800C1B28;
extern s16 D_800C1B2A;
extern s8 D_800C1B6B;
extern u8 D_8010DDC8;
extern u8 D_8010DEB0;
extern u8 D_8010DF28;
void func_801021BC(void);
void func_80102294(StgHdlRec *arg0);
INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801022D4", func_801022D4);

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

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801022D4", func_80103820);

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

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801022D4", func_80104E4C);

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

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801022D4", func_80105408);
