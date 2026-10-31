#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgmove.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "nearobj.h"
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
extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B954[];
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B978[];
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2);
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2);
void func_8010976C(u8 *, StgTabRec *);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx);
void func_80032488(void *rec);
extern u8 D_800C4C48[];

void func_80109334(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgTabRec *t;
    u8 *sc;
    s32 a;
    s32 v;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    sc = D_800C4C48;
    arg0->fAD = arg0->fAC;
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */;
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match */
        arg0->f15E = 0x4210;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        t->f02 = 0;
        func_8010971C(arg0, (StgInitA *)t, 5);
        func_80109744(arg0, (StgInitB *)t, 5);
        arg0->f08 += 1;
        break;
    case 1:
        if (arg0->fA4 == 0x1D) {
            func_8010971C(arg0, (StgInitA *)t, 6);
            arg0->fAD = 0xFF;
            t->f02 = 0x1D;
            arg0->f08 += 1;
        }
        break;
    case 2:
        arg0->fAD = 0xFF;
        v = *(s32 *)(sc + 0x10); /* PS1-layout */
        if (v == 0x32) {
            func_80109744(arg0, (StgInitB *)t, 0xA);
        } else if (v == 0x5A) {
            func_8010971C(arg0, (StgInitA *)t, 0);
            func_80109744(arg0, (StgInitB *)t, 6);
            arg0->f08 += 1;
        } else if (v == 0xA0) {
            arg0->f08 += 1;
        }
        break;
    case 3:
        switch (sc[9]) { /* PS1-layout: scene byte +9 */
        case 1:
            break;
        case 2:
            if (*(s32 *)(sc + 0x10) == 1) { /* PS1-layout */
                arg0->fAC = 2;
                t->f02 = 0;
                func_80109744(arg0, (StgInitB *)t, 0);
                arg0->f08 += 1;
            }
            break;
        }
        break;
    case 4:
        switch (*(s32 *)(sc + 0x10)) { /* PS1-layout */
        case 0xA:
            func_8010971C(arg0, (StgInitA *)t, 7);
            func_80109744(arg0, (StgInitB *)t, 7);
            break;
        case 0x3C:
            func_8010971C(arg0, (StgInitA *)t, 8);
            func_80109744(arg0, (StgInitB *)t, 8);
            break;
        case 0x82:
            func_8010971C(arg0, (StgInitA *)t, 2);
            func_80109744(arg0, (StgInitB *)t, 2);
            arg0->fAC = 3;
            t->f02 = 0;
            arg0->f08 += 1;
            break;
        }
        break;
    case 5:
        if (sc[9] == 2) { /* PS1-layout: scene byte +9 */
            v = *(s32 *)(sc + 0x10); /* PS1-layout */
            if (v == 0x96) {
                func_8010971C(arg0, (StgInitA *)t, 8);
                func_80109744(arg0, (StgInitB *)t, 8);
            } else if (v == 0xC8) {
                func_8010971C(arg0, (StgInitA *)t, 2);
                func_80109744(arg0, (StgInitB *)t, 2);
            }
        } else if (sc[9] == 3) {
            if (*(s32 *)(sc + 0x10) == 1) { /* PS1-layout */
                arg0->fAC = 4;
                t->f02 = 0;
                arg0->f08 += 1;
            }
        }
        break;
    case 6:
        v = *(s32 *)(sc + 0x10); /* PS1-layout */
        if (v == 1) {
            func_8010971C(arg0, (StgInitA *)t, 9);
            func_80109744(arg0, (StgInitB *)t, 9);
        } else if (v == 0x3C) {
            func_8010971C(arg0, (StgInitA *)t, 4);
            func_80109744(arg0, (StgInitB *)t, 4);
        }
        break;
    }
    func_8010976C((u8 *)arg0, t);
    a = (u8)arg0->fAC;
    if (a != arg0->fAD) {
        func_800322A8((u8 *)arg0, a, t->f02);
        return;
    }
    func_80032488(arg0);
}

extern u32 D_8011BA68[];
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011BA68[arg2];
}

extern u32 D_8011BA90[];
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011BA90[arg2];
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
s32 func_8002D404(u32, s32, s32, u32);
void func_8002D320(u32, u32, s32);
/* The same function as st17's func_801091EC (identical asm: tools/families.py).
 * The same function as st0a's func_8010FA88 (identical asm: tools/families.py). */
void func_8010976C(u8 *h, StgTabRec *cur) {
    StgRec *arg0 = (StgRec *)h;
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = arg1->fE;
    /* `arg1->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x2A, 0x40, 6));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    /* `arg1->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x2A, 0x40, 6));
    }
    arg1->f10 = arg1->fF;
}

extern s32 D_8011BACC[];

void func_801098B4(u8 *arg0, s32 arg1) {
    s32 v;

    *(u8 *)(arg0 + 0x4) = 0; /* PS1-layout */
    v = D_8011BACC[arg1]; /* PS1-layout */
    *(u8 *)(arg0 + 0x5) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x8) = v; /* PS1-layout */
}

extern s32 D_8011BAEC[];

void func_801098D4(u8 *arg0, s32 arg1) {
    s32 v;

    *(u8 *)(arg0 + 0x6) = 0; /* PS1-layout */
    v = D_8011BAEC[arg1]; /* PS1-layout */
    *(u8 *)(arg0 + 0x7) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0xC) = v; /* PS1-layout */
}

/* A two-line text cursor (PS1-layout): per line a byte index into the string at f08 / f0C, and a delay; 0x7E ends a line's text, 0x7F wraps it. */
typedef struct {
    u8 pad00[4];
    s8 f04;     /* 0x04, index into the text at f08 */
    s8 f05;     /* 0x05, delay, counts down */
    s8 f06;     /* 0x06, index into the text at f0C */
    s8 f07;     /* 0x07, delay */
    u32 f08;    /* 0x08, address of the first text */
    u32 f0C;    /* 0x0C, address of the second text */
} St17TextCur;
PS1_LAYOUT(St17TextCur, 0x10);

void func_801098F4(void *arg0, void *arg1) {
    St17TextCur *c = (St17TextCur *)arg1;
    s8 ch;

    if (c->f05 == 0) {
        ch = *(s8 *)(PS1_P(u8, c->f08) + c->f04);
        if (ch != 0x7E) {
            if (ch == 0x7F) {
                c->f04 = 0;
            }
            func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404(*(s8 *)(PS1_P(u8, c->f08) + c->f04), 0x2A, 0x40, 6));
            c->f05 = PS1_P(u8, c->f08)[c->f04 + 1];
            c->f04 = (u8) c->f04 + 2;
        }
    } else {
        c->f05 = c->f05 - 1;
    }
    if (c->f07 == 0) {
        ch = *(s8 *)(PS1_P(u8, c->f0C) + c->f06);
        if (ch != 0x7E) {
            if (ch == 0x7F) {
                c->f06 = 0;
            }
            func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404(*(s8 *)(PS1_P(u8, c->f0C) + c->f06), 0x2A, 0x40, 6));
            c->f07 = PS1_P(u8, c->f0C)[c->f06 + 1];
            c->f06 = (u8) c->f06 + 2;
        }
    } else {
        c->f07 = c->f07 - 1;
    }
}

extern s32 D_800C4C58;
extern u8 D_800C4C51;

/* A step of a stage-17 object, run when the scene byte D_800C4C51 is 2: the three position blocks are saved (pos2, fix2, rot2). When the scene word D_800C4C58 is 1 the object is
 * (re)started (flag bit 2, func_8002F9C4, size words 0x02000200/0x200/0x4210, motion cleared, both text cursors of the sub-record at +0x4E0 reset, animation 5); for 0x16..0x3D and
 * from 0x1AF up it is handed to func_80032488. Then the scene word picks the text cursor setting (func_801098B4: the first text, func_801098D4: the second; the argument
 * selects the string) and func_801098F4 steps the cursors. */
void func_80109A58(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *cur = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    u8 *scene; /* the scene record's address is loaded into a register before the tests, as in the original */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    scene = D_800C4C48;
    if (D_800C4C51 == 2) {
        if (D_800C4C58 == 1) {
            arg0->f00 |= 2;
            func_8002F9C4((u8 *)arg0, NULL);
            arg0->f158 = 0x02000200;
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: word over f15C and f15E */
            arg0->f15E = 0x4210;
            arg0->f78 = 0;
            arg0->f44 = 0;
            arg0->f46 = 0;
            arg0->f48 = 0;
            arg0->f0C = 0;
            arg0->f0D = 0;
            func_801098B4(cur, 0);
            func_801098D4(cur, 0);
            func_800322A8((u8 *)arg0, 5, 0);
        } else if ((u32)(D_800C4C58 - 0x16) < 0x28 || D_800C4C58 >= 0x1AF) {
            func_80032488(arg0);
        }
        switch (*(s32 *)(scene + 0x10)) { /* PS1-layout: the word at +0x10 of the scene record is D_800C4C58 */
        case 0x14:
        case 0x69:
        case 0xB4:
        case 0x12C:
        case 0x1AE:
            func_801098D4(cur, 1);
            break;
        case 0x10E:
        case 0x4B:
        case 0x1F4:
            func_801098B4(cur, 1);
            /* falls through */
        case 0xA5:
        case 0x17C:
            func_801098D4(cur, 0);
            break;
        case 0x19A:
            func_801098B4(cur, 1);
            break;
        }
        func_801098F4(arg0, cur);
    }
}

void func_8010A3A8(void *arg0, void *arg1);
extern u32 D_8011BAF4[];

void func_80109CA4(ObjHdr *h) {
    StgTabRec *tab = (StgTabRec *)((StgRec *)h)->f4E0; /* PS1-layout */
    StgRec *arg0 = (StgRec *)h;

    PS1_FN(StgFn, D_8011BAF4[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
    }
    func_8010A3A8(arg0, tab);
}

typedef struct {
    s16 f00;
    s16 f02;
    s16 f04;
    s16 f06;
    s16 f08;
    s16 f0A;
    s32 f0C;
    s32 f10;
} St19Ent;
PS1_LAYOUT(St19Ent, 0x14);
void func_8010A364(u8 *arg0, St19Ent *arg1, s32 arg2);
extern u8 D_800C4C50;

void func_80109D18(StgRec *arg0) {
    St19Ent *temp_s1 = (St19Ent *)((u8 *)arg0 + 0x4E0); /* PS1-layout */

    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: word over f15C and f15E */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    switch (D_800C4C50) {
    case 2:
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f09 = 1;
        break;
    case 4:
        arg0->pos.z = 0xFA;
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->f09 = 3;
        break;
    case 8:
        arg0->pos.z = 0xF0;
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->f09 = 4;
        break;
    case 11:
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->f09 = 5;
        arg0->f0D = (u8) arg0->f0D + 1;
        break;
    }
    func_8010A364((u8 *)arg0, temp_s1, 0);
    arg0->state = 0;
    arg0->f0D = (u8) arg0->f0D + 1;
}


void func_80109E5C(StgRec *arg0) {
    St19Ent *temp_s1;

    temp_s1 = (St19Ent *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    if (arg0->state == 0) {
        arg0->f0D = 0;
        arg0->state += 1;
        func_8010A364((u8 *)arg0, temp_s1, 0);
    }
    switch (D_800C4C58) {
    case 0x14:
        arg0->f0D = (u8) arg0->f0D + 1;
        return;
    case 0x23:
        func_8010A364((u8 *)arg0, temp_s1, 1);
        return;
    case 0x122:
        func_8010A364((u8 *)arg0, temp_s1, 2);
        return;
    }
}


void func_80109F28(StgRec *arg0) {
    St19Ent *temp_s1;

    temp_s1 = (St19Ent *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        func_8010A364((u8 *)arg0, temp_s1, 3);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0x19:
        func_8010A364((u8 *)arg0, temp_s1, 4);
        return;
    case 0x55:
        func_8010A364((u8 *)arg0, temp_s1, 5);
        return;
    }
}

void func_80109FD4(StgRec *arg0) {
    St19Ent *temp_s1 = (St19Ent *)((u8 *)arg0 + 0x4E0); /* PS1-layout */

    if (arg0->state == 0) {
        func_8010A364((u8 *)arg0, temp_s1, 6);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x37) {
        func_8010A364((u8 *)arg0, temp_s1, 7);
    }
}

void func_8010A04C(StgRec *arg0) {
    St19Ent *temp_s1 = (St19Ent *)((u8 *)arg0 + 0x4E0); /* PS1-layout */

    switch (D_800C4C58) {
    case 0x2D:
    case 0x1:
        func_8010A364((u8 *)arg0, temp_s1, 8);
        return;
    case 0x5:
        func_8010A364((u8 *)arg0, temp_s1, 9);
        arg0->f0D = 0;
        return;
    case 0x50:
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->f0D = 0;
        return;
    case 0x78:
        func_800322A8((u8 *)arg0, 6, 0);
        func_8010A364((u8 *)arg0, temp_s1, 8);
        arg0->f0D = 0;
        return;
    case 0xB4:
        func_8010A364((u8 *)arg0, temp_s1, 9);
        arg0->f0D = (u8) arg0->f0D + 1;
        return;
    }
}

void func_8010A168(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010A364((u8 *)arg0, (St19Ent *)((u8 *)arg0 + 0x4E0), 0xA); /* PS1-layout */
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_8010A1B4(StgRec *arg0) {
    St19Ent *temp_s1 = (St19Ent *)((u8 *)arg0 + 0x4E0); /* PS1-layout */

    switch (D_800C4C58) {
    case 0x1E0:
    case 0xA5:
    case 0x32:
        func_8010A364((u8 *)arg0, temp_s1, 0xC);
        break;
    case 0x5A:
        func_8010A364((u8 *)arg0, temp_s1, 0xD);
        break;
    case 0xB9:
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->f0D = 0;
        break;
    /* 0xC8 and 0x104 (and 0x5A and 0x168 below) keep separate, identical bodies: grouping either pair as one case changes 20 listing lines (22 for the other) and the size. */
    case 0xC8:
        func_8010A364((u8 *)arg0, temp_s1, 0xE);
        break;
    case 0x104:
        func_8010A364((u8 *)arg0, temp_s1, 0xE);
        break;
    case 0xEB:
    case 0x136:
        func_8010A364((u8 *)arg0, temp_s1, 0xF);
        break;
    case 0x140:
        func_800322A8((u8 *)arg0, 8, 0);
        func_8010A364((u8 *)arg0, temp_s1, 0xA);
        arg0->f0D = 0;
        break;
    case 0x168:
        func_8010A364((u8 *)arg0, temp_s1, 0xD);
        break;
    case 0x1AE:
    case 0x1:
        func_8010A364((u8 *)arg0, temp_s1, 0xB);
        break;
    }
}

extern s32 D_8011BC88[];
void func_8010A364(u8 *arg0, St19Ent *arg1, s32 arg2) {
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f0C = D_8011BC88[arg2];
    arg1->f10 = D_8011BC88[arg2];
}

void func_8010A3A8(void *arg0, void *arg1) {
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
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s16)val, 0x2A, 0x40, 6));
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
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = (s16)t->f06;
}

extern u32 D_8011BCD4[];

/* Runs the state handler of a stage record: calls the function that the table D_8011BCD4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010A4F4(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011BCD4[obj->f08])(obj);
}

void func_8005D4D4(void);
extern u32 D_8009884C;
/* A table of eight 8-byte entries at 0x80122AC8 (64 bytes) whose two words the data split cuts into D_80122AC8 and D_80122ACC (the original clears both
 * words of each entry through its own symbol): the loop below stays inside the 64 bytes. */
extern u8 D_80122AC8[0x40];
extern u8 D_80122ACC[0x3C];

/* The sub-record at 0x4E0 as func_8010A530 fills it (PS1-layout: offsets in the comments): three halfwords, then a position pair and its copy. */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    StgPos pos;     /* 0x08 */
    StgPos pos2;    /* 0x10 */
} StgSpawnCur;
PS1_LAYOUT(StgSpawnCur, 0x18);

void func_8010A530(StgRec *arg0) {
    StgSpawnCur *c;
    u32 i;
    s16 h;

    *(u16 *)&arg0->f158 = 0x200; /* PS1-layout: halfword at the low half of the word */
    *(u16 *)((u8 *)arg0 + 0x15A) = 0x200; /* PS1-layout */
    arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f56 = 0x400;
    arg0->f58 = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    c = (StgSpawnCur *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    func_8005D4D4();
    arg0->f0C = 0;
    arg0->f78 = 0;
    h = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[8] << 4; /* PS1-layout: entry of the table, byte +8 */
    arg0->fB2 = 0;
    arg0->f74 = 1;
    c->pos.x = 0;
    c->pos.y = 0;
    c->pos.z = 0;
    arg0->fB0 = h;
    arg0->f6E = h;
    c->pos2 = c->pos;
    c->f00 = (u16)arg0->f56 + 0x400;
    arg0->pos.x = (u16)c->pos.x;
    arg0->pos.z = (u16)c->pos.z - 0xE00;
    arg0->pos.y = (u16)c->pos.y - 0x800;
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    for (i = 0; i < 0x40; i += 8) {
        *(u32 *)(D_80122AC8 + i) = 0;
        *(u32 *)(D_80122ACC + i) = 0;
    }
    c->f02 = 0x80;
    c->f04 = 0x3C;
    c->f06 = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_8010A7E4(StgRec *);
void func_8010A884(StgRec *);
extern u32 D_8011BCE0[];

void func_8010A6D0(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->fAD = arg0->fAC;
    func_8010A7E4(arg0);
    PS1_FN(StgFn, D_8011BCE0[arg0->f09])(arg0);
    if ((u8)arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if ((arg0->f08 != 2) && (arg0->f09 != 3)) {
        func_8010A884(arg0);
    }
}
void func_8010B68C(StgRec *);

void func_8001A008(u16 arg0, s32 arg1, s32 arg2);

#ifdef NON_MATCHING
/* FUNCTIONAL: 2 lines off (docs/hard-m7-stageasm9.md): the target loads the 0xFFFFFF mask into a0 after the entry test, this form fills the delay slot with the loop counter; the only form that moves it is a constant parked in a local (a device). */
/* Looks for the first of the eight 8-byte entries of D_80122AC8 whose low 24 bits are nonzero; that hit is taken off f6E, the hit
 * sound (0xA0) is requested and f15E set to 0x7FFF; an f6E of 0 or less then calls func_8010B68C. Nothing is done while f09 is 3. */
void func_8010A7E4(StgRec *obj) {
    s32 i;
    u32 hit;

    if (obj->f09 != 3) {
        i = 0;
        do {
            hit = *(u32 *)(D_80122AC8 + i) & 0x00FFFFFF; /* PS1-layout: the entry's word, 8-byte stride */
            if (hit != 0) {
                goto found;
            }
            i += 8;
        } while (i < 0x40);
        return;
    found:
        obj->f6E -= hit;
        func_8001A008(0xA0, 0, 0);
        obj->f15E = 0x7FFF;
        if (obj->f6E <= 0) {
            func_8010B68C(obj);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010A7E4);
#endif

extern u8 D_80122A88[0x40];
extern s8 D_8011BCF0[];
extern s16 D_8011BCF8[];

#ifdef NON_MATCHING
/* Fills the eight 8-byte entries of D_80122AC8: each copies one of the object's vectors (selected by
 * D_8011BCF0) to D_80122A88 and registers it as a near object (func_800341BC) with the angle D_8011BCF8. */
void func_8010A884(StgRec *obj) {
    u32 i;
    u8 *slot;
    u32 off;
    u8 *entry;
    u8 *slot0;
    u8 *entry0;

    entry0 = D_80122AC8;
    entry = entry0;
    slot0 = D_80122A88;
    slot = slot0;
    off = 0;
    for (i = 0; i < 8; i++) {
        *(u32 *)(D_80122AC8 + off) = 0;
        *(SVECTOR *)slot = *(SVECTOR *)((u8 *)obj + 0x180 + D_8011BCF0[i] * 8); /* PS1-layout */
        if (i == 0) {
            func_800341BC(slot0, D_8011BCF8[0], 0, 0x8000, ((u8 *)obj)[1], entry0, 0x04080000, 0, 0); /* PS1-layout */
        } else {
            /* PS1-layout: the s16 table read at byte 2 * i (off is 8 * i); this index form is the closest to the asm */
            func_800341BC(slot, *(s16 *)((u8 *)D_8011BCF8 + (off >> 2)), 0, 0x8000, ((u8 *)obj)[1], entry, 0x04080000, 0, 0x80);
        }
        slot += 8;
        entry += 8;
        off += 8;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010A884);
#endif
void func_8010B58C(StgRec *arg0);
void func_8010B5DC(StgRec *arg0);
void func_8010BE04(StgRec *arg0);

void func_8010A9CC(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0; /* PS1-layout */
    s16 temp_a0;
    u16 temp_v0;

    temp_v0 = (arg0->f56 - 0xC) & 0xFFF;
    temp_a0 = (temp_v0 - 0x400) & 0xFFF;
    arg0->f56 = temp_v0;
    t->f00 = temp_a0;
    arg0->pos.x = (s16) ((u32) (rsin((s32) temp_a0) * 7) >> 3);
    arg0->pos.y = t->f0A - 0x800;
    arg0->pos.z = (s16) ((u32) (rcos((s32) t->f00) * 7) >> 3);
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    if (t->f04 == 0) {
        if (t->f06 == 2) {
            t->f04 = 0xC8;
            t->f06 = 0;
        } else {
            t->f04 = 0xF;
            t->f06 = (u16) t->f06 + 1;
        }
        func_8010BE04(arg0);
        func_8001A008(0x1A3, 0, 0);
    } else {
        t->f04 = t->f04 - 1;
    }
    if (t->f02 == 0) {
        if (!(rand() & 0x3F)) {
            if (rand() & 1) {
                func_8010B5DC(arg0);
                return;
            }
            func_8010B58C(arg0);
        }
    } else {
        t->f02 = t->f02 - 1;
    }
}

extern u32 D_8011BD08[];

/* Runs the state handler of a stage record: calls the function that the table D_8011BD08 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010AB3C(StgRec *obj) {
    PS1_FN(StgFn, D_8011BD08[obj->state])(obj);
}

/* The sub-record at 0x4E0 as func_8010AC6C / func_8010AF08 walk it (PS1-layout: offsets in the comments): a countdown at 0x02, a word-sized field at 0x04, a position pair at 0x1A and the yaw at 0x22. */
typedef struct {
    u8 pad0[0x2];
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    u8 pad6[0x14];
    StgPos pos;     /* 0x1A */
    s16 f22;        /* 0x22 */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x24);

void func_8002FEA4(u8 *, s32, s32, s32);

void func_8010AB78(StgRec *arg0) {
    StgCursor *c = (StgCursor *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    StgPos32 sp18;

    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    if (c->f02 == 0) {
        arg0->fAC = 1;
        c->pos = arg0->pos;
        c->f22 = (arg0->f56 - 0x400) & 0xFFF;
        sp18.x = (u32)(s32)c->pos.x << 0x10;
        sp18.y = (u32)(s32)c->pos.y << 0x10;
        sp18.z = (u32)(s32)c->pos.z << 0x10;
        PS1_RESIDUE(sp18.w);
        func_8002FFC4((s16 *)&c->pos, (s32 *)&sp18, c->f22, 0x7000, 0, 0);
        c->f02 = 0x40;
        c->f04 = 0;
        c->f22 = (c->f22 + 0x800) & 0xFFF;
        arg0->state++; /* state = state + 1 loads the byte after the halfword and differs by 8 lines */
        return;
    }
    c->f02 = c->f02 - 1;
}

void func_8010AC6C(StgRec *arg0) {
    StgCursor *c = (StgCursor *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    StgPos sp18;
    StgPos32 sp20;

    if ((u8)arg0->fAC == 1 && arg0->fA7 != 0) {
        arg0->fAC = 3;
    }
    if (c->f02 == 0x14) {
        arg0->fAC = 2;
    }
    if ((u8)arg0->fAC == 2 && arg0->fA7 != 0) {
        arg0->fAC = 0;
    }
    if (c->f02 == 0) {
        arg0->fAC = 0;
        func_8001A008(0x1A4, 0, 0);
        c->f02 = 0x58;
        c->f04 = 0;
        arg0->state = arg0->state + 1;
        return;
    }
    sp18 = c->pos;
    sp20.x = (u32)(s32)sp18.x << 0x10;
    sp20.y = (u32)(s32)sp18.y << 0x10;
    sp20.z = (u32)(s32)sp18.z << 0x10;
    PS1_RESIDUE(sp20.w);
    func_8002FFC4((s16 *)&sp18, (s32 *)&sp20, c->f22, 0x7000, 0, 0);
    c->f22 = (c->f22 - 0x20) & 0xFFF;
    ((StgMove *)arg0)->pos = sp18;
    ((StgMove *)arg0)->fix = sp20;
    arg0->f56 = (arg0->f56 - 0x20) & 0xFFF;
    c->f02 = c->f02 - 1;
}

void func_8010B968(StgRec *arg0);

void func_8010AE0C(StgRec *arg0) {
    StgCursor *c = (StgCursor *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    StgPos32 sp18;

    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    if (c->f02 == 0) {
        arg0->fAC = 1;
        c->pos = arg0->pos;
        c->f22 = (arg0->f56 - 0x400) & 0xFFF;
        sp18.x = (u32)(s32)c->pos.x << 0x10;
        sp18.y = (u32)(s32)c->pos.y << 0x10;
        sp18.z = (u32)(s32)c->pos.z << 0x10;
        PS1_RESIDUE(sp18.w);
        func_8002FFC4((s16 *)&c->pos, (s32 *)&sp18, c->f22, 0x7000, 0, 0);
        c->f02 = 0x40;
        c->f22 = (c->f22 + 0x800) & 0xFFF;
        arg0->state++; /* state = state + 1 changes the load order of the byte and the halfword (8 lines in the twin func_8010AB78) */
        return;
    }
    func_8010B968(arg0);
    c->f02 = c->f02 - 1;
}

void func_8010AF08(StgRec *arg0) {
    StgCursor *c = (StgCursor *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    StgPos sp18;
    StgPos32 sp20;

    if ((u8)arg0->fAC == 1 && arg0->fA7 != 0) {
        arg0->fAC = 3;
    }
    if (c->f02 == 0x14) {
        arg0->fAC = 2;
    }
    if ((u8)arg0->fAC == 2 && arg0->fA7 != 0) {
        arg0->fAC = 0;
    }
    if (c->f02 == 0) {
        arg0->fAC = 0;
        c->f02 = 0x18;
        arg0->state = arg0->state + 1;
        return;
    }
    sp18 = c->pos;
    sp20.x = (u32)(s32)sp18.x << 0x10;
    sp20.y = (u32)(s32)sp18.y << 0x10;
    sp20.z = (u32)(s32)sp18.z << 0x10;
    PS1_RESIDUE(sp20.w);
    func_8002FFC4((s16 *)&sp18, (s32 *)&sp20, c->f22, 0x7000, 0, 0);
    c->f22 = (c->f22 - 0x20) & 0xFFF;
    ((StgMove *)arg0)->pos = sp18;
    ((StgMove *)arg0)->fix = sp20;
    arg0->f56 = (arg0->f56 - 0x20) & 0xFFF;
    c->f02 = c->f02 - 1;
}

void func_8010B520(StgRec *arg0);

void func_8010B094(StgRec *arg0) {
    s16 temp_v0;

    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    temp_v0 = *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */;
    if (temp_v0 == 0) {
        func_8010B520(arg0);
        return;
    }
    *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ = (s16) (temp_v0 - 1);
}

extern u32 D_8011BD1C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011BD1C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010B0F4(StgRec *obj) {
    PS1_FN(StgFn, D_8011BD1C[obj->state])(obj);
}

void func_8010B130(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    if (arg0->fA7 != 0) {
        arg0->fAC = 4;
        *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ = 0x22;
        arg0->state += 1;
    }
}

void func_8010B190(StgRec *arg0) {
    s16 *cnt = (s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */;

    if (*cnt == 0) {
        arg0->fAC = 7;
        arg0->state = (u8) (arg0->state + 1);
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    if (*cnt >= 3) {
        arg0->f56 = (s16) ((arg0->f56 - 0x20) & 0xFFF);
    }
    *cnt = (s16) (*cnt - 1);
}

void func_8010B224(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        arg0->f44 = 0x400;
        arg0->f46 = 0x900;
        arg0->f48 = 0;
        *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ = 0x20;
        func_8001A008(0x1A7, 0, 0);
        arg0->state += 1;
    }
}

void func_8010B290(StgRec *arg0) {
    if (*(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ == 0) {
        *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ = 0x5A;
        *(s16 *)((u8 *)arg0 + 0x4E4) /* PS1-layout */ = 0;
        arg0->state += 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ -= 1;
}

extern s8 D_8011BD38[];
void func_8010BC00(StgRec *arg0);

void func_8010B300(StgRec *arg0) {
    s16 temp_v0;
    u16 temp_v0_2;

    temp_v0 = *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */;
    if (temp_v0 == 0) {
        arg0->f44 = 0x500;
        arg0->f46 = 0x180;
        *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ = 0x40;
        func_8001A008(0x1A8, 0, 0);
        arg0->state += 1;
        return;
    }
    temp_v0_2 = arg0->pos.y + D_8011BD38[temp_v0 & 0xF];
    arg0->pos.y = temp_v0_2;
    arg0->f20 = (u32) temp_v0_2 << 0x10;
    func_8010BC00(arg0);
    *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ -= 1;
}

void func_8010B3B4(StgRec *arg0) {
    if (*(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ == 0) {
        arg0->fAC = 8;
        arg0->state += 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    *(s16 *)((u8 *)arg0 + 0x4E2) /* PS1-layout */ -= 1;
}

void func_8010B420(StgRec *arg0) {
    *(u16 *)((u8 *)arg0 + 0x56) = (u16)((*(u16 *)((u8 *)arg0 + 0x56) - 0x20) & 0xFFF); /* PS1-layout */
    if (*(s8 *)((u8 *)arg0 + 0xA7) != 0) { /* PS1-layout */
        func_8010B520(arg0);
    }
}

void func_8001D854(u8 arg0);
void func_8005D4E8(void);
extern u8 D_80098788;

void func_8010B458(StgRec *arg0) {
    s16 temp_v0;
    StgTabRec *temp_s1;

    func_8010B7A4((u8 *)arg0);
    temp_s1 = (StgTabRec *)arg0->f4E0; /* PS1-layout */
    if ((arg0->state == 0) && (D_80098788 == 0)) {
        func_8001D854(0x10);
        func_8005D4E8();
        arg0->state = (u8) (arg0->state + 1);
    }
    temp_v0 = temp_s1->f02;
    if (temp_v0 == 0) {
        if ((arg0->state != 0) && (D_80098788 == 0)) {
            arg0->f0C = 1;
            arg0->f08 = 2;
            arg0->f09 = 0;
            arg0->state = 0;
        }
    } else {
        temp_s1->f02 = temp_v0 - 1;
    }
}

void func_8010B520(StgRec *arg0) {
    arg0->pos = *(StgPos *)((u8 *)arg0 + 0x4F0); /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4E2) = 0x80; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4E4) = 0x1E; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4E6) = 0; /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    /* the heading copy is written before the fixed-point positions: placed after them, its load is scheduled later and 4 lines differ */
    arg0->f56 = *(u16 *)((u8 *)arg0 + 0x4F8); /* PS1-layout */
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
PS1_LAYOUT(Bytes8, 8);

void func_8010B58C(StgRec *arg0) {
    *(Bytes8 *)((u8 *)arg0 + 0x4F0) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4E2) = 0x40; /* PS1-layout */
    arg0->f44 = 0x600;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f09 = 1;
    arg0->state = 0;
    *(u16 *)((u8 *)arg0 + 0x4F8) = arg0->f56; /* PS1-layout */
}

void func_8010B5DC(StgRec *arg0) {
    s16 temp_a0;
    s16 temp_v0;

    temp_v0 = (arg0->f56 + 0x800) & 0xFFF;
    temp_a0 = (temp_v0 - 0x400) & 0xFFF;
    *(s16 *)((u8 *)arg0 + 0x4F8) = temp_v0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x4E0) = temp_a0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x4F0) = (s16) ((u32) (rsin((s32) temp_a0) * 7) >> 3); /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x4F2) = (s16) (*(s16 *)((u8 *)arg0 + 0x4EA) - 0x800); /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x4F4) = (s16) ((u32) (rcos((s32) *(s16 *)((u8 *)arg0 + 0x4E0)) * 7) >> 3); /* PS1-layout */
    arg0->fAC = 5;
    func_8001A008(0x1A6, 0, 0);
    arg0->f46 = -0x600;
    arg0->f44 = 0;
    arg0->f48 = 0;
    arg0->f09 = 2;
    arg0->state = 0;
}
void func_8001B2F0(s16 arg0);
u8 *func_80105530(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

extern u8 D_8011BCC8[8];
extern u8 D_8011BCC9[7]; /* the second byte of each pair of D_8011BCC8 (the same table, read at its element 1 on: the asm names it) */

/* PS1-layout: StgCursor followed by the four effect pointers func_8010B7A4 reads at 0x24..0x30. */
typedef struct {
    u8 pad0[0x2];
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    u8 pad6[0x14];
    StgPos pos;     /* 0x1A */
    s16 f22;        /* 0x22 */
    u32 fx[4];      /* 0x24 */
} StgCursorFx;
PS1_LAYOUT(StgCursorFx, 0x34);

/* PS1-layout: the position-index tables select vectors through index 14. */
typedef struct {
    u8 pad0[0x180];
    SVECTOR points[15];
} StgEffectPoints;
PS1_LAYOUT(StgEffectPoints, 0x1F8);

/* Start of the cursor effect group (called by func_8010A7E4 when the life runs out): resets the cursor block at +0x4E0, silences voices
 * 0x11 and 0x13, then makes four records (func_80105530) at the effect points named by D_8011BCC8[2i], lowered by D_8011BCC9[2i], and keeps
 * their addresses at +0x504. Leaves f09 = 3 and state = 0. */
#ifdef NON_MATCHING
void func_8010B68C(StgRec *obj) {
    u16 point[4]; /* working copy of an effect point */
    u32 i;
    s32 j;
    StgCursorFx *cursor;

    func_800322A8((u8 *)obj, 9, 0);
    *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ = 0x96;
    obj->f44 = 0x280;
    *(s16 *)((u8 *)obj + 0x4E4) /* PS1-layout */ = 0;
    obj->f46 = 1;
    func_8001B2F0(0x11);
    func_8001B2F0(0x13);
    cursor = (StgCursorFx *)((u8 *)obj + 0x4E0); /* PS1-layout */
    for (i = 0, j = 0; i < 4; i++, j += 2) {
        *(SVECTOR *)point = ((StgEffectPoints *)obj)->points[D_8011BCC8[j]]; /* PS1-layout */
        point[1] -= D_8011BCC9[j];
        cursor->fx[i] = PS1_A(func_80105530(point, 0x80, 1, 0x10, -8, 0));
    }
    obj->f09 = 3;
    obj->state = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010B68C);
#endif
extern u8 D_8011BD48[8];
extern u8 D_8011BD50[16];
u8 *func_80031618(void);


/* Per-frame step of a cursor effect group: calls func_8002FEA4 with f44/f46/f48; when the countdown f04 of the block at +0x4E0 is 0 it is
 * reloaded from D_8011BD48[rand & 7] and up to three records are made with func_80031618 (kind 5, f3 = 2, f0D = 2) with a position taken
 * from the point table by D_8011BD50[rand & 0xF], otherwise f04 is decremented. Then sets the position (f1C/f1E/f20) of the four records
 * whose addresses are held at +0x504.. from the point table entry D_8011BCC8[2i], with y lowered by D_8011BCC9[2i]. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an increment and decrement that cancel (devicelint D2); the plain form scores 225 and the farm permuter's best is 80, not a match; kept as the PC body. The assembly-based functest covers countdown, allocations and cursor updates. */
void func_8010B7A4(u8 *a0) {
    StgRec *rec = (StgRec *)a0;
    StgCursorFx *c = (StgCursorFx *)((u8 *)rec + 0x4E0); /* PS1-layout */
    StgPos pos;
    u8 *slot;
    u32 i;
    u32 j;

    func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
    if (c->f04 == 0) {
        /* the table byte is sign-extended into the halfword: without the (s8) it is zero-extended, which shrinks the function from 452 to 444 bytes */
        c->f04 = (s8)D_8011BD48[rand() & 7];
        for (i = 0; i < 3; i++) {
            u32 idx = D_8011BD50[rand() & 0xF];
            StgFx *fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f38 = *(StgPos *)&((StgEffectPoints *)rec)->points[idx];
                fx->f0D = 2;
            }
        }
    } else {
        c->f04 = c->f04 - 1;
    }
    i = 0;
    slot = (u8 *)c;
    j = 0;
    do {
        pos = *(StgPos *)&((StgEffectPoints *)rec)->points[D_8011BCC8[j]];
        pos.y = pos.y - D_8011BCC9[j];
        i++;
        PS1_P(StgFx, *(u32 *)(slot + 0x24))->f1C = pos.x; /* PS1-layout */
        j += 2;
        PS1_P(StgFx, *(u32 *)(slot + 0x24))->f1E = pos.y; /* PS1-layout */
        PS1_P(StgFx, *(u32 *)(slot + 0x24))->f20 = pos.z; /* PS1-layout */
        /* the cursor steps up and down by one before its step of four: without the pair the compiler folds the 0x24 into the cursor's start value and the pointer loads lose their offset */
        slot++;
        slot--;
        slot += 4;
    } while (i < 4);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010B7A4);
#endif

void func_8010BA40(StgRec *arg0, s32 arg1, s32 arg2);

void func_8010B968(StgRec *arg0) {
    s32 var_s1;
    u32 hp;
    s16 cnt;

    if ((u32)arg0->f80 <= 0xF42400U) {
        cnt = *(s16 *)((u8 *)arg0 + 0x4E4); /* PS1-layout */
        if (cnt == 0) {
            *(s16 *)((u8 *)arg0 + 0x4E4) = 2; /* PS1-layout */
            /* store first, then a fresh unsigned read of the word: kept for the match (no fold with the compare above) */
            hp = (u32)arg0->f80;
            var_s1 = hp <= 0x53EC60U;
            if (hp <= 0x557300U) {
                var_s1 = 2;
            }
            if (hp <= 0x225510U) {
                var_s1 = 3;
            }
            func_8010BA40(arg0, 0, var_s1);
            func_8010BA40(arg0, 1, var_s1);
            func_8001A008(0x1A5, 0, 0);
            return;
        }
        *(s16 *)((u8 *)arg0 + 0x4E4) = (s16)(cnt - 1); /* PS1-layout */
    }
}

u8 *func_80031518(void);
extern u8 D_8011BD60[4];
extern s16 D_8011BD64[4];
/* The two (x, z) halfword pairs at 0x8011BD6C (8 bytes) that the data split cuts into D_8011BD6C and D_8011BD6E (the z of pair v is read through the second symbol): v is 0 or 1. */
extern s16 D_8011BD6C[4];
extern s16 D_8011BD6E[3];

void func_8010BA40(StgRec *arg0, s32 arg1, s32 arg2) {
    StgPos32 sp18;
    StgPos sp28;
    StgRec *o;

    /* the call is written in each arm: a shared angle local compiles to a shorter sequence */
    if (arg1 == 0) {
        Offset_rotate_y((s32 *)&sp18, (arg0->f56 - D_8011BD64[arg2]) & 0xFFF, 0x400, 0, 0);
    } else {
        Offset_rotate_y((s32 *)&sp18, (arg0->f56 + D_8011BD64[arg2]) & 0xFFF, 0x400, 0, 0);
    }
    func_80030150((s32 *)&sp18, (s16 *)&sp28);
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 4;
        o->pos.x = arg0->f180[D_8011BD60[arg1]].vx;
        o->pos.y = arg0->f180[D_8011BD60[arg1]].vy - 8;
        o->pos.z = arg0->f180[D_8011BD60[arg1]].vz;
        o->f1C = (u32)(s32)o->pos.x << 0x10;
        o->f20 = (u32)(s32)o->pos.y << 0x10;
        o->f24 = (u32)(s32)o->pos.z << 0x10;
        func_8002FFC4((s16 *)&o->pos, (s32 *)((u8 *)o + 0x1C) /* PS1-layout */, arg0->f56, D_8011BD6C[arg1 * 2], 0, D_8011BD6E[arg1 * 2]);
        o->f44 = (u32)(s32)sp28.x << 8;
        o->f46 = 0x3000;
        o->f48 = (u32)(s32)sp28.z << 8;
        o->f4C = 0;
        o->f4E = 0;
        o->f50 = 0;
    }
}

void func_8010BC84(StgRec *r, s32 v);

void func_8010BC00(StgRec *arg0) {
    StgTabRec *tab = (StgTabRec *)arg0->f4E0; /* PS1-layout */

    if (tab->f04 == 0) {
        tab->f04 = 2;
        func_8010BC84(arg0, tab->f06);
        func_8010BC84(arg0, tab->f06 + 4);
        tab->f06 = (((u16)tab->f06) + 1) & 3;
        func_8001A008(0x1A9, 0, 0);
        return;
    }
    tab->f04 -= 1;
}

/* One table of eight (x, y) halfword pairs at 0x8011BD74 (32 bytes) that the data split cuts into D_8011BD74 (the first halfword) and D_8011BD76
 * (the other 15; the original addresses the y of pair v through the second symbol): v is 0..7, so both reads stay inside the table. */
extern s16 D_8011BD74[16];
extern s16 D_8011BD76[15];
extern u16 D_8011BD94[4];
extern s16 D_8011BD9C[8];
extern u16 D_8011BDAC[8];

void func_8010BC84(StgRec *r, s32 v) {
    s32 sp18[4];
    u16 sp28[4]; /* the fourth halfword is the pad of the 8-byte position pair; it fills the frame */
    StgRec *o;

    Offset_rotate_y(sp18, (r->f56 + D_8011BD9C[rand() & 7]) & 0xFFF, 0x400, 0, 0);
    func_80030150(sp18, (s16 *)sp28);
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 4;
        o->pos.x = r->f180[5].vx;
        o->pos.y = r->f180[5].vy - D_8011BD94[v & 3];
        o->pos.z = r->f180[5].vz;
        o->f1C = (u32)(s32)o->pos.x << 0x10;
        o->f20 = (u32)(s32)o->pos.y << 0x10;
        o->f24 = (u32)(s32)o->pos.z << 0x10;
        func_8002FFC4((s16 *)&o->pos, (s32 *)((u8 *)o + 0x1C) /* PS1-layout */, r->f56, D_8011BD74[v * 2], 0, D_8011BD76[v * 2]);
        o->f44 = (u32)sp28[0] << 8;
        o->f46 = D_8011BDAC[rand() & 7];
        o->f48 = (u32)sp28[2] << 8;
        o->f4C = 0;
        o->f4E = 0;
        o->f50 = 0;
    }
}

void func_8010BE04(StgRec *arg0) {
    VECTOR sp10;
    SVECTOR sp20;
    MATRIX *m;
    StgRec *o;

    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 1;
        o->f03 = 6;
        o->f02 = 0;
        o->fB8 = PS1_A((u8 *)((PL_WORK *)D_800B51B0) + 0x3A8) /* PS1-layout */;
        o->pos.x = arg0->f180[10].vx;
        o->pos.y = arg0->f180[10].vy - 0x100;
        o->pos.z = arg0->f180[10].vz;
        o->f1C = (u32)(s32)o->pos.x << 0x10;
        o->f20 = (u32)(s32)o->pos.y << 0x10;
        o->f24 = (u32)(s32)o->pos.z << 0x10;
        sp20.vz = 0; /* the zero rotation store stays before the random calls: after the second one four lines change */
        sp20.vx = -(rand() & 0x3FF);
        m = (MATRIX *)((u8 *)o + 0x8C); /* PS1-layout */
        sp20.vy = rand() & 0xFFF;
        RotMatrixYXZ(&sp20, m);
        sp10.vz = 0x200; /* scale stores in z, y, x order: x, y, z changes two lines */
        sp10.vy = 0x200;
        sp10.vx = 0x200;
        ScaleMatrix(m, &sp10);
    }
}

void func_8010BEF0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8010B7A4(arg0);
    func_80032488(arg0);
}

void func_8010C30C(StgRec *, u8 *);
extern u32 D_8011BDBC[];
typedef void StgFnScene3(StgRec *, StgRec *, u32 *);

void func_8010BF20(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    PS1_FN(StgFnScene3, D_8011BDBC[arg0->f08])(arg0, (StgRec *)D_800C4C48, (u32 *)((u8 *)arg0 + 0x440) /* PS1-layout */);
    if ((u8)arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, arg0->f0D);
    } else {
        func_80032488(arg0);
    }
    func_8010C30C(arg0, (u8 *)arg0 + 0x440 /* PS1-layout */);
}
s32 func_80105A0C(StgRec *arg0, s32 arg1, void *arg2);

void func_8010C014(StgRec *arg0, StgRec *arg1, u32 *arg2) {
    arg0->f00 = arg0->f00 | 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    arg0->f15E = 0x4210;
    arg0->fAD = 0xFF;
    arg0->f78 = 0;
    arg0->fAC = 0;
    arg0->f44 = 0x300;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    *arg2 = func_80105A0C(arg0, 2, (u8 *)arg2 + 4); /* PS1-layout */
    arg0->f09 = 0;
    arg0->f08 = arg0->f08 + 1;
}


void func_8003187C(u8 *arg0);

void func_8010C0C0(StgRec *arg0, StgRec *arg1, u32 *arg2) {
    switch (arg0->f09) {
    case 0:
        if (arg1->f09 == 0 && arg1->f10 >= 0x3C) {
            func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
            return;
        }
        if (arg1->f09 == 1) {
            if (arg1->f10 != 1) {
                return;
            }
            arg0->f09 += 1;
            return;
        }
        return;
    case 1:
        func_8003187C(PS1_P(u8, *arg2));
        arg0->f09 += 1;
        return;
    case 2:
        if (arg1->f09 == 5) {
            arg0->f09 = 0;
            arg0->f08 += 1;
        }
        break;
    }
}

/* Step table on f09 of a stage object, followed by a common move call: step 0 counts f0C up to 0x20, then clears it and goes to step 1;
 * step 1 sets fAC to 5 once f0C reaches 0x11 and, for 0x40 frames (f0C), lowers f44 and f46 by 0xC each frame, then goes to step 2;
 * step 2 sets fAC to 4, clears f0C and f0D, goes to step 3 and returns without moving; step 3 sets f46 to 0, or to -0x400 when
 * target->f10 is 0x97 or more. Unless it returned early, it ends with func_8002FEA4(obj, f44, f46, 0). Arguments: the object, and a
 * second record whose f10 is read (the table's third argument, the work area, is not used). What the objects are in the stage was not seen. */
void func_8010C1C4(StgRec *obj, StgRec *target, u32 *work) {
    switch (obj->f09) {
    case 0:
        if (obj->f0C < 0x20) {
            obj->f0C++;
        } else {
            obj->f0C = 0;
            obj->f09++;
        }
        break;
    case 1:
        if (obj->f0C >= 0x11) {
            obj->fAC = 5;
        }
        if (obj->f0C < 0x40) {
            obj->f44 -= 0xC;
            obj->f46 -= 0xC;
            obj->f0C++;
        } else {
            obj->f09++;
        }
        break;
    case 2:
        obj->fAC = 4;
        obj->f0C = 0;
        obj->f0D = 0;
        obj->f09++;
        return;
    case 3:
        if (target->f10 < 0x97) {
            obj->f46 = 0;
        } else {
            obj->f46 = -0x400;
        }
        break;
    default:
        return;
    }
    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, 0);
}

void func_8010C30C(StgRec *arg0, u8 *arg1) {
    s8 i; /* matching: a signed-byte loop index (an s32 i changes 22 lines and the size); asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    s32 off;

    i = 0;
    do {
        off = i * 8; /* the source offset is a separate local and the destination recomputes i * 8: this keeps the two address adds in the original operand order */
        *(Bytes8 *)(arg1 + i * 8 + 4) = *(Bytes8 *)((u8 *)arg0 + off + 0x188); /* PS1-layout */
        i++;
    } while (i < 9);
}
