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

void func_80113A68(StgRec *);
void func_80113AA4(StgRec *);

void func_80113988(StgRec *);

void func_8010BB90(StgRec *);

s16 func_80107330(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_8010CB1C(void *arg0);

void func_80031988(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_801146A8[];
extern u8 D_801147E8[];
extern u8 D_80114818[];
extern u8 D_801148D8[];
extern u8 D_80114918[];
extern u8 D_80114950[];
void func_80100314(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801146A8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_801147E8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80114818);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801148D8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80114918);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80114950);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010037C);

void func_8001DEE4(void);
void func_8001E4C4(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 D_80114EE8;
extern s32 D_80114EF0;
extern s8 D_800C1B62[];

void func_801004E4(void) {
    func_8001DEE4();
    D_800989FC = 0;
    func_8001E4C4((u8 *)&D_80114EE8, (u8 *)&D_80114EF0 + *(s8 *)&D_800C1B62 * 8);
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114B08[];
extern u8 D_800989F8[];
void func_80100530(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80114B08[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_80100584(StgRec *arg0) {}

void func_8001DF10(void *);
s32 func_8001DA58(u32 arg0);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
u8 *func_800316BC(void);
extern u8 D_80114EB8[];

void func_8010058C(StgRec *arg0) {
    u8 *rec;
    u8 next;

    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x26) == 0) {
            func_8001DF10(D_80114EB8);
            rec = func_800316BC();
            if (rec != NULL) {
                rec[0] = 1;
                rec[2] = 0xD;
                rec[4] = 0;
                rec[3] = 0;
            }
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        break;
    case 1:
        if (func_8001DA58(0x26) != 0) {
            func_8001DDE4(0x14);
            func_8001E460(1, 1, 1);
            arg0->f04 = 2;
        }
        break;
    case 2:
        if (func_8001DA58(0x10) != 0) {
            func_8001DDE4(0x15);
            func_8001E460(1, 0, 0);
            arg0->f04 = 3;
        }
        break;
    case 3:
        rec = func_800316BC();
        if (rec != NULL) {
            rec[0] = 1;
            rec[2] = 0xD;
            rec[4] = 0;
            rec[3] = 1;
        }
        arg0->f04 = 0xFF;
        break;
    }
}

void func_801006D4(StgRec *arg0) {}

void func_801006DC(StgRec *arg0) {}

void func_801006E4(StgRec *arg0) {}

void func_801006EC(StgRec *arg0) {}

void func_8001DF10(void *);
extern u8 D_80114EC8[];

void func_801006F4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80114EC8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80114ED0[];

void func_80100740(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80114ED0);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80114ED8[];

void func_8010078C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80114ED8);
        arg0->f04 = 0xFF;
    }
}

extern u8 D_80114EE0[];

void func_801007D8(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80114EE0);
        arg0->f04 = 0xFF;
    }
}

extern u32 D_80114F50[];

void func_80100824(StgRec *arg0) {
    PS1_FN(StgFn, D_80114F50[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80100860);

s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
extern u32 D_800BC7F0;
extern u8 D_80115044[];
extern u8 D_80115470[];

void func_80100A7C(StgRec *arg0) {
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    switch (arg0->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80115044);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(D_80115470);
            arg0->state &= 0x7F;
            arg0->f05++;
        }
        break;
    case 1:
        if (arg0->f08 == 0xFF) {
            arg0->f05 = 0;
            arg0->f04++;
        } else {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
            if ((arg0->state & 1) != 0 && (arg0->state & 0x80) == 0) {
                arg0->f05 = 0;
                arg0->f04++;
            }
        }
        func_8001EC0C();
        break;
    }
    func_8001F070();
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(s16, s32, s32);
void func_8003697C(void);
void func_80039820(void);
void func_8003A264();
void func_80042314(u8 *);
s32 func_8010EB40(void);
void func_8003187C(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 D_800B51B8;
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

extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;

void func_80100B98(StgRec *arg0) {
    s32 temp_v1;
    u8 temp_a0;

    temp_a0 = arg0->f05;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if ((arg0->state & 1) && (arg0->f0B == 0)) {
            func_8003187C(PS1_P(u8, arg0->f28));
            func_80031824(PS1_P(u8, arg0->f2C));
            func_80031824(PS1_P(u8, arg0->f30));
        }
        func_8003697C();
        Cd_enqueue_2(0, 1, 0);
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        D_800B55E8 = -0xD00;
        D_800B55EA = -1;
        D_800B55EC = 0x1A00;
        D_800B55D8 = 0xF3000000;
        D_800B55DC = 0xFFFF0000;
        D_800B55E0 = 0x1A000000;
        D_800B55F0 = 0;
        D_800B55F2 = 0x400;
        D_800B55F4 = 0;
        D_800B55F8 = 0;
        D_800B526D |= 0x10;
        arg0->f05 = (u8)(arg0->f05 + 1);
        break;
    case 1:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        if (arg0->state & 1) {
            func_80039820();
        } else {
            func_8003A264();
        }
        func_8010EB40();
        func_8003187C(PS1_P(u8, arg0->f24));
        func_80053A08(0, 0xA);
        arg0->f05 = (u8)(arg0->f05 + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f05 = (u8)(temp_a0 + 1);
        }
        break;
    case 3:
        if (D_80098788 == 0) {
            func_8001A008(0xC, 0, 0);
            D_800AD146 = 0x73;
            arg0->f00 = 0;
        }
        break;
    }
}

void func_80100DD0(StgRec *arg0) {}

void func_80100DD8(StgRec *arg0) {}

void func_80100DE0(StgRec *arg0) {}

void func_80100DE8(StgRec *arg0) {
    StgMove *m;

    if (arg0->f10 == 0) {
        m = PS1_P(StgMove, arg0->f28);
        m->pos.x = -0x13B8;
        m->pos.z = 0x19B8;
        m->rot.y = 0x500;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

void func_80100E34(StgRec *arg0) {
    StgMove *m;

    if (arg0->f10 == 0) {
        m = PS1_P(StgMove, arg0->f28);
        m->pos.x = -0x1400;
        m->pos.z = 0x1A00;
        m->rot.y = 0x500;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

void func_80100E80(StgRec *arg0) {
    StgMove *m;

    if (arg0->f10 == 0) {
        m = PS1_P(StgMove, arg0->f28);
        m->pos.x = -0x1400;
        m->pos.y = -0x2E4;
        m->pos.z = 0x1A00;
        m->rot.y = 0x900;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.y = (s32)((u32)m->pos.y << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

void func_80100EE0(StgRec *arg0) {}

void func_80100EE8(StgRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80100EF0);

extern u32 D_801154C0[];

void func_80101178(StgRec *arg0) {
    PS1_FN(StgFn, D_801154C0[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801011B4);

void func_8005D7C0(void);
extern u8 D_801155B4[];
extern u8 D_801158BC[];

void func_80101394(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8005D7C0();
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_801155B4);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801158BC);
            arg0->f05++;
        }
        break;
    case 1:
        if (arg0->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
            if (func_8001DE84() != 0) {
                if ((arg0->state & 0x80) == 0) {
                    arg0->state |= 1;
                    arg0->f05 = 0;
                    arg0->f04++;
                }
            }
        } else {
            arg0->f05 = 0;
            arg0->f04++;
        }
        func_8001EC0C();
        break;
    }
    func_8001F070();
}

void func_8002EE90(s32 a, s32 b);
void func_80063F28(s32 arg0);
void func_80053AA4(s32);

void func_801014B0(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8002EE90(0x156, 0x80);
        func_8003697C();
        Cd_enqueue_2(0, 1, 0);
        if (D_80098A58 & 0x08000000) {
            func_80053AA4(0);
            func_80063F28(-1);
        }
        goto advance;
    case 1:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        if (arg0->state & 1) {
            func_80039820();
        } else {
            func_8003A264();
        }
advance:
        arg0->f05++;
        return;
    case 2:
        if (D_80098788 == 0) {
            arg0->f00 = 0;
        }
        return;
    default:
        return;
    }
}

extern s16 D_80098A72;

void func_801015D4(StgRec *arg0) {
    if (arg0->f10 == 0) {
        arg0->f06 = 0;
    }
    if (arg0->f06 == 0 && D_80098A72 == 0) {
        arg0->state &= 0x7F;
        arg0->f06++;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010162C);

u8 *func_8001EAE8(u8 *arg0);
void func_8003187C(u8 *rec);
void func_80031A4C(u8 *rec);
extern u8 D_80115508[];

/* The byte at +6 of the record (PS1-layout; StgRec has no field there). */
typedef struct {
    u8 pad0[0x6];
    u8 f06;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);

/* The two object addresses at +0x38 and +0x3C (PS1-layout; StgRec's f38 is a StgPos there). */
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);

/* The word at +0x3A of such an object (PS1-layout). */
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);

void func_801017F0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8003187C(PS1_P(u8, arg0->f24));
        func_80031824(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80031A4C(PS1_P(u8, arg0->f34));
        func_8001EAE8(D_80115508);
        func_8001EAE8(D_80115508 + 0x28);
        func_8001EAE8(D_80115508 + 0x3C);
        ((StgRecF06 *)arg0)->f06 = 0;
    }
    PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f38)->f3A = (u16)(PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f38)->f3A - 5);
    PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f3C)->f3A = (u16)(PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f3C)->f3A - 5);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801018B0);

extern s8 D_800B55F8;

void func_8010198C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        arg0->f06 = 0;
        D_800B55F8 = 0x30;
    }
}


void func_801019B0(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f30));
        arg0->f06 = 0;
    } else if (arg0->f10 == 0x1E) {
        func_80053A08(0, 0x28);
    }
    switch (arg0->f06) {
    case 0:
        if (arg0->f10 == 0x32) {
            pl[0x448] = 0x81;
            pl[0x168] = 0;
            pl[0x169] = 0;
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
        return;
    case 1:
        if ((s8)pl[0xA7] == -1) {
            pl[0x448] = 0;
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80101A78);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80101BB4);

typedef void StgU8Fn(u8 *);

extern u32 D_801158F4[];

void func_80101DA8(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgU8Fn, D_801158F4[r->f08])((u8 *)r);
    *(u32 *)&r->f35C = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80101DF4);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80101F80);

void func_80102204(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102224);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102290);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102460);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102658);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801029CC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102B50);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102DA8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80102E8C);

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);

void func_80102F58(StgRec *arg0, s32 *arg1) {
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 9;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        arg0->f08++;
        break;
    case 1:
        if (((u8 *)arg1)[9] == 5) {
            func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        }
        break;
    }
    func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
}

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_80115948[];

/* The state handlers of D_80115948 and D_80115960 take the record, a byte block (the handlers' arg1[7]) and a halfword counter
 * array (the handlers' *arg2 and arg2[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);

void func_80103028(StgRec *arg0, u8 *arg1, s16 *arg2) {
    PS1_FN(StgFn3, D_80115948[arg0->f08])(arg0, arg1, arg2);
    if (arg2[1] != 0) {
        func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
    }
}

void func_80103098(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 0x10;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        arg2[1] = 0;
        arg0->f09++;
        break;
    case 1:
        if (arg1[6] == 4) {
            arg0->f09 = 0;
            arg0->f08++;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80103168);


void func_80103384(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg0->fAC = 2;
        *arg2 = 0;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (*arg2 < 0xC) {
            func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
            *arg2 = (u16) *arg2 + 1;
            return;
        }
        arg0->f09++;
        return;
    case 2:
        arg0->fAC = 1;
        *arg2 = 0;
        arg0->f09++;
        /* fallthrough */
    case 3:
        if (*arg2 < 6) {
            arg0->f56 = (u16) (arg0->f56 - 0x80);
            func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
            *arg2 = (u16) *arg2 + 1;
            return;
        }
        arg1[7] = 1;
        *arg2 = 0;
        arg0->f09 = 0;
        arg0->f08++;
        return;
    }
}

/* The byte at 0x110 of the record (PS1-layout; StgRec's padding there has no field yet). */
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);

void func_801034B4(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg0->fAC = 0x12;
        ((StgRecF110 *)arg0)->f110 = 8;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (*arg2 < 0x39) {
            (*arg2)++;
            return;
        }
        arg0->f09 = 0;
        arg0->f08++;
        return;
    }
}


void func_80103530(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        *arg2 = 0;
        arg0->fAC = 0x13;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (*arg2 < 3) {
            arg0->f56 += 0xC0;
            func_8002FEA4((u8 *)arg0, -0x30, 0, 0);
            (*arg2)++;
            return;
        }
        arg1[7] = 2;
        arg0->f09++;
        return;
    case 2:
        if (arg1[7] == 3) {
            arg0->f09 = 0;
            arg0->f08++;
            return;
        }
        func_8002FEA4((u8 *)arg0, -0x37, 0, 0);
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80103630);

extern u32 D_80115960[];

void func_8010387C(StgRec *arg0, u8 *arg1, s16 *arg2) {
    PS1_FN(StgFn3, D_80115960[arg0->f08])(arg0, arg1, arg2);
    if (arg2[1] != 0) {
        func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801038EC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80103A3C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80103C58);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80103E24);

extern u32 D_80115970[];

void func_80103FE4(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgU8Fn, D_80115970[r->f08])((u8 *)r);
    r->f33C = 0;
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80104030);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80104154);

void func_801043B8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801043D8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801043F8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80104740);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010490C);

extern u32 D_80115EF0[];

void func_80104A18(StgRec *arg0) {
    PS1_FN(StgFn, D_80115EF0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80104A54);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80104C14);

void func_80104DD0(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80115F20[];

void func_80104DF0(StgRec *arg0) {
    PS1_FN(StgFn, D_80115F20[arg0->state])(arg0);
}

extern u8 D_80115F30[][16];
s32 func_801072E0(s32);
void func_80104E2C(StgRec *arg0) {
    u8 *row = D_80115F30[arg0->f0E & 3];

    arg0->fAC = func_801072E0(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80107240(s32);

void func_80104E9C(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_80107240(arg0->f02);
        arg0->state++;
    }
}

void func_80104F10(StgRec *arg0) {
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

void func_80104F78(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80115F70[];

void func_80104F94(StgRec *arg0) {
    PS1_FN(StgFn, D_80115F70[arg0->state])(arg0);
}

s16 func_80107330(StgRec *, s32);

void func_80104FD0(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_80107330(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80115FDC[][16];
extern u8 D_80115F9C[];
s32 func_801072F0(u8);
extern u8 D_80115FFC[];
void func_80105028(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80115FDC[0];
    u8 *idx = D_80115F9C + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_801072F0(arg0->f02);
        arg0->f44 = func_80107330(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_801072E0(arg0->f02);
        row = D_80115FDC[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_801072F0(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80115FFC;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_80107380(StgRec *, s32, s32);
void func_8010518C(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80107380(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80105270(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80105298(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80105314(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_80107240(s32);

void func_80105390(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80107240(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_801072F0(u8);
void func_801053F4(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_801072E0(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_801072F0(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_801054DC(StgRec *arg0) {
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

u8 func_80107380(StgRec *, s32, s32);
s32 func_801072F0(u8);
void func_80105598(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80107380(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_801072F0(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_801072F0(u8);

void func_8010563C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_801072F0(arg0->f02);
    }
}

extern u32 D_8011600C[];

void func_80105680(StgRec *arg0) {
    PS1_FN(StgFn, D_8011600C[arg0->state])(arg0);
}

void func_801056BC(StgRec *arg0) {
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

extern u8 D_80116038[][16];
extern u8 D_80116028[];
void func_801056F0(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80116038[0];
    u8 sel = D_80116028[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_80107330(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_80107330(arg0, 1);
            arg0->fAC = func_801072F0(arg0->f02);
        }
        row = D_80116038[0];
        break;
    case 1:
        arg0->fAC = func_801072E0(arg0->f02);
        row = D_80116038[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_801072F0(arg0->f02);
        row = D_80116038[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010585C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80105A30);

void func_80105B60(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80105B88(StgRec *arg0) {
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

u8 func_80107380(StgRec *, s32, s32);
void func_80105C30(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_80107380(arg0, 0x40, 0x64)) {
            arg0->fAC = func_801072F0(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80116068[];

void func_80105CBC(StgRec *arg0) {
    PS1_FN(StgFn, D_80116068[arg0->state])(arg0);
}

void func_80105CF8(StgRec *arg0) {
    arg0->f44 = func_80107330(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80105D54);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80105F7C);

void func_8010611C(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80106144(StgRec *arg0) {
    if (func_80107380(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_801072E0(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_801061EC(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80106250(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_801072F0(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_801160D4[];

void func_801062A0(StgRec *arg0) {
    PS1_FN(StgFn, D_801160D4[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_801062DC(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_801072E0(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_801063C8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80107240(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_801072E0(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_8010649C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_801072E0(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80106540);

u8 func_80106540(StgRec *);
void func_801065C4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80106540(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801160E4[];

void func_80106688(StgRec *arg0) {
    PS1_FN(StgFn, D_801160E4[arg0->sub.cnt])(arg0);
}

void func_801066C4(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_801072E0(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_801067B0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_80107240(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_801072E0(arg0->f02);
    }
}

void func_80106884(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_80106540(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801160F0[];

void func_80106948(StgRec *arg0) {
    PS1_FN(StgFn, D_801160F0[arg0->sub.cnt])(arg0);
}

void func_80106984(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80107380(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_801072E0(arg0->f02);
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

void func_80106AD8(StgRec *arg0) {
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

s32 func_801072E0(s32);

void func_80106B28(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80116108[];

void func_80106B8C(StgRec *arg0) {
    PS1_FN(StgFn, D_80116108[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80106BC8);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80106D28(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80106DB0(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_801072E0(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80106E68(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80106EC0(StgRec *arg0) {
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

extern u32 D_8011611C[];

void func_80106F94(StgRec *arg0) {
    PS1_FN(StgFn, D_8011611C[arg0->sub.cnt])(arg0);
}

void func_80106FD0(StgRec *arg0) {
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

void func_801070B8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_80107138(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_801071D8(StgRec *arg0) {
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

s32 func_80107240(s32 arg0) {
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

s32 func_801072E0(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_801072F0(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80115E74[];

s16 func_80107330(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80115E74[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107380);

void func_8002F9EC(u8 *, s32);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002FEA4(u8 *, s32, s32, s32);
extern u8 D_800C4C51;
extern s32 D_800C4C58;

void func_80107428(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 temp_v0;
    s32 temp_v1;
    u8 temp_a0;
    u8 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    temp_a0 = arg0->f08;
    temp_v1 = temp_a0 & 0xFF;
    arg0->fAD = arg0->fAC;
    switch (temp_v1) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9EC((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 0;
        arg0->fAD = 0xFF;
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f08 = arg0->f08 + 1;
        break;
    case 1:
        if (D_800C4C51 == 4) {
            arg0->f44 = 6;
            arg0->f46 = 0xC;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        if (D_800C4C58 == 0x96) {
            arg0->f08 = temp_a0 + 1;
        }
        break;
    case 3:
        temp_v0 = arg0->f44;
        if (temp_v0 < 0xC) {
            arg0->f44 = temp_v0 + 2;
        }
        if (arg0->f44 < 0x18) {
            arg0->f46 = (u16)(arg0->f46 + 3);
        }
        break;
    }
    func_8002FEA4((u8 *)arg0, (s32)(s16)((u16)arg0->f44 * 0x10), (s32)(s16)(-(s32)(u16)arg0->f46 * 0x10), 0);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
        return;
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107634);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107700);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801077D4);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107C14);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107D7C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107E04);

void func_80107ECC(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80107EEC(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80107F14);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108044);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801080B8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108128);

extern u32 D_80116130[];
void func_8010818C(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80116130[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108228);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801082BC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108334);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108478);

void func_80108624(StgRec89 *arg0, s32 arg1) {
    arg0->f89 = arg1 & 0x3F;
}

extern u32 D_80116144[];
void func_80108630(StgRec *arg0) {
    PS1_FN(StgFn2, D_80116144[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010866C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108794);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108958);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108B14);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108BDC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108C88);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108D90);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108EB8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80108FE0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801090D0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801091F0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80109294);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80109364);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80109448);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801094F8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80109664);

void func_80109958(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80109978);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801099DC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80109F0C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010A02C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010A350);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010A424);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010A5B0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010A6C0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010A8B8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010AAD8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010AC9C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010ADD8);

void func_8010AEE4(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010AF04);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B0A8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B374);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B444);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B548);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B710);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B768);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B7C0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B804);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B848);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010B938);

void func_8010BA38(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_8010BB90(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010BA90);

void func_8010BB70(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010BB90);

void func_8010BC6C(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010BCC0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010BE60);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010BECC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010C0A0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010CB1C);

void func_8010CBB4(void) {}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010CBBC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010CE0C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010CFE8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010D2F4);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010D6C0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010DAA8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010DC08);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010DD20);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010E164);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010E254);

void func_8010E584(StgRec *arg0) {
    arg0->fAC = 0xA;
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010E590);

s32 func_80031DCC(s32, s32, s32, s32, s32, s32);
extern s16 D_800B5206;
extern s8 D_800B5226;
extern s32 D_800B5270;

/* The record's flag word at 0x440, its counter word at 0x482 and the word at 0x484 (PS1-layout; StgRec ends at 0x398). */
typedef struct {
    u8 pad0[0x440];
    u16 f440;       /* 0x440 */
    u8 pad442[0x40];
    u16 f482;       /* 0x482 */
    u16 f484;       /* 0x484 */
} StgRecF440;
STATIC_ASSERT(sizeof(StgRecF440) == 0x486, stgrecf440_size);

s32 func_8010E8A0(StgRecF440 *arg0) {
    u16 *p = &arg0->f440;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (((D_800B5226 != 0) && (D_800B5270 == (s32)PS1_A(arg0))) || (func_80031DCC((s32)PS1_A((u8 *)arg0 + 0x1C), arg0->f484, 0x400, (s32)PS1_A(pl + 0x1C), D_800B5206, 0x800) != 0)) {
        *p = (u16)(*p & 0xFF7F);
    } else {
        arg0->f440 = (u16)(arg0->f440 | 0x80);
        arg0->f482 = (u16)((arg0->f482 + 0x800) & 0xFFF);
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010E95C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010E9C8);

u8 *func_80031498(void);
void func_80030150(s32 *, s16 *);
void func_8005D620(u8 *, s32, s32, s32, s32);

s32 func_8010EB40(void) {
    StgRec *temp_v0;

    temp_v0 = (StgRec *)func_80031498();
    if (temp_v0 != NULL) {
        temp_v0->f00 = 1;
        temp_v0->f02 = 1;
        temp_v0->f04 = 1;
        temp_v0->f0C = 1;
        temp_v0->f0F = 1;
        temp_v0->f1C = 0xEB000000;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f03 = 0;
        temp_v0->f0D = 0;
        temp_v0->f0E = 0;
        temp_v0->f24 = 0x1A000000;
        func_80030150((s32 *)&((StgMove *)temp_v0)->fix, (s16 *)&((StgMove *)temp_v0)->pos);
        temp_v0->fB0 = 0;
        temp_v0->f6E = 0;
        func_8005D620((u8 *)temp_v0, 0, 0, 0x50, 0x208080);
        return 0;
    } else {
        return 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010EBE8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010ED90);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010EE60);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010EF3C);

void func_8010F0D4(void *arg0) {
    func_8010CB1C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010F0F4);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010F1F0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010F774);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010FA0C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010FA88);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010FBD0);

extern u32 D_801163EC[];
void func_8010FCB8(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_801163EC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010FD54);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010FF18);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110180);

void func_801101EC(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8011022C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80116410[];

void func_8011025C(StgRec *arg0) {
    PS1_FN(StgFn, D_80116410[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110298);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8011038C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110438);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110878);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8011092C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110A0C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110AC4);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80110D60);

void func_8002CA10(void *, s32, s32, s32);
void func_80111788();
void func_80111864(StgRec *);
extern u32 D_801164EC[];

/* ObjCallR handler (objhdr.h): no result. */
void func_8011105C(ObjHdr *h) {
    StgPos tmp;

    if (((StgRec *)h)->f08 != 0) {
        func_80111788();
    }
    PS1_FN(StgFn, D_801164EC[((StgRec *)h)->f08])((StgRec *)h);
    func_80111864((StgRec *)h);
    ((StgRec *)h)->f88 = *(s32 *)((u8 *)(StgRec *)h + ((StgRec *)h)->state * 4 + 0xCC); /* PS1-layout: the word at 0xCC + 4 * state */
    tmp = ((StgRec *)h)->pos;
    tmp.y += 0x320;
    func_8002CA10(&tmp, 0x20, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111118);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801112C0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801113CC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801114D0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111680);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111788);

s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

void func_80111864(StgRec *arg0) {
    func_800341BC((u8 *)arg0 + 0x14, 0x20, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xC4, 0x04000005, 0, 0);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void func_801118B4(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 5;
        temp_v0->f2 = 0x80;
        temp_v0->f3 = 0x42;
        *(Bytes8 *)&temp_v0->f38 = *(Bytes8 *)((u8 *)arg0 + 0x14);
    }
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8011191C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111A44);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111C3C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111EB0);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80111FBC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80112250);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8011239C);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80112638);

void func_8011272C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_80112784(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_80116544[];

void func_801127C0(StgRec *arg0) {
    PS1_FN(StgFn, D_80116544[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801127FC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80112AC8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80112D24);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80112F3C);

void func_80113154(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80051BAC(u8 *rec);
extern u32 D_8011656C[];

/* ObjCallR handler (objhdr.h): no result. */
void func_80113174(ObjHdr *h) {
    PS1_FN(StgFn, D_8011656C[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)(StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801131C4);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801135CC);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80113744);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80113888);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80113988);

void func_80113A14(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_80113988(arg0);
}

void func_80113A48(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80116574[];

void func_80113A68(StgRec *arg0) {
    PS1_FN(StgFn, D_80116574[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80113AA4);

/* An object-loop handler (D_801148D8[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80113BEC(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_80113A68((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_80113AA4((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80113C4C);

extern u32 D_80116580[];

void func_80113D54(StgRec *arg0) {
    PS1_FN(StgFn, D_80116580[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80113D90);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80114020);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80114084);

void func_80114168(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801141BC);

extern u32 D_80116594[];

void func_8011422C(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80116594[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80114268);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801143F8);

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80114580);
