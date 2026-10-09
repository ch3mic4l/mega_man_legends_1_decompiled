#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "ovl/stgrec.h"

#include "psyq/libc.h"
#include "memmap.h"

void func_80105560(StgRec *);

extern u8 D_801087A0[];

void func_8001DF10(void *);
extern u8 D_80108798[];

s16 func_80104420(StgRec *, s32);

void func_80053A30(void);
void func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80031988(u8 *arg0);

extern u8 D_80107E38[];
extern u8 D_80107FC4[];
extern u8 D_80107FE0[];
extern u8 D_80108034[];
extern u8 D_8010804C[];
extern u8 D_80108050[];
void func_801001D4(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80107E38);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80107FC4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80107FE0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80108034);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010804C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80108050);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010023C);

extern u32 D_800989FC;
void func_801003B8(void) {
    D_800989FC = 0;
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801003C8);

void func_80100468(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80108798);
        arg0->f04++;
    }
}

void func_801004BC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801087A0);
        arg0->f04++;
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100510);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801005BC);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100664);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010070C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801007B4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100828);

void func_80100878(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100880);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100910);

void func_80100A74(void) {}

void func_80100A7C(void) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100A84);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100B60);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100BF8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100C7C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100CC4);

void func_80100D48(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80100D88);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101034);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801010A0);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801011C4);

void func_80101298(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80108B68[];

void func_801012B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80108B68[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801012F4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801015AC);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101618);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101740);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801017AC);

void func_801018D0(void) {}

void func_801018D8(void) {}

void func_801018E0(void) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801018E8);

void func_801019E4(void) {}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801019EC);

extern u32 D_80109140[];

void func_80101B08(StgRec *arg0) {
    PS1_FN(StgFn, D_80109140[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101B44);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80101D04);

void func_80101EC0(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80109170[];

void func_80101EE0(StgRec *arg0) {
    PS1_FN(StgFn, D_80109170[arg0->state])(arg0);
}

extern u8 D_80109180[][16];
s32 func_801043D0(s32);
void func_80101F1C(StgRec *arg0) {
    u8 *row = D_80109180[arg0->f0E & 3];

    arg0->fAC = func_801043D0(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80104330(s32);

void func_80101F8C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80104330(arg0->f02);
        arg0->state++;
    }
}

void func_80102000(StgRec *arg0) {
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

void func_80102068(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_801091C0[];

void func_80102084(StgRec *arg0) {
    PS1_FN(StgFn, D_801091C0[arg0->state])(arg0);
}

s16 func_80104420(StgRec *, s32);

void func_801020C0(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80104420(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_8010922C[][16];
extern u8 D_801091EC[];
s32 func_801043E0(u8);
extern u8 D_8010924C[];
void func_80102118(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8010922C[0];
    u8 *idx = D_801091EC + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_801043E0(arg0->f02);
        arg0->f44 = func_80104420(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_801043D0(arg0->f02);
        row = D_8010922C[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_801043E0(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8010924C;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
u8 func_80104470(StgRec *, s32, s32);
void func_8010227C(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80104470(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_801043D0(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80102360(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80102388(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80102404(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_801043D0(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80104330(s32);

void func_80102480(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80104330(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_801043E0(u8);
void func_801024E4(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_801043D0(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_801043E0(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_801025CC(StgRec *arg0) {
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

u8 func_80104470(StgRec *, s32, s32);
s32 func_801043E0(u8);
void func_80102688(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104470(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_801043E0(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_801043E0(u8);

void func_8010272C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_801043E0(arg0->f02);
    }
}

extern u32 D_8010925C[];

void func_80102770(StgRec *arg0) {
    PS1_FN(StgFn, D_8010925C[arg0->state])(arg0);
}

void func_801027AC(StgRec *arg0) {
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

extern u8 D_80109288[][16];
extern u8 D_80109278[];
void func_801027E0(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80109288[0];
    u8 sel = D_80109278[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80104420(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80104420(arg0, 1);
            arg0->fAC = func_801043E0(arg0->f02);
        }
        row = D_80109288[0];
        break;
    case 1:
        arg0->fAC = func_801043D0(arg0->f02);
        row = D_80109288[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_801043E0(arg0->f02);
        row = D_80109288[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010294C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80102B20);

void func_80102C50(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80102C78(StgRec *arg0) {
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

u8 func_80104470(StgRec *, s32, s32);
void func_80102D20(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80104470(arg0, 0x40, 0x64)) {
            arg0->fAC = func_801043E0(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_801092B8[];

void func_80102DAC(StgRec *arg0) {
    PS1_FN(StgFn, D_801092B8[arg0->state])(arg0);
}

void func_80102DE8(StgRec *arg0) {
    arg0->f44 = func_80104420(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80102E44);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010306C);

void func_8010320C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8002FEA4(u8 *, s16, s16, s16);
void func_80103234(StgRec *arg0) {
    if (func_80104470(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_801043D0(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_801032DC(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80103340(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_801043E0(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_80109324[];

void func_80103390(StgRec *arg0) {
    PS1_FN(StgFn, D_80109324[arg0->sub.cnt])(arg0);
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
void func_80063BC8(s32, s32, s32, s32);
void func_801033CC(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_801043D0(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u8 D_800B51B0[];
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_801034B8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104330(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_801043D0(arg0->f02);
    }
}

extern u8 D_800B51C4;
s16 func_80031BEC(SVECTOR *, SVECTOR *, s16, s16);
extern s8 D_800987B0;
void func_8010358C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_801043D0(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_801043D0(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80103630);

u8 func_80103630(StgRec *);
void func_801036B4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80103630(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80109334[];

void func_80103778(StgRec *arg0) {
    PS1_FN(StgFn, D_80109334[arg0->sub.cnt])(arg0);
}

void func_801037B4(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_801043D0(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_801038A0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80104330(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_801043D0(arg0->f02);
    }
}

void func_80103974(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80103630(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80109340[];

void func_80103A38(StgRec *arg0) {
    PS1_FN(StgFn, D_80109340[arg0->sub.cnt])(arg0);
}

void func_80103A74(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80104470(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_801043D0(arg0->f02);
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

void func_80103BC8(StgRec *arg0) {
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

s32 func_801043D0(s32);

void func_80103C18(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_801043D0(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80109358[];

void func_80103C7C(StgRec *arg0) {
    PS1_FN(StgFn, D_80109358[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80103CB8);

extern u8 D_800B51B0[];
u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80103E18(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80103EA0(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_801043D0(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80103F58(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80103FB0(StgRec *arg0) {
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

extern u32 D_8010936C[];

void func_80104084(StgRec *arg0) {
    PS1_FN(StgFn, D_8010936C[arg0->sub.cnt])(arg0);
}

void func_801040C0(StgRec *arg0) {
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
void func_801041A8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80104228(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_801043D0(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_801042C8(StgRec *arg0) {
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

s32 func_80104330(s32 arg0) {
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

s32 func_801043D0(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_801043E0(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_801090C4[];

s16 func_80104420(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_801090C4[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104470);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104518);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801045E4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801046B8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104AF8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104C60);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104CE8);

void func_80104DB0(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80104DD0(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104DF8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104F28);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80104F9C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010500C);

extern u32 D_80109380[];
void func_80105070(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80109380[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010510C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801051A0);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105218);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105308);

void func_80105408(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80105560(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105460);

void func_80105540(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105560);

void func_8010563C(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105690);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801057F4);

void func_80105974(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105994);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105CF0);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105DA0);

void func_80105F78(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80105F88);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801061B4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801063F8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106474);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010652C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801065B8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106628);

extern u32 D_801093F4[];

void func_80106798(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801093F4[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801067D4);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_8010691C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106A34);

void func_80106BFC(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106C1C);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106D50);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106DC8);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80106F28);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801070D0);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801074DC);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_801075FC);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80107668);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80107710);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80107858);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80107910);

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80107A68);

void func_80107B24(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text", func_80107B44);
