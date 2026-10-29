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
#include "actorhelpers.h"
void func_80113A68(StgRec *);
void func_80113AA4(StgRec *);
void func_80113988(StgRec *);
void func_8010BB90(StgRec *);
s16 func_80107330(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_8010CB1C(StgRec *arg0);
void func_80031988(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_801146A8[];
extern u8 D_801147E8[];
extern u8 D_80114818[];
extern u8 D_801148D8[];
extern u8 D_80114918[];
extern u8 D_80114950[];
void func_80100314(void);
void func_8001DEE4(void);
void func_8001E4C4(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 D_80114EE8;
extern s32 D_80114EF0;
extern s8 D_800C1B62[];
void func_801004E4(void);
extern s8 D_800C1B61[];
extern u32 D_80114B08[];
extern u8 D_800989F8[];
void func_80100530(void);
void func_80100584(StgRec *arg0);
void func_8001DF10(void *);
s32 Sce_flag_test(u32 arg0);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
u8 *func_800316BC(void);
extern u8 D_80114EB8[];
void func_8010058C(StgRec *arg0);
void func_801006D4(StgRec *arg0);
void func_801006DC(StgRec *arg0);
void func_801006E4(StgRec *arg0);
void func_801006EC(StgRec *arg0);
extern u8 D_80114EC8[];
void func_801006F4(StgRec *arg0);
extern u8 D_80114ED0[];
void func_80100740(StgRec *arg0);
extern u8 D_80114ED8[];
void func_8010078C(StgRec *arg0);
extern u8 D_80114EE0[];
void func_801007D8(StgRec *arg0);
extern u32 D_80114F50[];
void func_80100824(StgRec *arg0);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
extern u32 D_800BC7F0;
extern u8 D_80115044[];
extern u8 D_80115470[];
void func_80100A7C(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(u16, s32, s32);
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
void func_80100B98(StgRec *arg0);
void func_80100DD0(StgRec *arg0);
void func_80100DD8(StgRec *arg0);
void func_80100DE0(StgRec *arg0);
void func_80100DE8(StgRec *arg0);
void func_80100E34(StgRec *arg0);
void func_80100E80(StgRec *arg0);
void func_80100EE0(StgRec *arg0);
void func_80100EE8(StgRec *arg0);
extern u32 D_801154C0[];
void func_80101178(StgRec *arg0);
void func_8005D7C0(void);
extern u8 D_801155B4[];
extern u8 D_801158BC[];
void func_80101394(StgRec *arg0);
void func_8002EE90(s32 a, s32 b);
void func_80063F28(s32 arg0);
void func_80053AA4(s32);
void func_801014B0(StgRec *arg0);
extern s16 D_80098A72;
void func_801015D4(StgRec *arg0);
u8 *func_8001EAE8(u8 *arg0);
void func_8003187C(u8 *rec);
void func_80031A4C(u8 *rec);
extern u8 D_80115508[];
typedef struct {
    u8 pad0[0x6];
    u8 f06;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);
void func_801017F0(StgRec *arg0);
void func_8010198C(StgRec *arg0);
void func_801019B0(StgRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 D_801158F4[];
void func_80101DA8(ObjHdr *arg0);
void func_80102204(u8 *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80102F58(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 D_80115948[];
/* The state handlers of D_80115948 and D_80115960 take the record, a byte block (the handlers' arg1[7]) and a halfword counter
 * array (the handlers' *arg2 and arg2[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void func_80103028(StgRec *arg0, u8 *arg1, s16 *arg2);
void func_80103098(StgRec *arg0, u8 *arg1, s16 *arg2);
/* State handler, switch on f09; each setup phase falls into its timed phase. Phases 0-1: fAC =
 * 2, arg2[0] = 0, then while arg2[0] < 6 f56 += 0x20 and arg2[0]++, else f09++, with
 * func_8002FEA4(rec, 0x80, 0, 0) on every pass. Phases 2-3: fAC = 7, 8 passes of
 * func_8002FEA4(rec, 0x30, 0x40, 0). Phase 4: fAC = 8, pos.y = -0x34, f20 = 0xFFCC0000, f09++
 * when fA7 == -1. Phases 5-6: fAC = 2, 0x14 passes of func_8002FEA4(rec, 0x80, 0, 0). Phases
 * 7-8: fAC = 7, arg2[1] = 1 when arg2[0] == 5, 0xD passes of func_8002FEA4(rec, 0x30, 0x40, 0).
 * Phase 9: fAC = 8, pos.y = -1, f20 = 0xFFFF0000, and when fA7 == -1 f09 = 0 and f08++. */
void func_80103168(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg0->fAC = 2;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (arg2[0] < 6) {
            arg0->f56 += 0x20;
            arg2[0]++;
        } else {
            arg0->f09++;
        }
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        return;
    case 2:
        arg0->fAC = 7;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 3:
        if (arg2[0] < 8) {
            func_8002FEA4((u8 *)arg0, 0x30, 0x40, 0);
            arg2[0]++;
            return;
        }
        arg0->f09++;
        return;
    case 4:
        arg0->fAC = 8;
        arg0->pos.y = -0x34;
        arg0->f20 = 0xFFCC0000;
        if (arg0->fA7 == -1) {
            arg0->f09++;
        }
        return;
    case 5:
        arg0->fAC = 2;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 6:
        if (arg2[0] < 0x14) {
            func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
            arg2[0]++;
            return;
        }
        arg0->f09++;
        return;
    case 7:
        arg0->fAC = 7;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 8:
        if (arg2[0] == 5) {
            arg2[1] = 1;
        }
        if (arg2[0] < 0xD) {
            func_8002FEA4((u8 *)arg0, 0x30, 0x40, 0);
            arg2[0]++;
            return;
        }
        arg0->f09++;
        return;
    case 9:
        arg0->fAC = 8;
        arg0->pos.y = -1;
        arg0->f20 = 0xFFFF0000;
        if (arg0->fA7 == -1) {
            arg0->f09 = 0;
            arg0->f08++;
        }
        /* fallthrough */
    default:
        return;
    }
}


/* State handler, switch on f09 (counter *arg2). Phases 0-1: fAC = 2, *arg2 = 0, then 0xC passes
 * of func_8002FEA4(rec, 0x80, 0, 0), else f09++. Phases 2-3: fAC = 1, *arg2 = 0, then 6 passes
 * of f56 = (u16)(f56 - 0x80) with func_8002FEA4(rec, 0x40, 0, 0); after them arg1[7] = 1, *arg2
 * = 0, f09 = 0 and f08++. */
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

/* State handler, switch on f09. Phase 0: fAC = 0x12, the byte at +0x110 = 8, f09++, falling into
 * phase 1, which increments *arg2 while it is below 0x39 and then sets f09 = 0 and f08++. */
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


/* State handler, switch on f09. Phases 0-1: *arg2 = 0, fAC = 0x13, then 3 passes of f56 += 0xC0
 * with func_8002FEA4(rec, -0x30, 0, 0); after them arg1[7] = 2 and f09++. Phase 2: when arg1[7]
 * == 3 sets f09 = 0 and f08++, else calls func_8002FEA4(rec, -0x37, 0, 0). */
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

/* State handler, switch on f09 (counter *arg2, reset to 0 as each timed phase ends). Phases 0-1:
 * fAC = 1, 0xF passes of func_8002FEA4(rec, -0x30, 0, -0x30). Phase 2: 0xC passes of f56 -=
 * 0x80, then f110 = 6. Phase 3: 4 passes of func_8002FEA4(rec, 0x40, 0, 0). Phase 4: fAC = 0x15.
 * Phase 5: arg2[1] = 0 when fA4 == 0x12; func_8002FEA4(rec, 0x30, -0x30, 0) when fA4 is 0xA to
 * 0x1A, else when fA4 == 0x1B the halfword at +0x16 = -0x34 and f20 = 0xFFCC0000; f09++ only
 * when fA7 == -1. Phases 6-7: fAC = 1, 0x20 passes of f56 -= 0x20 with func_8002FEA4(rec, 0x38,
 * 0, 0). Phases 8-9: fAC = 1, 4 passes of f56 -= 0x100. Phase 10: fAC = 0x16. */
void func_80103630(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        *arg2 = 0;
        arg0->fAC = 1;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (*arg2 < 0xF) {
            func_8002FEA4((u8 *)arg0, -0x30, 0, -0x30);
            *arg2 += 1;
            return;
        }
        *arg2 = 0;
        arg0->f09++;
        return;
    case 2:
        if (*arg2 < 0xC) {
            arg0->f56 -= 0x80;
            *arg2 += 1;
            return;
        }
        *arg2 = 0;
        arg0->f110 = 6;
        arg0->f09++;
        return;
    case 3:
        if (*arg2 < 4) {
            func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
            *arg2 += 1;
            return;
        }
        arg0->f09++;
        return;
    case 4:
        *arg2 = 0;
        arg0->fAC = 0x15;
        arg0->f09++;
        return;
    case 5:
        if (arg0->fA4 == 0x12) {
            arg2[1] = 0;
        }
        if (arg0->fA4 >= 0xA && arg0->fA4 < 0x1B) {
            func_8002FEA4((u8 *)arg0, 0x30, -0x30, 0);
        } else if (arg0->fA4 == 0x1B) {
            *(s16 *)((u8 *)arg0 + 0x16) = -0x34; /* PS1-layout */
            arg0->f20 = 0xFFCC0000;
        }
        if (arg0->fA7 != -1) {
            return;
        }
        arg0->f09++;
        return;
    case 6:
        *arg2 = 0;
        arg0->fAC = 1;
        arg0->f09++;
        /* fallthrough */
    case 7:
        if (*arg2 < 0x20) {
            arg0->f56 -= 0x20;
            func_8002FEA4((u8 *)arg0, 0x38, 0, 0);
            *arg2 += 1;
            return;
        }
        arg0->f09++;
        return;
    case 8:
        *arg2 = 0;
        arg0->fAC = 1;
        arg0->f09++;
        /* fallthrough */
    case 9:
        if (*arg2 < 4) {
            arg0->f56 -= 0x100;
            *arg2 += 1;
            return;
        }
        arg0->f09++;
        return;
    case 10:
        arg0->fAC = 0x16;
        return;
    default:
        return;
    }
}

extern u32 D_80115960[];

/* Calls the handler D_80115960[f08](rec, arg1, arg2), then func_8002C8CC(rec, 0x28, 0x200, 0)
 * when arg2[1] is nonzero. */
void func_8010387C(StgRec *arg0, u8 *arg1, s16 *arg2) {
    PS1_FN(StgFn3, D_80115960[arg0->f08])(arg0, arg1, arg2);
    if (arg2[1] != 0) {
        func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
    }
}

typedef struct {
    u8 pad0[6];
    u8 f6;          /* 0x06 */
} StgInputRec;
PS1_LAYOUT(StgInputRec, 0x7);

typedef struct {
    s16 f0;         /* 0x00 */
    s16 f2;         /* 0x02 */
} StgTimerHead;
PS1_LAYOUT(StgTimerHead, 0x4);

/* State handler, switch on f09. Phase 0: f00 |= 2, func_8002F9C4(rec, NULL), f158 = 0x02000200,
 * the word at +0x15C = 0x200, f15E = 0x4210, fAC = 9, fAD = 0xFF, f78 = 0, f110 = 7, the
 * halfword arg2[1] = 0, f09++. Phase 1: f56 += 0x80 and f09++ when the byte arg1[6] == 3.
 * Phase 2: f56 += 0x80; when (f56 & 0xFFF) > 0xC00 sets f56 = 0xC00 and f09++. Phase 3: when
 * arg1[6] == 4, f09 = 0 and f08++. */
void func_801038EC(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 9;
        arg0->fAD = 0xFF;
        arg0->f78 = 0;
        arg0->f110 = 7;
        ((StgTimerHead *)arg2)->f2 = 0;
        arg0->f09++;
        break;
    case 1:
        arg0->f56 += 0x80;
        /* ((StgInputRec *)arg1)->f6 is read again in case 3, not cached in a local: caching it changes 12 lines and shrinks the function from 336 to 332 bytes. */
        if (((StgInputRec *)arg1)->f6 == 3) {
            arg0->f09++;
        }
        break;
    case 2:
        arg0->f56 += 0x80;
        if ((arg0->f56 & 0xFFF) > 0xC00) {
            arg0->f56 = 0xC00;
            arg0->f09++;
        }
        break;
    case 3:
        if (((StgInputRec *)arg1)->f6 == 4) {
            arg0->f09 = 0;
            arg0->f08++;
        }
        break;
    }
}

/* State handler, switch on f09 (counter arg2[0]). Phases 0-1: fAC = 9, arg2[0] = 0, then 0xC
 * passes of counting up, else f09++, with func_8002FEA4(rec, 0x80, 0, 0) on every pass. Phases
 * 2-3: fAC = 7, 8 passes of func_8002FEA4(rec, 0x30, 0x40, 0). Phase 4: fAC = 8, pos.y = -0x34,
 * f20 = 0xFFCC0000, f09++ when fA7 == -1. Phases 5-6: fAC = 9, 0x18 passes of f56 += 8 with
 * func_8002FEA4(rec, 0x80, 0, 0) on every pass. Phases 7-8: fAC = 7, arg2[1] = 1 when arg2[0] ==
 * 5, 0xD passes of func_8002FEA4(rec, 0x30, 0x40, 0). Phase 9: fAC = 8, pos.y = -1, f20 =
 * 0xFFFF0000, and when fA7 == -1 f09 = 0 and f08++. */
void func_80103A3C(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg2[0] = 0;
        arg0->fAC = 9;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (arg2[0] < 0xC) {
            arg2[0]++;
        } else {
            arg0->f09++;
        }
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        return;
    case 2:
        arg0->fAC = 7;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 3:
        if (arg2[0] < 8) {
            func_8002FEA4((u8 *)arg0, 0x30, 0x40, 0);
            arg2[0]++;
            return;
        }
        arg0->f09++;
        return;
    case 4:
        arg0->fAC = 8;
        arg0->pos.y = -0x34;
        arg0->f20 = 0xFFCC0000;
        if (arg0->fA7 == -1) {
            arg0->f09++;
        }
        return;
    case 5:
        arg0->fAC = 9;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 6:
        if (arg2[0] < 0x18) {
            arg0->f56 += 8;
            arg2[0]++;
        } else {
            arg0->f09++;
        }
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        return;
    case 7:
        arg0->fAC = 7;
        arg2[0] = 0;
        arg0->f09++;
        /* fallthrough */
    case 8:
        if (arg2[0] == 5) {
            arg2[1] = 1;
        }
        if (arg2[0] < 0xD) {
            func_8002FEA4((u8 *)arg0, 0x30, 0x40, 0);
            arg2[0]++;
            return;
        }
        arg0->f09++;
        return;
    case 9:
        arg0->fAC = 8;
        arg0->pos.y = -1;
        arg0->f20 = 0xFFFF0000;
        if (arg0->fA7 == -1) {
            arg0->f09 = 0;
            arg0->f08++;
        }
        /* fallthrough */
    default:
        return;
    }
}

/* State handler, switch on f09 (counter *arg2). Phases 0-1: fAC = 9, 4 passes of f56 += 8, with
 * func_8002FEA4(rec, 0x80, 0, 0) on every pass. Phase 2: fAC = 5. Phase 3: func_8002FEA4(rec,
 * 0x40, 0, 0) until fA7 == -1, then f09++. Phase 4: counts *arg2 up to 0x32, then f09++.
 * Phase 5: fAC = 0x23, f110 = 8. Phase 6: f09++ when fA7 == -1. Phases 7-8: fAC = 0x14, 0x10
 * passes of f56 += 0x72. Phase 9: counts up to 0x2E, then f09 = 0 and f08++, with
 * func_8002FEA4(rec, 0x30, 0, 0) on every pass. */
void func_80103C58(StgRec *arg0, u8 *arg1, s16 *arg2) {
    s16 temp_v0;
    s16 temp_v0_2;

    switch (arg0->f09) {
    case 0:
        arg0->fAC = 9;
        *arg2 = 0;
        arg0->f09++;
        /* fallthrough */
    case 1:
        if (*arg2 < 4) {
            arg0->f56 += 8;
            *arg2 = *arg2 + 1;
        } else {
            arg0->f09++;
        }
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        return;
    case 2:
        arg0->fAC = 5;
        *arg2 = 0;
        arg0->f09++;
        return;
    case 3:
        if (arg0->fA7 != -1) {
            func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
            return;
        }
        arg0->f09++;
        return;
    case 4:
        temp_v0 = *arg2;
        if (temp_v0 < 0x32) {
            *arg2 = temp_v0 + 1;
            return;
        }
        arg0->f09++;
        return;
    case 5:
        arg0->fAC = 0x23;
        arg0->f110 = 8;
        *arg2 = 0;
        arg0->f09++;
        return;
    case 6:
        if (arg0->fA7 != -1) {
            return;
        }
        arg0->f09++;
        return;
    case 7:
        arg0->fAC = 0x14;
        *arg2 = 0;
        arg0->f09++;
        /* fallthrough */
    case 8:
        if (*arg2 < 0x10) {
            arg0->f56 += 0x72;
            *arg2 = *arg2 + 1;
            return;
        }
        *arg2 = 0;
        arg0->f09++;
        return;
    case 9:
        temp_v0_2 = *arg2;
        if (temp_v0_2 < 0x2E) {
            *arg2 = temp_v0_2 + 1;
        } else {
            arg0->f09 = 0;
            arg0->f08++;
        }
        func_8002FEA4((u8 *)arg0, 0x30, 0, 0);
        return;
    default:
        return;
    }
}

/* State handler, switch on f09 (counter *arg2). Phase 0: fAC = 0x15. Phase 1: arg2[1] = 0 when
 * fA4 == 0x12; func_8002FEA4(rec, 0x30, -0x30, 0) when fA4 is 0xA to 0x1A, else when fA4 == 0x1B
 * the halfword at +0x16 = -0x34 and f20 = 0xFFCC0000; f09++ when fA7 == -1. Phases 2-3: fAC =
 * 0x14, 0x10 passes of f56 -= 0x38 with func_8002FEA4(rec, 0x10, 0, 0). Phase 4: 0xA passes of
 * func_8002FEA4(rec, 0x40, 0, 0). Phase 5: f56 = 0xC00, fAC = 0x17. */
void func_80103E24(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        *arg2 = 0;
        arg0->fAC = 0x15;
        arg0->f09++;
        return;
    case 1:
        if (arg0->fA4 == 0x12) {
            arg2[1] = 0;
        }
        if (arg0->fA4 >= 0xA && arg0->fA4 < 0x1B) {
            func_8002FEA4((u8 *)arg0, 0x30, -0x30, 0);
        } else if (arg0->fA4 == 0x1B) {
            *(s16 *)((u8 *)arg0 + 0x16) = -0x34; /* PS1-layout */
            arg0->f20 = 0xFFCC0000;
        }
        if (arg0->fA7 == -1) {
            arg0->f09++;
        }
        return;
    case 2:
        arg0->fAC = 0x14;
        *arg2 = 0;
        arg0->f09++;
        /* fallthrough */
    case 3:
        if (*arg2 < 0x10) {
            *arg2 = *arg2 + 1;
        } else {
            *arg2 = 0;
            arg0->f09++;
        }
        arg0->f56 -= 0x38;
        func_8002FEA4((u8 *)arg0, 0x10, 0, 0);
        return;
    case 4:
        if (*arg2 < 0xA) {
            *arg2 = *arg2 + 1;
        } else {
            *arg2 = 0;
            arg0->f09++;
        }
        func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
        return;
    case 5:
        arg0->f56 = 0xC00;
        arg0->fAC = 0x17;
        return;
    default:
        return;
    }
}

extern u32 D_80115970[];

/* Calls the function held in D_80115970[f08] with the record, then sets f33C = 0. */
void func_80103FE4(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgU8Fn, D_80115970[r->f08])((u8 *)r);
    r->f33C = 0;
}

void func_80036478(u8 *, u8, u32);
u8 *func_80036294(s32 id);
void func_800322A8(u8 *, s32, s32);
void func_80104154(u8 *);
extern u32 D_80098844[];
extern u8 D_80115988[];

/* Initialiser that sets f00 |= 2, calls func_8002F9C4(rec, NULL), f158 = 0x02000200, the word
 * at +0x15C = 0x200, f15E = 0x4210; clears f54, f58 and the words at +0x64, +0x44, +0x48; f328 =
 * 0xE; clears the words at +0x32C, +0x330, f33C and f340; func_80036478(rec + 0x34C, 0, -0x60);
 * copies pos to +0x35C, clears the word at +0x364 and stores func_80036294(f0C) in the word at
 * +0x368. Reads byte 0x28 of the record found through D_80098844[0] at index f02 and stores it
 * in f6E, fB0 and fB2; sets f78 to the address of D_80115988, f08 = 1, f10 = 0, f09 = 2, the
 * halfword at +0xA = 0, then calls func_800322A8(rec, 0, 0) and func_80104154(rec). */
void func_80104030(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 tabval;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout; word store then the overlapping f15E store, as in func_80107700 */
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    arg0->f328 = 0xE;
    *(u32 *)((u8 *)arg0 + 0x32C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x330) = 0; /* PS1-layout */
    arg0->f33C = 0;
    arg0->f340 = 0;
    func_80036478((u8 *)arg0 + 0x34C, 0, -0x60U); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x35C) = ((StgMove *)arg0)->pos; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x364) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x368) = PS1_A(func_80036294(arg0->f0C)); /* PS1-layout */
    tabval = PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[0x28]; /* PS1-layout */
    arg0->f78 = PS1_A(D_80115988);
    arg0->f08 = 1;
    arg0->f10 = 0;
    arg0->f09 = 2;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
    arg0->f6E = tabval;
    arg0->fB0 = tabval;
    arg0->fB2 = tabval;
    func_800322A8((u8 *)arg0, 0, 0);
    func_80104154((u8 *)arg0);
}

#include "nearobj.h"
#include "actoranim.h"
s32 func_8003648C(void *, u8 *);
s32 func_8010490C(u8 *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 D_8011597C[];

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout): remembers the animation (+0xAC into +0xAD), copies the motion block
 * (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at +0x32A, follows func_8003648C on +0x34C into group flag 0x10, runs
 * func_8010490C with group flag 4, the state handler (row D_8011597C), and with group flag 1 (state done) state 0 stays 0 and states 1 and 2 free the record
 * (func_80031824); then +0xA = 0 and the flag clears. Counts the halfword +0x332 down, restarts the animation (func_800322A8) if it changed or else steps it
 * (func_80032488), runs func_8002C8CC with 0x30 and 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 2, copies the position to +0x334
 * and starts the effect func_800341BC on it. */
void func_80104154(u8 *arg0) {
    u8 *s;

    ((StgRec *)arg0)->fAD = ((StgRec *)arg0)->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    ((StgRec *)arg0)->f15E = 0x4210;
    s = (u8 *)arg0 + 0x328; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x32A) = rand(); /* PS1-layout */
    if (func_8003648C((u8 *)arg0 + 0x34C, (u8 *)arg0) != 0) { /* PS1-layout */
        *(u16 *)s = *(u16 *)s | 0x10;
    } else {
        *(u16 *)s = *(u16 *)s & 0xFFEF;
    }
    if (*(u16 *)s & 4) {
        func_8010490C((u8 *)arg0);
    }
    PS1_FN(StgFn, D_8011597C[((StgRec *)arg0)->f09])((StgRec *)arg0);
    if (*(u16 *)s & 1) {
        switch (((StgRec *)arg0)->f09) {
        case 0:
            ((StgRec *)arg0)->f09 = 0;
            break;
        case 1:
        case 2:
            func_80031824((u8 *)arg0);
            break;
        }
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout */
        *(u16 *)s = *(u16 *)s & 0xFFFE;
    }
    if (*(s16 *)(s + 0xA) != 0) { /* PS1-layout */
        *(u16 *)(s + 0xA) -= 1; /* PS1-layout */
    }
    if (((StgRec *)arg0)->fAD != *(u8 *)&((StgRec *)arg0)->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&((StgRec *)arg0)->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((((StgRec *)arg0)->f00 & 1) && (*(u16 *)s & 2)) {
        *(P8 *)(s + 0xC) = *(P8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
        *(u16 *)(s + 0xE) -= 0x28; /* PS1-layout */
        func_800341BC(s + 0xC /* PS1-layout */, 0x28, 0, 0x8000, ((StgRec *)arg0)->f01, s + 0x14 /* PS1-layout */, 0x04000000, 0x800000, 0); /* PS1-layout */
    }
}


/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801043B8(u8 *rec) {
    func_80031824(rec);
}

/* When state is 0: state++ and fAC = 0. */
void func_801043D8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

#include "stgqueue.h"
#include "playerpos.h"
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the object record of func_80031518 goes to the group's +0x3C, +0x364 of the record):
 * phase 0 sets +0xAC = 9, the group's +0x4 = 0xA and +0x6 = 0 and starts the object (byte +0 = 1, +2 = 6, +3 = 0x81, +8 = 4; group flag 0x20 when there is one) and falls
 * into phase 1, which counts +0x4 down (below 0: next phase), counts +0x6 up, moves the record (func_8002FEA4 0xC0) and gives the object the record's words +0x1C..+0x28
 * with the height +0x16 less 0x64 as its +0x20 (<< 16) and func_80030150 on its +0x1C / +0x14. Phase 2 turns +0x56 toward the player (limit 0x80) and, within 0x80
 * of the angle, sets +0xAC = 0x30 and the counter 0xF. Phase 3 counts down; at 0 the object gets +3 = 0x80, +8 = 0, +0x64 = the yaw, +0x9C = 0x20 and +0xA0 = 0xC
 * (group flag 0x20 clears) and the animation goes to 9. Phase 4 turns toward the group's +0x34, done: counter 0xA. Phase 5 counts +0x4 down and +0x6 down and moves the
 * record. Phase 6 sets group flag 1 and byte +0xF bit 1 of the object at the group's +0x40. Plays sound 0xD7 with byte +0xA6. */
void func_801043F8(StgRec *arg0) {
    PL_WORK *pl;
    u8 *s;
    s32 turn;
    s32 c;

    s = (u8 *)arg0 + 0x328; /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        arg0->fAC = 9;
        arg0->state++;
        *(s16 *)(s + 4) = 0xA; /* PS1-layout */
        *(s16 *)(s + 6) = 0; /* PS1-layout */
        *(u32 *)(s + 0x3C) = PS1_A(func_80031518()); /* PS1-layout */
        if (*(u32 *)(s + 0x3C) != 0) { /* PS1-layout */
            PS1_P(u8, *(u32 *)(s + 0x3C))[0] = 1; /* PS1-layout */
            PS1_P(u8, *(u32 *)(s + 0x3C))[2] = 6; /* PS1-layout */
            PS1_P(u8, *(u32 *)(s + 0x3C))[3] = 0x81; /* PS1-layout */
            PS1_P(u8, *(u32 *)(s + 0x3C))[8] = 4; /* PS1-layout */
            *(u16 *)s |= 0x20;
        }
        /* fall through */
    case 1:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            arg0->state++;
        }
        *(u16 *)(s + 6) += 1; /* PS1-layout */
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        ((StgMove *)PS1_P(u8, *(u32 *)(s + 0x3C)))->fix = ((StgMove *)arg0)->fix; /* PS1-layout */
        *(u32 *)(PS1_P(u8, *(u32 *)(s + 0x3C)) + 0x20) = (u32)(s32)(arg0->pos.y - 0x64) << 16; /* PS1-layout */
        func_80030150((s32 *)(PS1_P(u8, *(u32 *)(s + 0x3C /* PS1-layout */)) + 0x1C), (s16 *)(PS1_P(u8, *(u32 *)(s + 0x3C /* PS1-layout */)) + 0x14)); /* PS1-layout */
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x80);
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if ((s16)turn >= 0 ? (s16)turn < 0x80 : -(s16)turn < 0x80) {
            arg0->fAC = 0x30;
            arg0->state++;
            *(s16 *)(s + 4) = 0xF; /* PS1-layout */
        }
        break;
    case 3:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s32)((u32)*(u16 *)(s + 4) << 16) == 0) { /* PS1-layout; the shifted halfword: the plain (s16) test compiles to an andi mask instead of the original sll */
            if (*(u16 *)s & 0x20) {
                PS1_P(u8, *(u32 *)(s + 0x3C))[3] = 0x80; /* PS1-layout */
                PS1_P(u8, *(u32 *)(s + 0x3C))[8] = 0; /* PS1-layout */
                *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x3C)) + 0x64) = arg0->f56; /* PS1-layout */
                *(u32 *)(PS1_P(u8, *(u32 *)(s + 0x3C)) + 0x9C) = 0x20; /* PS1-layout */
                *(u32 *)(PS1_P(u8, *(u32 *)(s + 0x3C)) + 0xA0) = 0xC; /* PS1-layout */
                *(u16 *)s &= 0xFFDF;
            }
            arg0->fAC = 9;
            arg0->state++;
        }
        break;
    case 4:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(s + 0x34), arg0->f56, 0x80); /* PS1-layout */
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            arg0->state++;
            *(s16 *)(s + 4) = 0xA; /* PS1-layout */
        }
        break;
    case 5:
        *(u16 *)(s + 6) -= 1; /* PS1-layout; first: the original loads +6 before +4 and stores it in the branch delay slot */
        c = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = c; /* PS1-layout */
        if ((s16)c < 0) {
            arg0->state++;
        }
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        break;
    case 6:
        *(u16 *)s |= 1;
        PS1_P(u8, *(u32 *)(s + 0x40))[0xF] |= 2; /* PS1-layout */
        break;
    }
    if (arg0->fA6 != 0) {
        func_8001A050(0xD7, &arg0->pos);
    }
}

/* Four-step state machine on a stage object (state byte at +0x0A): reads the partner objects at +0x364 and +0x368,
 * plays sound 0xDA, counts down f32C / f32E, then sets bits in the partner's byte +0x0F (0x04, later 0x02) and in f328. */
void func_80104740(StgRec *rec) {
    switch (rec->state) {
    case 0:
        rec->state++;
        rec->fAC = 0x25;
        rec->f56 = (PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x368))->f56 + 0x800) & 0xFFF; /* PS1-layout */
        rec->f110 = 7;
        rec->f328 &= ~8;
        rec->f32C = 4;
        func_8001A050(0xDA, &rec->pos);
        break;
    case 1:
        rec->f32C--;
        if ((s16)rec->f32C < 0) {
            rec->fAC = 0x26;
            rec->state++;
            /* NEEDED: f328 is re-read here (a cached local: 464 B, 18 lines off) */
            if (rec->f328 & 0x20) {
                PS1_P(u8, *(u32 *)((u8 *)rec + 0x364))[8] = 0; /* PS1-layout */
                *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x364 /* PS1-layout */)) + 0x64) = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x368))->f56; /* PS1-layout */
                *(u32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x364)) + 0x9C) = 0x20; /* PS1-layout */
                *(u32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x364)) + 0xA0) = 4; /* PS1-layout */
            }
        }
        break;
    case 2:
        rec->f32E--;
        if ((s16)rec->f32E < 0) {
            rec->state++;
            if (rec->f328 & 0x20) {
                func_800318D8(PS1_P(u8, *(u32 *)((u8 *)rec + 0x364))); /* PS1-layout */
                rec->f328 &= 0xFFDF;
                PS1_P(u8, *(u32 *)((u8 *)rec + 0x368))[0xF] |= 4; /* PS1-layout */
            }
        }
        func_8002FEA4((u8 *)rec, -0xB0, 0, 0);
        break;
    case 3:
        rec->f328 |= 9;
        PS1_P(u8, *(u32 *)((u8 *)rec + 0x368))[0xF] |= 2; /* PS1-layout */
        break;
    }
}

/* Reads the word f33C. When its low 24 bits (amt) are nonzero: if mask 0x38000000 is set and
 * f328 has mask 8, f332 += amt; then if f33C has mask 0x20000000 or f332 >= byte 0x29 of the
 * record found through D_80098844[0] at index f02, it plays func_8001A050(0xA2, &pos), sets f09
 * = 1, the halfword at +0xA = 0, f332 = 0 and f56 = (f56 of the record at the word +0x368, plus
 * 0x800) & 0xFFF; otherwise it plays func_8001A050(0xA0, &pos). With mask 0x38000000 set but
 * f328 lacking mask 8 it also plays 0xA0, and in both cases f15E = 0x7FFF. With no 0x38000000
 * bits it plays func_8001A050(0xA3, &pos). Returns 1. */
s32 func_8010490C(u8 *arg0) {
    u32 w = ((StgRec *)arg0)->f33C;
    u32 amt = w & 0x00FFFFFF;
    u16 face; /* narrow: u32 or s32 here changes 1 line (the 0x56 halfword is kept in a u16) */

    if (amt != 0) {
        if (w & 0x38000000) {
            if (((StgRec *)arg0)->f328 & 8) {
                ((StgRec *)arg0)->f332 = ((StgRec *)arg0)->f332 + amt;
                if ((((StgRec *)arg0)->f33C & 0x20000000) || (((StgRec *)arg0)->f332 >= PS1_P(u8, PS1_P(u32, D_80098844[0])[((StgRec *)arg0)->f02])[0x29] /* PS1-layout */)) {
                    func_8001A050(0xA2, &((StgRec *)arg0)->pos);
                    face = PS1_P(StgRec, *(u32 *)(arg0 + 0x368))->f56; /* PS1-layout */
                    ((StgRec *)arg0)->f09 = 1;
                    *(u16 *)(arg0 + 0xA) = 0; /* PS1-layout */
                    ((StgRec *)arg0)->f332 = 0;
                    ((StgRec *)arg0)->f56 = (face + 0x800) & 0xFFF;
                } else {
                    func_8001A050(0xA0, &((StgRec *)arg0)->pos);
                }
            } else {
                func_8001A050(0xA0, &((StgRec *)arg0)->pos);
            }
            ((StgRec *)arg0)->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &((StgRec *)arg0)->pos);
        }
    }
    return 1;
}

extern u32 D_80115EF0[];

/* Runs the state handler of a stage record: calls the function that the table D_80115EF0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80104A18(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115EF0[obj->f08])(obj);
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
extern u8 D_80115EE4[];
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with func_8002F9C4 (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (func_800322A8) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        func_8002F9C4((u8 *)actor, &actor->f03);
    } else {
        func_8002F9C4((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->f158 = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->f158 = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->f158 = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->f158 = 0x2000200;
        size_b = 0x200;
    }
    *(u32 *)((u8 *)actor + 0x15C) = size_b; /* PS1-layout */
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = actor->pos;
    sub->fA = actor->f56;
    actor->f10 = PS1_A(D_80115EE4);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f44 = 0;
    actor->f48 = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    func_800322A8((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

u8 func_80107380(StgRec *, s32, s32);
void func_801071D8(StgRec *arg0);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
s32 func_80048E6C(u8 *arg0);
typedef struct {
    u8 b[8];
} Bytes8;
PS1_LAYOUT(Bytes8, 8);
extern u32 D_80115994[];
extern u32 D_80115EFC[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (func_80107380 with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls func_801071D8 when the sub-record's flag 2 is set, runs the
 * mode handler D_80115EFC[f09], puts the height f16/f20 on the ground (func_80048E6C) unless bit 0x20 of f0D is set, starts the new animation (func_800322A8) when fAC
 * changed or else steps the current one (func_80032488), draws with the three words of the row D_80115994[f02] (func_8002C8CC) when flag 2 of byte f00 is set, and
 * queues the collision test (func_80051B68) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgMove *move;
    StgSub *sub;
    u32 *shape;

    shape = D_80115994 + actor->f02 * 3;
    sub = &actor->sub;
    if (func_80107380(actor, 0, actor->f368)) {
        move = (StgMove *)actor;
        actor->fAD = ((u8 *)actor)[0xAC]; /* PS1-layout */
        *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
        move->fix2 = move->fix;
        *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            func_801071D8(actor);
        }
        PS1_FN(StgFn, D_80115EFC[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = func_80048E6C((u8 *)actor);
            actor->f20 = (u32)actor->pos.y << 16;
        }
        if (actor->fAD != ((u8 *)actor)[0xAC]) { /* PS1-layout */
            func_800322A8((u8 *)actor, ((u8 *)actor)[0xAC], 0); /* PS1-layout */
        } else {
            func_80032488(actor);
        }
        if (actor->f00 & 2) {
            func_8002C8CC((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            func_80051B68((u8 *)actor, 1, -1, 0);
        } else {
            func_80051B68((u8 *)actor, 3, -1, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80104DD0(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 D_80115F20[];

/* Runs the state handler of a stage record: calls the function that the table D_80115F20 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80104DF0(StgRec *obj) {
    PS1_FN(StgFn, D_80115F20[obj->state])(obj);
}

extern u8 D_80115F30[][16];
s32 func_801072E0(s32);
/* Sets fAC = func_801072E0(f02), f350 to a random entry (rand() & 0xF) of the row D_80115F30[f0E
 * & 3], and state++. */
void func_80104E2C(StgRec *arg0) {
    u8 *row = D_80115F30[arg0->f0E & 3];

    arg0->fAC = func_801072E0(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_80107240(s32);

/* Counts f350 down; at 0 it reloads f350 with 0x78 when f02 == 0x49 (else 1), sets fAC =
 * func_80107240(f02) and state++. */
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

/* Proceeds when f350 is already 0 or counts down to 0; then if fA7 < 0, f02 == 0x49 gives fAC =
 * 9 and state++, any other f02 gives state = 0. */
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

/* Sets state = 0 when fA7 < 0. */
void func_80104F78(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80115F70[];

/* Runs the state handler of a stage record: calls the function that the table D_80115F70 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80104F94(StgRec *obj) {
    PS1_FN(StgFn, D_80115F70[obj->state])(obj);
}

s16 func_80107330(StgRec *, s32);

/* Sets f35C = 0, f35E and f366 to f0E * 8, f44 = func_80107330(rec, 1), f46 = 0, f48 = 0 and
 * state++. */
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
/* Picks s from D_80115F9C at offset (f0D & 0x30) plus rand() & 0xF. Case 0: fAC =
 * func_801072F0(f02), f44 = func_80107330(rec, 1). Case 1: fAC = func_801072E0(f02) and the row
 * D_80115FDC[1]. Other values: when f35E == (s16)f366 s becomes 0xFF, else fAC =
 * func_801072F0(f02), f64 = f352 (f352 + 0x800 masked with 0xFFF when f35C is 0) and the row
 * D_80115FFC. Then f350 = a random entry of the row (D_80115FDC[0] by default), and unless s is
 * 0xFF, state += s + 1. */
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

/* Calls func_8002FEA4(rec, f44, 0, 0), then counts f35E down: at 0 f64 = (f0F & 0xF when f35C is
 * nonzero, else f0F >> 4) << 8 and state = 5; otherwise counts f350 down and at 0 sets state =
 * 1; otherwise when func_80107380(rec, 0x40, 0x64) is nonzero sets fAC = func_801072E0(f02),
 * f350 = 0x3C and state = 9. */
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

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_80105270(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 func_80031D5C(s32, s32, s32);

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40), masked with 0xFFF. When delta is 0: state
 * = 1, f35C = 1 - f35C and f35E = f366 - f35E. */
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

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40), masked with 0xFFF. When delta is 0: f350 =
 * 0x14, fAC = func_801072E0(f02) and state++. */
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

/* Counts f350 down; at 0 sets fAC = func_80107240(f02), f350 = 0x46 and state++. */
void func_80105390(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_80107240(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_801072F0(u8);
/* Sets fAC = func_801072E0(f02) when fA7 < 0 and f02 != 0x49. Counts f350 down; at 0: f02 ==
 * 0x49 gives fAC = 9 and state = 10, else fAC = func_801072F0(f02) and state++. In both cases
 * f64 = f352 (f352 + 0x800 masked with 0xFFF when f35C is 0) and f35E = f366. */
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

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40), masked with 0xFFF. When delta is 0: state
 * = 1; if f35C is nonzero, pos = f354, fix = pos << 16 on each axis and f56 = f352; then f35C =
 * 1 - f35C. */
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

s32 func_801072F0(u8);
/* Counts f350 down; at 0: when func_80107380(rec, 0x40, 0x64) is nonzero, f350 = 0x3C if f35E >=
 * f366 - 5, else fAC = func_801072F0(f02), state = 4 and f64 = (f56 + 0x800) & 0xFFF; when it is
 * 0, state = 1. */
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

/* When fA7 < 0: state = 8 and fAC = func_801072F0(f02). */
void func_8010563C(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_801072F0(arg0->f02);
    }
}

extern u32 D_8011600C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011600C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80105680(StgRec *obj) {
    PS1_FN(StgFn, D_8011600C[obj->state])(obj);
}

/* Sets f35C, f35E, f362, f46 and f48 to 0, stores (s16)(f0E << 3) in both f366 and f360, and
 * increments state. */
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
/* Random behaviour picker: sel = D_80116028[rand() & 0xF]. Cases 0, 1 and 2 advance the state (by 1 or 2 depending on f35E, by 3, by 4) and
 * set fAC (case 0: 2 when bit 3 of f0D is set, else func_801072F0 of f02; case 1: func_801072E0 of f02; case 2: func_801072F0 of f02). They
 * pick row 0, 1 or 2 of D_80116038 (any other sel uses row 0). Case 0 also sets f44 from func_80107330 and case 2 sets f364 = f56 + 0x800
 * (masked to 0xFFF). Finally stores a random entry (rand() & 0xF) of the chosen row in f8 of the tail record at +0x348. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801056F0(StgRec *rec) {
    StgSubTail *t;
    u8 *row = D_80116038[0];
    u8 sel = D_80116028[rand() & 0xF];

    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (sel) {
    case 0:
        if (rec->f35E == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if ((u8)rec->f0D & 8) {
            rec->f44 = func_80107330(rec, 2);
            rec->fAC = 2;
        } else {
            rec->f44 = func_80107330(rec, 1);
            rec->fAC = func_801072F0(rec->f02);
        }
        row = D_80116038[0];
        break;
    case 1:
        rec->fAC = func_801072E0(rec->f02);
        row = D_80116038[1];
        rec->state += 3;
        break;
    case 2:
        rec->fAC = func_801072F0(rec->f02);
        row = D_80116038[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}
#else
INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text_80103168", func_801056F0);
#endif

/* Two-part handler over the sub tail at +0x348. Part 1: when f362 == 0 and f35C == 0 and f360 ==
 * f366, f56 = f352, pos = f354 and f1C, f20, f24 = pos x, y, z << 16; when f362 != 0 and tail
 * f14 == 0 and tail f18 == 1, f56 = (fA + 0x800) & 0xFFF, pos = the 6 bytes at tail + 0xC and
 * f1C, f20, f24 are set the same way. Part 2 (always): func_8002FEA4(rec, f44, 0, 0), then
 * f18--; at 0: f64 = (f56 + 0x800) & 0xFFF, f16 = 1 - f16, state = 1; otherwise f8--; at 0:
 * state = 1; otherwise when func_80107380(rec, 0x40, 0x64) is nonzero: fAC = func_801072E0(f02),
 * f8 = 0x3C, state = 6. */
void func_8010585C(StgRec *arg0) {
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
            arg0->f20 = (u32)(s32)arg0->pos.y << 16; /* the position's y, between x and z */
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
        } else if (func_80107380(arg0, 0x40, 0x64)) {
            arg0->fAC = func_801072E0(arg0->f02);
            tail->f8 = 0x3C;
            arg0->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80107380(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_801072E0(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (func_80107380(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_801072E0(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_80105B60(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* delta = func_80031D5C(f364, f56, f350). When (s16)delta == 0: f35C = 1 - f35C (only if f35E !=
 * 0), state = 1, f362 = 1 - f362 and f360 = f366 - f360 + 1. Always f56 = (f56 + (s16)delta) &
 * 0xFFF. */
void func_80105B88(StgRec *arg0) {
    s32 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if ((s16)delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

/* Decrements f350; at 0: when func_80107380(rec, 0x40, 0x64) is nonzero, fAC =
 * func_801072F0(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise state =
 * 1. */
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

/* Runs the state handler of a stage record: calls the function that the table D_80116068 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80105CBC(StgRec *obj) {
    PS1_FN(StgFn, D_80116068[obj->state])(obj);
}

/* Sets f44 = func_80107330(rec, 1), f46 = 0, f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * increments state. */
void func_80105CF8(StgRec *arg0) {
    arg0->f44 = func_80107330(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 f14;        /* 0x14 (StgRec f35C) */
    u16 f16;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 D_80116094[];
extern u8 D_801160B4[];
extern u8 D_80116084[];
extern u8 D_801160A4[];
extern u8 D_801160C4[];
/* Picks the next action of the st05 enemy from a random row (D_80116094 for kind 0x2A, else D_80116084): 0 = walk (toward the player, func_801072F0, or
 * away when f0D bit 3 or a second random row says so), 1 = turn (func_801072E0), 2 = return to the home position when the object is outside its box
 * (else nothing), 3 = turn to a random heading and set f366; then draws the countdown f350 from D_801160C4 and adds the action to the state.
 * The same function as st05's func_8010E73C (identical asm: tools/families.py). */
void func_80105D54(StgRec *arg0) {
    StgSubBox *t = (StgSubBox *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (arg0->f02 == 0x2A) {
        row = D_80116094;
        away = D_801160B4;
        wait = D_801160C4; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = D_80116084;
        away = D_801160A4;
        wait = D_801160C4;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((arg0->f0D & 8) || away[rand() & 0xF] != 0) {
            arg0->fAC = 2;
            arg0->f44 = func_80107330(arg0, 2);
        } else {
            arg0->fAC = func_801072F0(arg0->f02);
            arg0->f44 = func_80107330(arg0, 1);
        }
        break;
    case 1:
        arg0->fAC = func_801072E0(arg0->f02);
        break;
    case 2:
        hx = t->f14;
        hz = t->f16;
        dx = arg0->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = arg0->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            arg0->f44 = func_80107330(arg0, 1);
            arg0->fAC = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        arg0->f64 = rand() & 0xFFF;
        arg0->fAC = func_801072F0(arg0->f02);
        t->f1E = 1;
        break;
    }
    t->f8 = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

/* When (func_80107380(rec, 0x40, 0x64) & 0xFF) is nonzero: if f02 == 0x2A, f360 = state, state =
 * 6 and f362 = (u8)fAC, else state = 1; either way it returns. Otherwise: func_8002FEA4(rec,
 * f44, 0, 0); pos.x is clamped to f354.x +/- f35C and, if it was out of range, state = 5, f366 =
 * 2, f64 = 0x1000 - f56 and f350 += 0xA; pos.z is clamped to the halfword at +0x358 +/- f35E
 * and, if it was out of range, state = 5, f64 = (0x800 - f56) & 0xFFF, tail f1E = 2 and tail f8
 * += 0xA; then f1C, f20, f24 = pos << 16, and decrementing f350 to 0 sets state = 1. */
void func_80105F7C(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_80107380(arg0, 0x40, 0x64) & 0xFF) {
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

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_8010611C(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* When func_80107380(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = (u8)fAC, state = 6 and
 * fAC = func_801072E0(f02); otherwise decrements f350 and sets state = 1 when it reaches 0.
 * After the if/else, always func_8002FEA4(rec, f44, 0, 0) and f56 = (f56 + 0x80) & 0xFFF. */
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

s32 func_80031D5C(s32, s32, s32);

/* delta = (s16)func_80031D5C(f64, f56, 0x40). When delta == 0, state = f366. Always f56 = (f56 +
 * delta) & 0xFFF. */
void func_801061EC(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

/* Sets f64 = (f56 + 0x800) & 0xFFF, fAC = func_801072F0(f02), f366 = 1 and state = 5. */
void func_80106250(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_801072F0(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_801160D4[];

/* Runs the state handler of a stage record: calls the function that the table D_801160D4 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_801062A0(StgRec *obj) {
    PS1_FN(StgFn, D_801160D4[obj->sub.cnt])(obj);
}

void func_80063BC8(s32, s32, s32, s32);
/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_801062DC(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_801072E0(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0[];
/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_801063C8(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_80107240(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_801072E0(obj->f02);
    }
}

extern s8 D_800987B0[];
/* f56 = (f56 + (s16)func_80031BEC(&pos, D_800B51C4, f56, sub.f6)) & 0xFFF. When fA7 < 0: fAC =
 * func_801072E0(f02) and sub.cnt--. When the s8 D_800987B0[0] == 0: sub.cnt = 3, sub.flags &=
 * 0xFFFB and fAC = func_801072E0(f02). */
void func_8010649C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_801072E0(arg0->f02);
    }
}

/* Switch on sub.f2. Case 1 returns 1 when state is 4, 5 or 8, else 0; case 3 returns 1 when
 * state is 4 or 5, else 0; any other value returns 0. */
u8 func_80106540(StgRec *arg0) {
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

u8 func_80106540(StgRec *arg0);
/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_801065C4(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_80106540(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801160E4[];

/* Runs the state handler of a stage record: calls the function that the table D_801160E4 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80106688(StgRec *obj) {
    PS1_FN(StgFn, D_801160E4[obj->sub.cnt])(obj);
}

/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_801066C4(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_801072E0(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_801067B0(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_80107240(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_801072E0(obj->f02);
    }
}

/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_80106884(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_80106540(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801160F0[];

/* Runs the state handler of a stage record: calls the function that the table D_801160F0 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80106948(StgRec *obj) {
    PS1_FN(StgFn, D_801160F0[obj->sub.cnt])(obj);
}

/* Saves sub.f4 = f56 and sub.f2 = fAC, then r = func_80107380(rec, 0xFA, 0xC8). When r is
 * nonzero, fAC = func_801072E0(f02), sub.f6 = an eighth of the absolute value of the bearing
 * func_80031BEC(&pos, player pos, f56, 0x800), sub.cnt++ and the last argument k = f0C.
 * Otherwise g = (s16)func_80031BEC(&pos, player pos, f56, 0x20) > 0, sub.f6 = g, fAC = 3 if g
 * else 4, sub.cnt = 4 and k = f0C + 1. Finally func_80063BC8(&pos, 0, 0, (u8)k). */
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

extern s8 D_800987B0[];

/* When the s8 D_800987B0[0] == 0: sub.flags &= 0xFFFB, fAC = 5 if sub.f6 != 0 else 6, and
 * sub.cnt++. */
void func_80106AD8(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0[0] == 0) {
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

/* When fA7 < 0: fAC = func_801072E0(f02), then fAC = sub.f2 (overwriting it), sub.flags |= 2 and
 * f09 = f0D & 7. */
void func_80106B28(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80116108[];

/* Runs the state handler of a stage record: calls the function that the table D_80116108 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80106B8C(StgRec *obj) {
    PS1_FN(StgFn, D_80116108[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* Saves sub.f4 = f56 and sub.f2 = fAC; sets D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask
 * 0x02 of the player record's f00. Calls Camera_move_start_scene_hold with a vector (pos.x,
 * pos.y - 0x30, pos.z), 0x100, func_80031198 of the object's pos and the player's pos, and
 * D_800A396C + 0x6C. Then fAC = func_801072E0(f02), sub.f6 = an eighth of the absolute value of
 * func_80031BEC(&pos, player pos, f56, 0x800), and sub.cnt++. */
void func_80106BC8(StgRec *arg0) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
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
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, func_80031198(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    arg0->fAC = func_801072E0(arg0->f02);
    sub = &arg0->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
/* When func_8003A13C() == 0: func_80063BC8(&pos, 0xD, 0, (u8)f0C) and sub.cnt++. Always f56 =
 * (f56 + (s16)func_80031BEC(&pos, player pos, f56, sub.f6)) & 0xFFF. */
void func_80106D28(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, sub.f6)) & 0xFFF. If D_800987B0[0] == 0:
 * sub.flags &= 0xFFFB, sub.cnt += 2, fAC = func_801072E0(f02) and
 * Camera_move_end_scene_restore(); otherwise when D_800C1B10 == 6, sub.cnt++. */
void func_80106DB0(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_801072E0(arg0->f02);
        Camera_move_end_scene_restore();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

/* When D_800C1B10 == 3: Moji_work_stop_all(), func_80053A08(0, 0xDC) and sub.cnt--. */
void func_80106E68(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        Moji_work_stop_all();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
/* delta = func_80031D5C(sub.f4, f56, sub.f6). When (s16)delta == 0 or mask 0x80 of f0D is set,
 * and func_8003A13C() == 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the player
 * record's f00, fAC = sub.f2, sub.flags |= 2 and f09 = f0D & 7. Always f56 = (f56 + (s16)delta)
 * & 0xFFF. */
void func_80106EC0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_8011611C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011611C holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80106F94(StgRec *obj) {
    PS1_FN(StgFn, D_8011611C[obj->sub.cnt])(obj);
}

/* Saves old = fAC, then fAC = 8, sub.cnt++, sub.f4 = f56 and sub.f2 = old; sub.f6 = an eighth of
 * the absolute value of func_80031BEC(&pos, D_800B51C4, f56, 0x800); then func_80063BC8(&pos, 0,
 * 0, (u8)f0C). */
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

/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, sub.f6)) & 0xFFF. When D_800987B0[0] == 0:
 * fAC = 9, sub.flags &= 0xFFFB and sub.cnt++. */
void func_801070B8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        arg0->fAC = 9;
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt++;
    }
}

/* delta = func_80031D5C(sub.f4, f56, sub.f6). When fA7 < 0 and (s16)delta == 0: fAC =
 * func_801072E0(f02), then fAC = sub.f2, sub.flags |= 2 and f09 = f0D & 7. Always f56 = (f56 +
 * (s16)delta) & 0xFFF. */
void func_80107138(StgRec *arg0) {
    s32 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && (s16)delta == 0) {
        arg0->fAC = func_801072E0(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* obj = the record whose address is the word D_800B5334. When obj == rec: obj->f09 = 6 if f02 ==
 * 0x34, 7 if 0x11, 8 if 0x49, else 4; then sub.cnt = 0 and sub.flags = (flags | 4) & 0xFFFD. */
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

/* Switch on arg0 & 0xFF: 0, 0x39 and 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53 returns
 * (rand() & 1) | 8; any other value returns 8. */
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

/* Returns whether (arg0 & 0xFF) == 0x11. */
s32 func_801072E0(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

/* Returns 0 when the byte is 0x39, 0x4C or 0x4D, else 1. */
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

/* Returns a halfword: when (u8)arg1 != 1, 0x40 if f02 == 0x2A, 0x140 if f02 == 5, else 0x180;
 * when arg1 == 1, the byte D_80115E74[f02]. */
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

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (D_800B51C4, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 func_80107380(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - D_800B51C4[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

void func_8002F9EC(u8 *, s32);
void func_80032488(void *);
extern u8 D_800C4C51;
extern s32 D_800C4C58;

/* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC, then switches on f08. Case
 * 0 sets mask 0x02 of f00, func_8002F9EC(rec, 0), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, fAC = 0, fAD = 0xFF, f44 = 0, f46 = 0 and f08++. Case 1, when D_800C4C51 == 4,
 * f44 = 6, f46 = 0xC and f08++. Case 2, when D_800C4C58 == 0x96, f08++. Case 3 does f44 += 2
 * when f44 < 0xC, then f46 += 3 when f44 < 0x18. After the switch: func_8002FEA4(rec, (s16)(f44
 * times 0x10), (s16)(-f46 times 0x10), 0); then func_800322A8(rec, fAC, 0) when fAC != fAD, else
 * func_80032488(rec). */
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

extern u32 D_80116128[];

/* Copies pos, fix and rot to pos2, fix2 and rot2, calls the function D_80116128[f03] holds with
 * the record, then, when mask 0x02 of f00 is set, func_8002C8CC(rec, 0xC, 0x200, 0). */
void func_80107634(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;


    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80116128[arg0->f03])(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

extern u8 D_80116138[];
/* Initialiser that sets f54 = 0, f58 = 0, f64 = 0x40, mask 0x02 of f00, calls func_8002F9C4(rec,
 * NULL), sets f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210 and f78 = the address
 * of D_80116138. pos.y = func_80048E6C(rec) with f20 = (u32)(s16)pos.y << 16; f360 = 0xA, f44 =
 * 0x80; clears f6E, fB0, fB2, f10, f362, f364, f74, the words at +0x348 and +0x34C, f46, f48 and
 * the word at +0x350; the word at f354 = 0x80; f09 = 0 and f0C = 0. */
void func_80107700(StgRec *arg0) {
    s32 h;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout; word store over the halfword pair, f15E is written next; matching: the word store then the overlapping f15E store; combining them into the final value changes the code */
    arg0->f15E = 0x4210;
    arg0->f78 = PS1_A(D_80116138);
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)(s32)(s16)h << 0x10;
    arg0->f360 = 0xA;
    arg0->f44 = 0x80;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = 0;
    arg0->f362 = 0;
    arg0->f364 = 0;
    arg0->f74 = 0;
    *(u32 *)&arg0->sub = 0;
    *(u32 *)&arg0->sub.f4 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    *(u32 *)((u8 *)arg0 + 0x350) = 0; /* PS1-layout */
    *(u32 *)&arg0->f354 = 0x80;
    arg0->f09 = 0;
    arg0->f0C = 0;
}
