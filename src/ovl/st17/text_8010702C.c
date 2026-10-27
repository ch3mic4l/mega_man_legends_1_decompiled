#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgmove.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(ObjHdr *arg0);
extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *, s32, s32);
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2);
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
void func_80107330(u8 *rec, void *cur);
extern s32 D_800C4C58;

void func_8010702C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgTabRec *t;
    u8 a;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = *(u8 *)&arg0->fAC; /* fAC is s8 in StgRec; the original loads it unsigned */
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */;
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        arg0->f15E = 0x4210;
        arg0->fAC = 6;
        arg0->fAD = 0xFF;
        arg0->f78 = 0;
        t->f02 = 0x37;
        t->f00 = 0;
        func_801072E0(arg0, (StgInitA *)t, 0);
        func_80107308(arg0, (StgInitB *)t, 0);
        arg0->f08 += 1;
        /* fall through */
    case 1:
        if (t->f00 == 0x92) {
            arg0->f08 += 1;
        }
        break;
    case 2:
        arg0->fAC = 7;
        t->f02 = 0;
        arg0->f08 += 1;
        break;
    case 3:
        if (arg0->fA7 == -1) {
            arg0->f08 += 1;
        }
        break;
    case 4:
        arg0->fAC = 8;
        arg0->f08 += 1;
        break;
    case 5: /* empty arm kept: the jump table has six entries */
        break;
    }
    *(u16 *)t += 1; /* PS1-layout: a bare halfword store; a struct-field store lets cc1 hoist the D_800C4C58 load above it */
    switch (D_800C4C58) { /* the arms with identical bodies (0x1E, 0x37, 0x91) are kept apart: merged, cc1 compiles them to one shared block */
    case 0x1E:
        func_80107308(arg0, (StgInitB *)t, 1);
        break;
    case 0x37:
        func_80107308(arg0, (StgInitB *)t, 1);
        break;
    case 0x87:
        func_801072E0(arg0, (StgInitA *)t, 1);
        func_80107308(arg0, (StgInitB *)t, 0);
        break;
    case 0x91:
        func_80107308(arg0, (StgInitB *)t, 1);
        break;
    case 0xAF:
    case 0x2D:
        func_80107308(arg0, (StgInitB *)t, 0);
        break;
    }
    func_80107330((u8 *)arg0, t);
    a = *(u8 *)&arg0->fAC;
    if (a != arg0->fAD) {
        func_800322A8((u8 *)arg0, a, t->f02);
        return;
    }
    func_80032488(arg0);
}

extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B5F8[arg2];
}

extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B600[arg2];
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
void func_80107330(u8 *rec, void *cur) {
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
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x33, 0x37, 5));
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
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x33, 0x37, 5));
    }
    arg1->f10 = arg1->fF;
}

extern u32 D_8011B618[];

void func_80107478(u8 *arg0, s32 arg1) {
    u32 word;

    arg0[4] = 0;
    word = D_8011B618[arg1];
    arg0[5] = 0;
    *(u32 *)(arg0 + 8) = word; /* PS1-layout */
}

extern u32 D_8011B63C[];

void func_80107498(u8 *arg0, s32 arg1) {
    u32 word;

    arg0[6] = 0;
    word = D_8011B63C[arg1];
    arg0[7] = 0;
    *(u32 *)(arg0 + 0xC) = word; /* PS1-layout */
}

/* The script cursors (two text streams) at 0x4 of the sub-record handed to func_801074B8 (PS1-layout, as the setters above). */
typedef struct {
    u8 pad0[4];
    s8 f4, f5, f6, f7;
    u32 f8, fC;
} StgTxtCur;
PS1_LAYOUT(StgTxtCur, 0x10);

void func_801074B8(u8 *arg0, u8 *arg1) {
    StgTxtCur *t = (StgTxtCur *)arg1;

    /* The text pointer is re-read at every use (a local copy changes the register use and the load order). */
    if (t->f5 == 0) {
        if (PS1_P(s8, t->f8)[t->f4] != 0x7E) {
            if (PS1_P(s8, t->f8)[t->f4] == 0x7F) {
                t->f4 = 0;
            }
            func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404(PS1_P(s8, t->f8)[t->f4], 0x33, 0x37, 5));
            t->f5 = PS1_P(s8, t->f8)[t->f4 + 1];
            t->f4 = t->f4 + 2;
        }
    } else {
        t->f5 = t->f5 - 1;
    }
    if (t->f7 == 0) {
        if (PS1_P(s8, t->fC)[t->f6] != 0x7E) {
            if (PS1_P(s8, t->fC)[t->f6] == 0x7F) {
                t->f6 = 0;
            }
            func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404(PS1_P(s8, t->fC)[t->f6], 0x33, 0x37, 5));
            t->f7 = PS1_P(s8, t->fC)[t->f6 + 1];
            t->f6 = t->f6 + 2;
        }
    } else {
        t->f7 = t->f7 - 1;
    }
}

void func_80033A28(u8 *rec);
void func_8003346C(u8 *rec);
void func_801074B8(u8 *, u8 *);
extern u8 D_800C4C48[];

void func_8010761C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *t;
    u8 *sc;
    s32 v;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    sc = D_800C4C48;
    t = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f0C = 0;
        arg0->f0D = 0;
        func_80107478(t, 0);
        func_80107498(t, 0);
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f08 += 1;
        break;
    case 2:
        arg0->f48 = 0x20;
        arg0->f08 += 1;
        /* fall through */
    case 3:
        func_8002FEA4((u8 *)arg0, arg0->f48, 0, 0);
        func_80032488(arg0);
        break;
    case 1:
    case 4:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        break;
    }
    if (sc[9] == 6) {
        v = *(s32 *)(sc + 0x10); /* PS1-layout */
        /* one test per value, in the original's order: grouped with || (identical bodies merged), cc1 compiles a different chain */
        if (v == 0x2D) {
            func_80107478(t, 1);
        } else if (v == 0x35) {
            func_80107478(t, 0);
        } else if (v == 0x41) {
            func_80107498(t, 2);
        } else if (v == 0x96) {
            func_80107498(t, 0);
        } else if (v == 0xA0) {
            func_80107478(t, 1);
        } else if (v == 0xA8) {
            func_80107478(t, 0);
        } else if (v == 0xC8) {
            func_80107478(t, 1);
        } else if (v == 0xD0) {
            func_80107478(t, 0);
        } else if (v == 0xDA) {
            func_80107498(t, 1);
        } else if (v == 0xE6) {
            func_80107498(t, 0);
        }
        func_801074B8((u8 *)arg0, t);
    }
}

void func_80107AEC(void *arg0, void *arg1);
extern u32 D_8011B648[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): runs the state handler indexed by f09, steps
 * the animation with func_80032488 when f0D is 0, then calls the stage's block helper on the block at +0x4E0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010787C(ObjHdr *h) {
    u8 *sub = (u8 *)h + 0x4E0; /* PS1-layout */

    PS1_FN(StgFn, D_8011B648[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80107AEC((StgRec *)h, sub);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_8010787C);
#endif

void func_80107AA4(StgRec *unused, StgTabRec *t, s32 arg2);

void func_801078F0(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout */
    arg0->f00 |= 0x2;
    func_8002F9C4((u8 *)arg0, 0);
    func_800322A8((u8 *)arg0, 1, 0);
    func_80107AA4(arg0, (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */, 6);
    arg0->f0D = 0;
    arg0->f09 += 1;
}

void func_80107970(StgRec *r) {
    u8 *arg0 = (u8 *)r;
    StgTabRec *t = (StgTabRec *)(arg0 + 0x4E0) /* PS1-layout */;

    switch (D_800C4C58) {
    case 0x1E:
        func_800322A8(arg0, 2, 0);
        func_80107AA4((StgRec *)arg0, t, 0);
        break;
    case 0x2D:
        func_80107AA4((StgRec *)arg0, t, 1);
        break;
    case 0x5F:
        func_80107AA4((StgRec *)arg0, t, 2);
        break;
    case 0x64:
        func_80107AA4((StgRec *)arg0, t, 3);
        break;
    case 0x78:
        func_800322A8(arg0, 3, 0);
        break;
    case 0x8C:
        func_80107AA4((StgRec *)arg0, t, 4);
        break;
    case 0xBE:
        func_80107AA4((StgRec *)arg0, t, 5);
        break;
    }
}

extern u32 D_8011B700[];
extern u32 D_8011B71C[];

void func_80107AA4(StgRec *unused, StgTabRec *t, s32 arg2) {
    t->f04 = 0;
    t->f00 = 0;
    t->f0A = 0;
    t->f06 = 0;
    t->f08 = -1;
    t->f02 = -1;
    t->f0C = D_8011B700[arg2];
    t->f10 = D_8011B71C[arg2];
}

void func_80107AEC(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f08 = (s16)t->f06;
}

void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
void func_80107EF8(u8 *rec, void *cur);
extern u8 D_800C4C51;

void func_80107C38(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgTabRec *t;
    u8 a;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = *(u8 *)&arg0->fAC; /* fAC is s8 in StgRec; the original loads it unsigned */
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */;
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        arg0->f15E = 0x4210;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        t->f02 = 0;
        func_80107EA8(arg0, (StgInitA *)t, 0);
        func_80107ED0(arg0, (StgInitB *)t, 0);
        arg0->f08 += 1;
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (D_800C4C51 == 3 && D_800C4C58 == 0xA) {
            func_80107EA8(arg0, (StgInitA *)t, 2);
            arg0->f08 += 1;
        }
        break;
    case 2:
        switch (D_800C4C58) { /* 0x1E and 0x46 have identical bodies, kept apart as in the original layout */
        case 0x1E:
            func_80107ED0(arg0, (StgInitB *)t, 2);
            break;
        case 0x32:
            func_80107EA8(arg0, (StgInitA *)t, 2);
            break;
        case 0x46:
            func_80107ED0(arg0, (StgInitB *)t, 2);
            break;
        case 0x8C:
            func_80107EA8(arg0, (StgInitA *)t, 2);
            /* fall through */
        case 0x3C:
            func_80107ED0(arg0, (StgInitB *)t, 1);
            break;
        }
        break;
    }
    func_80107EF8((u8 *)arg0, t);
    a = *(u8 *)&arg0->fAC;
    if (a != arg0->fAD) {
        func_800322A8((u8 *)arg0, a, t->f02);
        return;
    }
    func_80032488(arg0);
}

extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B774[arg2];
}

extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B780[arg2];
}

void func_80107EF8(u8 *rec, void *cur) {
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
        func_8002D320(arg0->f88, 0x10000F, func_8002D404((s8)arg1->fC, 0x33, 0x37, 5));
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
        func_8002D320(arg0->f88, 0x120011, func_8002D404((s8)arg1->fF, 0x33, 0x37, 5));
    }
    arg1->f10 = arg1->fF;
}

void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
void func_8010837C(u8 *rec, void *cur);

void func_80108040(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgTabRec *t;
    u8 *sc;
    u8 a;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    sc = D_800C4C48;
    arg0->fAD = *(u8 *)&arg0->fAC; /* fAC is s8 in StgRec; the original loads it unsigned */
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */;
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        arg0->f15E = 0x4210;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        t->f02 = 0;
        func_8010832C(arg0, (StgInitA *)t, 1);
        func_80108354(arg0, (StgInitB *)t, 0);
        arg0->f08 += 1;
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (D_800C4C51 == 3) {
            if (D_800C4C58 == 0x37) {
                func_8010832C(arg0, (StgInitA *)t, 3);
            } else if (D_800C4C58 == 0x41) {
                func_80108354(arg0, (StgInitB *)t, 2);
                arg0->f08 += 1;
            }
        }
        break;
    case 2:
        if (D_800C4C51 == 3 && D_800C4C58 == 0x73) {
            func_80108354(arg0, (StgInitB *)t, 0);
        } else if (sc[9] == 4) {
            if (*(u32 *)(sc + 0x10) == 1) { /* PS1-layout */
                arg0->fAC = 2;
                func_8010832C(arg0, (StgInitA *)t, 1);
                func_80108354(arg0, (StgInitB *)t, 1);
                arg0->f08 += 1;
            }
        }
        break;
    case 3:
        switch (D_800C4C58) {
        case 0x28:
        case 0xA:
            func_80108354(arg0, (StgInitB *)t, 3);
            break;
        case 0x4B:
        case 0x1E:
            func_80108354(arg0, (StgInitB *)t, 1);
            break;
        case 0x5A:
            func_8010832C(arg0, (StgInitA *)t, 3);
            break;
        }
        break;
    }
    func_8010837C((u8 *)arg0, t);
    a = *(u8 *)&arg0->fAC;
    if (a != arg0->fAD) {
        func_800322A8((u8 *)arg0, a, t->f02);
        return;
    }
    func_80032488(arg0);
}

extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B7F4[arg2];
}

extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B804[arg2];
}

void func_8010837C(u8 *rec, void *cur) {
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
        func_8002D320(arg0->f88, 0x10000F, func_8002D404((s8)arg1->fC, 0x33, 0x37, 5));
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
        func_8002D320(arg0->f88, 0x120011, func_8002D404((s8)arg1->fF, 0x33, 0x37, 5));
    }
    arg1->f10 = arg1->fF;
}

extern u32 D_8011B820[];

void func_801084C4(u8 *arg0, s32 arg1) {
    u32 word;

    arg0[4] = 0;
    word = D_8011B820[arg1];
    arg0[5] = 0;
    *(u32 *)(arg0 + 8) = word; /* PS1-layout */
}

extern u32 D_8011B83C[];

void func_801084E4(StgRec *r, s32 arg1) {
    u32 word;

    r->f06 = 0;
    word = D_8011B83C[arg1];
    r->f07 = 0;
    *(u32 *)&r->f0C = word; /* PS1-layout */
}

void func_80108504(u8 *arg0, u8 *arg1) {
    StgTxtCur *t = (StgTxtCur *)arg1;

    /* The text pointer is re-read at every use (a local copy changes the register use and the load order). */
    if (t->f5 == 0) {
        if (PS1_P(s8, t->f8)[t->f4] != 0x7E) {
            if (PS1_P(s8, t->f8)[t->f4] == 0x7F) {
                t->f4 = 0;
            }
            func_8002D320(((StgRec *)arg0)->f88, 0x10000F, func_8002D404(PS1_P(s8, t->f8)[t->f4], 0x33, 0x37, 5));
            t->f5 = PS1_P(s8, t->f8)[t->f4 + 1];
            t->f4 = t->f4 + 2;
        }
    } else {
        t->f5 = t->f5 - 1;
    }
    if (t->f7 == 0) {
        if (PS1_P(s8, t->fC)[t->f6] != 0x7E) {
            if (PS1_P(s8, t->fC)[t->f6] == 0x7F) {
                t->f6 = 0;
            }
            func_8002D320(((StgRec *)arg0)->f88, 0x120011, func_8002D404(PS1_P(s8, t->fC)[t->f6], 0x33, 0x37, 5));
            t->f7 = PS1_P(s8, t->fC)[t->f6 + 1];
            t->f6 = t->f6 + 2;
        }
    } else {
        t->f7 = t->f7 - 1;
    }
}

void func_80108504(u8 *arg0, u8 *arg1);

void func_80108668(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *t;
    u8 *sc;
    s32 v;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    t = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    sc = D_800C4C48; /* the scene base is formed before the first switch in the original; reading it at the use site changes the code */
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f0C = 0;
        arg0->f0D = 0;
        func_801084C4(t, 0);
        func_801084E4((StgRec *)t, 0);
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->f08 += 1;
        break;
    case 1:
    case 3:
        func_80032488(arg0);
        break;
    case 2:
        break;
    }
    /* the gotos into the shared case bodies are kept for matching: the structured condition chain changes nine lines */
    v = *(s32 *)(sc + 0x10); /* PS1-layout */
    if (v == 0xA) {
        goto set_first;
    }
    if (v == 0x55) {
        func_801084E4((StgRec *)t, 0);
        goto set_second;
    }
    if (v == 0x69) {
set_first:
        func_801084E4((StgRec *)t, 1);
    } else if (v == 0x96) {
        func_801084E4((StgRec *)t, 0);
    } else if (v == 0xA0 || v == 0xAA) {
set_second:
        func_801084C4(t, 1);
    }
    func_80108504((u8 *)arg0, t);
}

void func_80108864(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    switch (((StgRec *)h)->f08) {
    case 0:
        ((StgRec *)h)->f00 |= 2;
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)((u8 *)h + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->f44 = 0;
        ((StgRec *)h)->f46 = 0;
        ((StgRec *)h)->f48 = 0;
        ((StgRec *)h)->f0C = 0;
        ((StgRec *)h)->f0D = 0;
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08 += 1;
        break;
    case 1:
        break;
    case 2:
        func_80032488((StgRec *)h);
        break;
    }
}

void func_80108998(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 0x2;
        func_8002F9C4((u8 *)h, NULL);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        ((StgRec *)h)->f78 = 0;
        func_800322A8((u8 *)h, 0, 0);
        ((StgRec *)h)->f08 += 1;
    } else {
        func_80032488((StgRec *)h);
    }
}

typedef void StgFnArgs(StgRec *, void *, void *);
extern u32 D_8011B844[];
void func_801091EC(StgRec *, void *);

/* The per-frame step of an st17 stage object (queued-object table entry): the same step as the st0a and st1a ones with another
 * table (D_8011B844 by f08) and sub-record (the script cursor at f4E0). It saves the previous position, fixed-point position and
 * angle, copies fAC to fAD, calls the state handler, runs func_801091EC on the cursor, then func_800322A8 (animation change to
 * fAC; the cursor's halfword at +2 as the third argument) if fAC changed, else func_80032488 (the animation tick). h: the
 * object. The name stays: the object's role is not known. */
void func_80108A28(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 new_anim; /* byte-wide as fAC and fAD are: a wider local changes one line of the compare (formlint) */
    u8 *cursor;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->fAD = rec->fAC;
    cursor = rec->f4E0;
    PS1_FN(StgFnArgs, D_8011B844[rec->f08])(rec, D_800C4C48, cursor);
    func_801091EC(rec, cursor);
    new_anim = rec->fAC;
    if (new_anim != rec->fAD) {
        func_800322A8((u8 *)h, (s32)new_anim, (s32)((StgTabRec *)cursor)->f02);
    } else {
        func_80032488((StgRec *)h);
    }
}

void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);

void func_80108B28(StgRec *arg0, void *unused, void *arg2) {
    arg0->f00 |= 0x2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->fAC = 9;
    arg0->f78 = 0;
    arg0->fAD = 0xFF;
    *(u16 *)arg2 = 0;
    *(u16 *)((u8 *)arg2 + 2) = 0; /* PS1-layout */
    func_8010919C(arg0, (StgInitA *)arg2, 6);
    func_801091C4(arg0, (StgInitB *)arg2, 9);
    arg0->f09 = 0;
    arg0->f08 += 1;
}
