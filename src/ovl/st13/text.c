/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "objhdr.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "nearobj.h"
#include "gamehelpers.h"
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

void func_8010D718(StgRec *arg0);


void func_80031988(u8 *arg0);

s16 func_8010B82C(StgRec *, s32);
void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
void func_80047148(void *, void *);
void func_800322A8(u8 *, s32, s32);
extern u32 D_8009884C;
extern u8 D_8011750C[];

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_80101B84(void *arg0);


void func_800319F4(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

extern u8 D_8011607C[];
extern u8 D_8011621C[];
extern u8 D_80116264[];
extern u8 D_801162B4[];
extern u8 D_80116304[];
extern u8 D_8011638C[];
/* Stores the PS1 addresses of D_8011607C, D_8011621C, D_80116264, D_801162B4, D_80116304 and D_8011638C into the
 * scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void func_801002E8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011607C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011621C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80116264);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801162B4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80116304);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011638C);
}

void func_801004D8(void);
extern u32 D_80116AF0[], D_80116F78[], D_80117220[], D_80115C64[];
extern u8 D_80116FB0[], D_801171E0[];
extern s8 D_800B55FE[];
extern s8 D_800C356D[];
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st13's copy of the family in the st0f..st1e overlays, without the func_80022FD4 list and with the sound
 * request func_8001DCD0(0x642) for the entries from 10 on, which clear D_800B55FE where the lower ones set it): the entry's rectangle (include/ovl/stgrect.h)
 * goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50; then the spawn list (func_8002EA50),
 * the block and record (func_800371A0), func_8005DC10 on the entry's word and the controller's next step func_801004D8 follow. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry;

    rect_off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (D_800C1B61[0] < 10) {
        D_800B55FE[0] = 1;
    } else {
        D_800B55FE[0] = 0;
        func_8001DCD0(0x642);
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_80116F78[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_80116AF0[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_801171E0[D_80117220[entry] * 8], &D_80116FB0[entry * 40]);
    func_8005DC10(D_80115C64[D_800C1B61[0]]);
    func_801004D8();
}

extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern u8 D_80117490[];
extern u8 D_80117498[];
void func_8001E4C4(u8 *arg0, u8 *arg1);

/* Calls func_8001E4C4(D_80117490, D_80117498 + D_800C1B62[0] * 8), then sets D_800989FC to 0. */
void func_801004D8(void) {
    func_8001E4C4(D_80117490, D_80117498 + D_800C1B62[0] * 8);
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u8 D_800989F8[];
extern u32 D_80117354[];
extern u32 D_80117314[];

/* The handlers of D_80117354 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

/* When Sce_flag_test(0x1FF) is 0: calls the code D_80117354[D_800C1B61[0]] with the title controller D_800989F8.
 * Then tests the flag again; when it is nonzero: calls the code at index D_800C1B61[0] of the table that
 * D_80117314[D_800C1B62[0]] points to, with the same controller. */
void func_8010051C(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(TitleFnR, D_80117354[D_800C1B61[0]])((TitleCtl *)D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_80117314[D_800C1B62[0]])[D_800C1B61[0]])((TitleCtl *)D_800989F8);
    }
}

extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;

/* Switch on h->state. Case 0: clears D_800C1CA4[0]; when Sce_flag_test(0x642) is 0, clears D_800C1CA6, D_800C1CA8
 * and D_800C1CAA and sets flag 0x642 with func_8001DA8C; then state += 1. Case 1: when Sce_flag_test(0x7B0) is
 * nonzero, calls func_8001DDE4(0). */
void func_801005BC(TitleCtl *h) {
    u32 v = h->state;

    switch (v) {
    case 0:
        D_800C1CA4[0] = 0;
        if (Sce_flag_test(0x642) == 0) {
            D_800C1CA6 = 0;
            D_800C1CA8 = 0;
            D_800C1CAA = 0;
            func_8001DA8C(0x642);
        }
        h->state = (h->state + 1);
        break;
    case 1:
        if (Sce_flag_test(0x7B0) != 0) {
            func_8001DDE4(0);
        }
        break;
    }
}

void func_8001E460(s32 arg0, s32 arg1, s32 arg2);

/* When Sce_flag_test(0x7B0) is nonzero: func_8001DDE4(0) and return. Otherwise, when state is 0 and
 * Sce_flag_test(0x4C) is 0: func_8001E460(3, 1, 0) and state = 0xFF. */
void func_80100664(TitleCtl *h) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
        return;
    }
    if ((h->state == 0) && (Sce_flag_test(0x4C) == 0)) {
        func_8001E460(3, 1, 0);
        h->state = 0xFF;
    }
}

/* When Sce_flag_test(0x7B0) is nonzero: func_8001DDE4(0) and return. Otherwise switch on the byte at +4. Case 0:
 * if flag 0x21 is clear, func_8001E460(2, 1, 0) and the byte += 1, else the byte = 0xFF. Case 1: when flag 0x4C is
 * set, func_8001E460(2, 0, 0) and the byte += 1. Case 2: when flag 0x44 is set, func_8001DDE4(0x38) and the byte
 * += 1. */
void func_801006DC(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (Sce_flag_test(0x21) == 0) {
            func_8001E460(2, 1, 0);
            arg0->f04 = arg0->f04 + 1;
        } else {
            arg0->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x4C) != 0) {
            func_8001E460(2, 0, 0);
            arg0->f04 = arg0->f04 + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x44) != 0) {
            func_8001DDE4(0x38);
            arg0->f04 = arg0->f04 + 1;
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) is nonzero, calls func_8001DDE4(0). */
void func_801007D0(TitleCtl *h) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100800(TitleCtl *h) {}

void func_8001DF10(void *);
extern u8 D_80117294[];

/* When state is 0: func_8001DF10(D_80117294) and state = 0xFF. */
void func_80100808(TitleCtl *h) {
    if (h->state == 0) {
        func_8001DF10(D_80117294);
        h->state = 0xFF;
    }
}

void func_80100988(void);
void func_8001DF10(void *);

extern s32 D_8011729C;

/* When state is 0: func_8001DF10(&D_8011729C), func_80100988() and state = 0xFF. */
void func_80100854(TitleCtl *h) {
    if (h->state == 0) {
        func_8001DF10(&D_8011729C);
        func_80100988();
        h->state = 0xFF;
    }
}

void func_801009C8(void);
void func_8001EB98(u8 *);
extern u8 D_8011738C[];

/* When the byte at +4 is 0 and flag 0x238 is set: if flag 0x239 is set, func_801009C8(); otherwise sets flag 0x239
 * (func_8001DA8C) and calls func_8001EB98(D_8011738C). In every case then sets flag 0x1FF and returns 0. */
s32 func_801008A8(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x238) != 0)) {
        if (Sce_flag_test(0x239) != 0) {
            func_801009C8();
        } else {
            func_8001DA8C(0x239);
            func_8001EB98(D_8011738C);
        }
    }
    func_8001DA8C(0x1FF);
    return 0;
}


/* When the byte at +4 is 0 and flag 0x239 is set, calls func_801009C8(). In every case then sets flag 0x1FF
 * (func_8001DA8C) and returns 0. */
s32 func_80100920(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x239) != 0)) {
        func_801009C8();
    }
    func_8001DA8C(0x1FF);
    return 0;
}

/* Sets flag 0x1FF with func_8001DA8C and returns 0. */
s32 func_80100968(TitleCtl *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

void func_8001DCD0(u32 arg0);

/* Calls func_8001DCD0 for each value from 0x621 up to and including 0x63A. */
void func_80100988(void) {
    s32 var_s0;

    var_s0 = 0x621;
    do {
        func_8001DCD0(var_s0 & 0xFFFF);
        var_s0 += 1;
    } while ((u32) (var_s0 & 0xFFFF) < 0x63BU);
}

extern u16 D_800C1B72[];
extern u8 D_801174F8[];
extern u8 D_801174FC[];

/* sel = Sce_flag_test(0x23B) * 2 | Sce_flag_test(0x23A). Switch on sel: for 0, 1 and 2, when the u16 timer
 * D_800C1B72 has reached 0xB, 0x15 and 0x1F respectively, the timer is reset to 0 after calls on flags 0x23A and
 * 0x23B: func_8001DA8C, func_8001DCD0 (sel 0); func_8001DCD0, func_8001DA8C (sel 1); func_8001DA8C on both (sel 2).
 * sel 3 does nothing. Then reads the count byte D_801174FC[sel] (when D_800C1B61[0] is 0xD, base 9) or
 * D_801174F8[sel] (base 1) and calls func_8001EB98(D_8011738C + (base + i) * 0x14) for i = 0 up to that count. */
void func_801009C8(void) {
    s32 hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    hi = Sce_flag_test(0x23BU);
    sel = (hi * 2) | Sce_flag_test(0x23AU);
    /* matching form: each arm takes its own pointer to the timer and the reset tail is written in each arm (one shared pointer or a goto tail moves the registers) */
    switch (sel & 0xFF) {
    case 0: {
        u16 *t = D_800C1B72;
        if (*t >= 0xBU) {
            func_8001DA8C(0x23AU);
            func_8001DCD0(0x23BU);
            *t = 0;
        }
        break;
    }
    case 1: {
        u16 *t = D_800C1B72;
        if (*t >= 0x15U) {
            func_8001DCD0(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    case 2: {
        u16 *t = D_800C1B72;
        if (*t >= 0x1FU) {
            func_8001DA8C(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    }
    if (D_800C1B61[0] == 0xD) {
        cnt = D_801174FC + (sel & 0xFF);
        base = 9;
    } else {
        cnt = D_801174F8 + (sel & 0xFF);
        base = 1;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            func_8001EB98(D_8011738C + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

extern u32 D_80117500[];

/* Runs the state handler of a stage record: calls the function that the table D_80117500 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80100B70(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117500[obj->f08])(obj);
}

/* Init: halfwords at +0x158 and +0x15A = 0x200, f15C = 0x200, f15E = 0x4210; zeroes f54, f58, f48, f46, f44, f50,
 * f4E, f4C; f00 |= 2; func_8002F9C4(rec, rec + 3); func_80036478(f4E0, 7, -0x60); f78 = address of D_8011750C. t =
 * (byte +8 of the record that entry f02 of the word table D_8009884C points to) * 0x10 (halfword). fB2 = 0, f74 =
 * 0, words at +0x4F0, +0x4F4, +0x500, +0x504 and +0x510 = 0, fB0 = f6E = t; func_800322A8(rec, 3, 0); f08 = 1, f09
 * = 0, state = 0, f0B = 0. */
void func_80100BAC(StgRec *arg0) {
    s16 temp_v0;

    *(u16 *)((u8 *)arg0 + 0x158) = 0x200; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x15A) = 0x200; /* PS1-layout */
    arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    func_80036478(arg0->f4E0, 7, -0x60);
    arg0->f78 = (s32)PS1_A(&D_8011750C);
    temp_v0 = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[8] * 0x10; /* PS1-layout: entry of the table, byte +8 */
    arg0->fB2 = 0;
    arg0->f74 = 0;
    *(u32 *)((u8 *)arg0 + 0x4F0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4F4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x500) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x504) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x510) = 0; /* PS1-layout */
    arg0->fB0 = temp_v0;
    arg0->f6E = temp_v0;
    func_800322A8((u8 *)arg0, 3, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_80100DDC(StgRec *arg0);
void func_8010103C(StgRec *r);
void func_80100FA4(StgRec *arg0);
extern u32 D_80117518[];

/* Per-frame actor update: saves pos/fix/rot to the *2 copies, calls func_80100DDC, stores 1 (f0C == 0) or
 * func_8003648C(sub-record at +0x4E0) in the word at +0x4F0, then runs the state handler D_80117518[f09];
 * unless f08 == 2 it also calls func_8010103C and func_80100FA4, and func_8002C8CC(0x118, 0x200) when f00 & 2. */
void func_80100CA0(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    StgTabRec *tab = (StgTabRec *)((u8 *)rec + 0x4E0) /* PS1-layout */;
    s32 res;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    rec->fAD = rec->fAC;
    *((u8 *)rec + 0x75) /* PS1-layout */ = rec->f74;
    func_80100DDC(rec);
    if (rec->f0C == 0) {
        res = 1;
    } else {
        res = func_8003648C(tab, (u8 *)rec);
    }
    *(s32 *)((u8 *)rec + 0x4F0) /* PS1-layout */ = res;
    res = rec->f09; /* NEEDED: the dead res holds the handler index */
    PS1_FN(StgFn, D_80117518[res])(rec);
    if (rec->f08 != 2) {
        func_8010103C(rec);
        func_80100FA4(rec);
        if (rec->f00 & 2) {
            func_8002C8CC((u8 *)rec, 0x118, 0x200, 0);
        }
    }
}

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);

/* Only when f0D is nonzero. When the scratchpad halfword at 0x2 has mask 0x03 clear and fB2 is nonzero, fB2 -= 1.
 * d = the word at +0x500 & 0xFFFFFF; when d is nonzero: if f09 == 6, func_8001A050(0xA3, &pos) and return.
 * Otherwise f6E -= d, fB2 += d, func_8001A050(0xA0, &pos), f15E = 0x7FFF; "dead" is set when (s16)f6E <= 0 (then
 * f6E = 0) or when fB2 >= (byte +9 of the entry-f02 record of D_8009884C) * 0x10. When dead: func_800322A8(rec,
 * 0xB, 0), fB2 = 0, word at +0x510 = 0, r = func_80031F84(&pos, rec + 0x508, f56, 0); f56 = r when r has bits in
 * mask 0xFFFF0000, else (r + 0x800) & 0xFFF; f44 = -0x400, f46 = -0x100, f4E = 0x40, f74 = 1, func_8002FEA4(rec,
 * f44, f46, f48), f09 = 6, state = 0, f46 += f4E. */
void func_80100DDC(StgRec *arg0) {
    s16 t;
    s32 r2;
    s32 a2;
    s32 s1;
    u8 *s2;

    s2 = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    if (arg0->f0D != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
            t = arg0->fB2;
            if (t != 0) {
                arg0->fB2 = (s16)(t - 1);
            }
        }
        a2 = *(u32 *)(s2 + 0x20) & ((1u << 24) - 1); /* PS1-layout */
        if (a2 != 0) {
            s1 = 0;
            if (arg0->f09 == 6) {
                func_8001A050(0xA3, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
                return;
            }
            arg0->f6E = (s16)(arg0->f6E - a2);
            arg0->fB2 = (s16)((u16)arg0->fB2 + a2);
            func_8001A050(0xA0, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
            arg0->f15E = 0x7FFF;
            if ((s16)arg0->f6E <= 0) {
                arg0->f6E = 0;
                s1 = 1;
            } else if (arg0->fB2 >= (PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9] * 0x10)) {
                s1 = 1;
            }
            if (s1 != 0) {
                func_800322A8((u8 *)arg0, 0xB, 0);
                arg0->fB2 = 0;
                *(u32 *)(s2 + 0x30) = 0; /* PS1-layout */
                r2 = func_80031F84((StgPos *)((u8 *)arg0 + 0x14), s2 + 0x28, arg0->f56, 0); /* PS1-layout */
                if (r2 & 0xFFFF0000) {
                    arg0->f56 = r2;
                } else {
                    arg0->f56 = (s16)((r2 + 0x800) & 0xFFF);
                }
                arg0->f44 = -0x400;
                arg0->f46 = -0x100;
                arg0->f4E = 0x40;
                arg0->f74 = 1;
                func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
                arg0->f09 = 6;
                arg0->state = 0;
                arg0->f46 = (s16)((u16)arg0->f46 + arg0->f4E);
            }
        }
    }
}

/* When f0D is nonzero: word at +0x500 = 0; copies pos to the StgPos at +0x4F8 and subtracts 0x80 from its y; calls
 * func_800341BC(rec + 0x4F8, 0x80, 0, 0x8000, f01, rec + 0x500, (word at +0x510) | 0x04080000, 0x800000, 0). */
void func_80100FA4(StgRec *arg0) {
    if (arg0->f0D != 0) {
        *(u32 *)((u8 *)arg0 + 0x500) = 0; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0x4F8) = arg0->pos; /* PS1-layout */
        ((StgPos *)((u8 *)arg0 + 0x4F8))->y = (s16)(((StgPos *)((u8 *)arg0 + 0x4F8))->y - 0x80); /* PS1-layout */
        func_800341BC((u8 *)arg0 + 0x4F8, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x500, *(s32 *)((u8 *)arg0 + 0x510) | 0x04080000, 0x800000, 0); /* PS1-layout */
    }
}

/* Clears the flag word at +0x4F4 and ORs 1 into it when func_8004B414 returns any of the 0xF00 bits. When byte +0x74 is 0 it reads
 * func_80048E6C. If that height differs from the s16 at +0x2E, then with byte +0x75 equal to 0 pos and fix are restored from pos2 and fix2 and
 * 4 is ORed into the flag word; if it is equal, the height is stored in pos.y and (<< 16) in the word at +0x38. In that +0x74 == 0 case it
 * finally ORs 2 into the flag word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010103C(StgRec *r) {
    StgMove *m;
    u8 *sub_rec;
    s32 ground_y;

    sub_rec = (u8 *)r + 0x4E0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ = 0;
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ |= 1;
    }
    if (*(s8 *)((u8 *)r + 0x74) /* PS1-layout */ == 0) {
        ground_y = func_80048E6C((u8 *)r);
        if (ground_y != *(s16 *)((u8 *)r + 0x2E) /* PS1-layout */) {
            if (*(s8 *)((u8 *)r + 0x75) /* PS1-layout */ == 0) {
                m = (StgMove *)r;
                m->pos = m->pos2;
                m->fix = m->fix2;
                *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ |= 4;
            }
        } else {
            r->pos.y = (s16)ground_y;
            *(u32 *)((u8 *)r + 0x38) /* PS1-layout */ = (u32)ground_y << 0x10;
        }
        *(u32 *)(sub_rec + 0x14) /* PS1-layout */ |= 2;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010103C);
#endif

void func_80101174(StgRec *);
void func_801011FC(StgRec *);
void func_80032488(void *rec);
void func_80101BD8(u8 *arg0);
void func_80101C4C(StgRec *arg0);

/* Calls func_80101174(arg0) when state is 0, otherwise func_801011FC(arg0). */
void func_80101134(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80101174(arg0);
    } else {
        func_801011FC(arg0);
    }
}

/* flag = 0; when f0D is nonzero, flag = (word at +0x4F0 != 0). When f6E != fB0, flag = 1. When flag is set:
 * func_800322A8(r, 4, 0) and state += 1; otherwise func_80032488(r). */
void func_80101174(StgRec *r) {
    s32 flag;

    flag = 0;
    if (r->f0D != 0) {
        flag = *(u32 *)((u8 *)r + 0x4F0) != 0; /* PS1-layout */
    }
    if (r->f6E != r->fB0) {
        flag = 1;
    }
    if (flag != 0) {
        func_800322A8((u8 *)r, 4, 0);
        r->state += 1;
    } else {
        func_80032488(r);
    }
}

/* When fA7 is nonzero: func_80101BD8(rec) and return. Otherwise func_80032488(arg0). */
void func_801011FC(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_80101BD8(&arg0->f00);
        return;
    }
    func_80032488(arg0);
}

void func_8010127C(StgRec *);
void func_801012E8(StgRec *);

/* Calls func_8010127C(arg0) when state is 0, otherwise func_801012E8(arg0). */
void func_8010123C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010127C(arg0);
    } else {
        func_801012E8(arg0);
    }
}

/* When fA7 is nonzero: func_800322A8(arg0, 2, 0), state += 1 and return. Otherwise func_80032488(arg0) and
 * func_8002FEA4(arg0, f44, f46, f48). */
void func_8010127C(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state += 1;
        return;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
}

extern u8 D_800B51B0[];
extern s16 D_800B5206[];
void func_80101B28(StgRec *arg0, s32 arg1);
void func_80101BF8(StgRec *arg0);
void func_80101C94(StgRec *r);

/* f56 = (f56 + func_80031BEC(&pos, &pl->pos, f56, 0x20)) & 0xFFF; near = func_80031DCC(rec + 0x1C, f56, 0x400,
 * &pl->fix, D_800B5206[0], 0x800). Sub-record at +0x4E0: when f06 has mask 0x80, its halfword +0x38 counts up
 * to 0x1E, else it is set to 0. Halfword +0x36: when nonzero it is decremented; otherwise when +0x38 >= 0x1E,
 * (u32)f80 <= 0x9C400 and near is nonzero: func_80101C4C if (rand() & 0xF) < 7, else func_80101C94, and return.
 * Then halfword +0x34 -= 1; when it reaches 0: if the word at +0x10 is 0, func_80101BF8, func_8002FEA4 and return,
 * else it is reset to 0x3C. Then |f56 - f5E| < 0x11 gives func_80101B28(rec, 2), else (s16)f56 > (s16)f5E gives 7,
 * else 8; func_8002FEA4; when fA4 == 2, func_8001A050(0x1B8, &pos). */
void func_801012E8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *e = (u8 *)arg0 + 0x4E0; /* PS1-layout: the sub-record at +0x4E0 */
    s16 temp_a1;
    s32 temp_a0;
    u16 temp_v0;
    u16 temp_v1;
    u16 temp_v0_2;
    u16 temp_v1_2;
    u16 temp_a2;
    s16 temp_a0_2;
    s16 var_a1;

    temp_a1 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x20)) & 0xFFF;
    arg0->f56 = temp_a1;
    temp_a0 = func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), (s32)temp_a1, 0x400, (VECTOR *)&pl->fix, (s32)D_800B5206[0], 0x800);
    if (arg0->f06 & 0x80) {
        temp_v1 = *(u16 *)(e + 0x38);
        if (temp_v1 < 0x1EU) {
            *(u16 *)(e + 0x38) = (u16)(temp_v1 + 1);
        }
    } else {
        *(u16 *)(e + 0x38) = 0U;
    }
    temp_v0 = *(u16 *)(e + 0x36);
    if (temp_v0 != 0) {
        *(u16 *)(e + 0x36) = (u16)(temp_v0 - 1);
    } else if ((*(u16 *)(e + 0x38) >= 0x1EU) && ((u32)arg0->f80 <= 0x9C400U) && (temp_a0 != 0)) {
        if ((rand() & 0xF) < 7) {
            func_80101C4C(arg0);
            return;
        }
        func_80101C94(arg0);
        return;
    }
    temp_v0_2 = *(u16 *)(e + 0x34) - 1;
    *(u16 *)(e + 0x34) = temp_v0_2;
    if (!(temp_v0_2 & 0xFFFF)) {
        if (*(u32 *)(e + 0x10) == 0) {
            func_80101BF8(arg0);
            func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
            return;
        }
        *(u16 *)(e + 0x34) = 0x3CU;
    }
    temp_v1_2 = (u16)arg0->f56;
    temp_a2 = (u16)arg0->f5E;
    temp_a0_2 = temp_v1_2 - temp_a2;
    var_a1 = temp_a0_2;
    if (temp_a0_2 < 0) {
        var_a1 = -temp_a0_2;
    }
    if (var_a1 < 0x11) {
        func_80101B28(arg0, 2);
    } else if ((s16)temp_v1_2 > (s16)temp_a2) {
        func_80101B28(arg0, 7);
    } else {
        func_80101B28(arg0, 8);
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if (arg0->fA4 == 2) {
        func_8001A050(0x1B8, &arg0->pos);
    }
}

/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, 0x40)) & 0xFFF. When the word at +0x4F0 is nonzero and f06 has
 * mask 0x80: func_80101C4C if rand() & 1 (then return), else func_80101BD8 and func_8002FEA4 (then return).
 * Otherwise func_80032488, func_8002FEA4, and when fA4 is 5 or 0x13, func_8001A050(0x1B7, &pos). */
void func_8010150C(StgRec *arg0) {
    s32 var_a0;
    u8 temp_v0;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)((u8 *)arg0 + 0x14), (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF); /* PS1-layout */
    if ((*(u32 *)((u8 *)arg0 + 0x4F0) != 0) && (arg0->f06 & 0x80)) { /* PS1-layout */
        if (rand() & 1) {
            func_80101C4C(arg0);
            return;
        }
        func_80101BD8((u8 *)arg0);
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        return;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    temp_v0 = arg0->fA4;
    var_a0 = temp_v0 == 5;
    if (temp_v0 == 0x13) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x1B7, &arg0->pos);
    }
}

void func_8010160C(StgRec *arg0) {}

u8 *func_80031518(void);
void func_80101704(StgRec *);
void func_801017DC(StgRec *);

/* Switch on state. Case 0: func_80101704. Case 1: o = func_80031518(); when non-NULL, its bytes 0, 2, 3 and 0xF =
 * 1, 5, 0 and f01, its pos = the StgPos at rec + 0x188 and its fix x, y, z = pos x, y, z << 16; then (regardless
 * of o) func_8001A050(0x1BA, &pos) and state += 1. Case 2 and default: func_801017DC. */
void func_80101614(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *m;

    switch (arg0->state) {
    case 0:
        func_80101704(arg0);
        return;
    case 1:
        temp_v0 = func_80031518();
        if (temp_v0 != NULL) {
            m = (StgMove *)temp_v0;
            temp_v0[0] = 1; /* PS1-layout */
            temp_v0[2] = 5; /* PS1-layout */
            temp_v0[3] = 0; /* PS1-layout */
            temp_v0[0xF] = arg0->f01; /* PS1-layout */
            m->pos = *(StgPos *)((u8 *)arg0 + 0x188); /* PS1-layout */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
        }
        func_8001A050(0x1BA, &arg0->pos);
        arg0->state += 1;
        return;
    case 2: /* kept next to default: without it the switch compiles to a different compare order */
    default:
        func_801017DC(arg0);
        return;
    }
}

/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, 0x80)) & 0xFFF. When fA7 is nonzero: func_800322A8(arg0, 5,
 * 0), state += 1 and return. Otherwise f44 = -0x600 when fA4 == 3, -0x400 when fA4 == 9, 0 when fA4 == 0xB; then
 * func_80032488 and func_8002FEA4(arg0, f44, f46, f48). */
void func_80101704(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80)) & 0xFFF);
    if (arg0->fA7 != 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state = (u8)(arg0->state + 1);
        return;
    }
    if (arg0->fA4 == 3) {
        arg0->f44 = -0x600;
    }
    if (arg0->fA4 == 9) {
        arg0->f44 = -0x400;
    }
    if (arg0->fA4 == 0xB) {
        arg0->f44 = 0;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
}

/* When fA7 is nonzero: func_80101BD8(rec) and return. Otherwise func_80032488(arg0). */
void func_801017DC(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_80101BD8(&arg0->f00);
        return;
    }
    func_80032488(arg0);
}

void func_8010185C(StgRec *);
void func_801018E4(StgRec *);

/* Calls func_8010185C(arg0) when state is 0, otherwise func_801018E4(arg0). */
void func_8010181C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010185C(arg0);
    } else {
        func_801018E4(arg0);
    }
}

/* When fA7 is nonzero: func_800322A8(arg0, 0xA, 0), the word at +0x510 = 0, the halfword at +0x51A = 0x20 if
 * rand() & 1 else -0x20, state += 1 and return. Otherwise func_80032488 and func_8002FEA4(arg0, f44, f46, f48). */
void func_8010185C(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_800322A8((u8 *)arg0, 0xA, 0);
        *(u32 *)((u8 *)arg0 + 0x510) = 0; /* PS1-layout */
        /* matching form: the store is written in each arm (a ?: or a local for the value moves the registers) */
        if (rand() & 1) {
            *(s16 *)((u8 *)arg0 + 0x51A) = 0x20; /* PS1-layout */
        } else {
            *(s16 *)((u8 *)arg0 + 0x51A) = -0x20; /* PS1-layout */
        }
        arg0->state += 1;
        return;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

/* When fA7 is nonzero: func_80101B84(r) and return. Otherwise f56 = (f56 + the halfword at +0x51A) & 0xFFF and
 * func_80032488(r). */
void func_801018E4(StgRec *r) {
    if (r->fA7 != 0) {
        func_80101B84(r);
        return;
    }
    r->f56 = (u16)((u16)r->f56 + *(u16 *)((u8 *)r + 0x51A) /* PS1-layout */) & 0xFFF;
    func_80032488(r);
}

extern u32 D_80117534[];

/* Runs the state handler of a stage record: calls the function that the table D_80117534 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80101938(StgRec *obj) {
    PS1_FN(StgFn, D_80117534[obj->state])(obj);
}

/* When (s8)f74 is 0: func_8001A050(0x1BC, &pos). If f6E is 0: fx = func_80031618(); when non-NULL, fx kind = 5, f2
 * = 0x80, f3 = 0, f38 = pos; then func_80047148(r, &pos), f08 = 2, f09 = 0, state = 0 and return. Otherwise
 * func_800322A8(r, 0xC, 0), state += 1 and return. When f74 is nonzero: f74 = 1, func_8002FEA4(r, f44, f46, f48),
 * f46 += f4E, func_80032488(r). */
void func_80101974(StgRec *r) {
    StgFx *fx;

    if ((s8)r->f74 == 0) {
        func_8001A050(0x1BC, &r->pos);
        if (r->f6E == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0;
                fx->f38 = r->pos;
            }
            func_80047148(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        func_800322A8((u8 *)r, 0xC, 0);
        r->state++;
        return;
    }
    r->f74 = 1;
    func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
    r->f46 = (u16)r->f46 + r->f4E;
    func_80032488((u8 *)r);
}

/* If fA7 is nonzero, calls func_800322A8(rec, 0xD, 0) and adds 1 to the byte at +0x0A; otherwise calls func_80032488. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80101A84(StgRec *rec) {
    if (rec->fA7 != 0) {
        u8 *cnt = (u8 *)rec + 0x0A; /* PS1-layout */

        func_800322A8((u8 *)rec, 0xD, 0);
        *cnt = (u8) (*cnt + 1);
        return;
    }
    func_80032488(rec);
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80101A84);
#endif

/* When fA7 is nonzero: f56 -= 0x400, func_80101BD8(arg0) and return. Otherwise func_80032488(arg0). */
void func_80101ADC(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        arg0->f56 = (s16) (arg0->f56 - 0x400);
        func_80101BD8((u8 *) arg0);
        return;
    }
    func_80032488(arg0);
}


/* When the byte at +0xAD != arg1: func_800322A8(arg0, arg1, the byte at +0xA4) and the state byte (+0xA) += 1.
 * Otherwise func_80032488(arg0). */
void func_80101B28(StgRec *arg0, s32 arg1) {
    if (*(u8 *)((u8 *)arg0 + 0xAD) != arg1) {
        func_800322A8((u8 *)arg0, arg1, *(u8 *)((u8 *)arg0 + 0xA4));
        *(u8 *)((u8 *)arg0 + 0xA) = (u8) (*(u8 *)((u8 *)arg0 + 0xA) + 1);
        return;
    }
    func_80032488(arg0);
}

/* func_800322A8(r, 0xF, 0); halfword at +0x514 = 0x3C; f44 = 0x200; f46 = 0; f4E = 0; f09 = 1; state = 0. */
void func_80101B84(void *arg0) {
    StgRec *r = (StgRec *)arg0;

    func_800322A8((u8 *)r, 0xF, 0);
    *(s16 *)((u8 *)r + 0x514) /* PS1-layout */ = 0x3C;
    r->f44 = 0x200;
    r->f46 = 0;
    r->f4E = 0;
    r->f09 = 1;
    r->state = 0;
}

/* Clears the halfword at +0x516, then calls func_80101B84(arg0). */
void func_80101BD8(u8 *arg0) {
    /* PS1-layout: halfword at +0x516 of an unidentified record */
    *(s16 *)(arg0 + 0x516) = 0;
    func_80101B84(arg0);
}


/* func_800322A8(arg0, 1, 0); halfword at +0x514 = 0x78; f44 = 0x100; f46 = 0; f4E = 0; f09 = 2; state = 0. */
void func_80101BF8(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 1, 0);
    *(s16 *)((u8 *)arg0 + 0x514) /* PS1-layout */ = 0x78;
    arg0->f44 = 0x100;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 2;
    arg0->state = 0;
}

void func_800322A8(u8 *, s32, s32);

/* func_800322A8(arg0, 6, 0); f44 = 0; f46 = 0; f4E = 0; f09 = 4; state = 0. */
void func_80101C4C(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 6, 0);
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 4;
    arg0->state = 0;
}

/* func_800322A8(r, 9, 0); halfword at +0x516 = 0x3C; f44 = 0x400; f46 = 0; f4E = 0; the word at +0x510 = (byte
 * +0xA of the entry-f02 record of D_8009884C) | 0x01000000; func_8001A050(0x1B9, &pos); f09 = 5; state = 0. */
void func_80101C94(StgRec *r) {
    s32 flags;

    func_800322A8((u8 *)r, 9, 0);
    flags = PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[0xA];
    *(s16 *)((u8 *)r + 0x516) = 0x3C; /* PS1-layout */
    r->f44 = 0x400;
    r->f46 = 0;
    r->f4E = 0;
    *(s32 *)((u8 *)r + 0x510) = flags | 0x01000000; /* PS1-layout */
    func_8001A050(0x1B9, &r->pos);
    r->f09 = 5;
    r->state = 0;
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80101D1C(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

extern u32 D_80117540[];

/* Runs the state handler of a stage record: calls the function that the table D_80117540 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80101D3C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117540[obj->f08])(obj);
}

/* Sets f08 to 1 and f09, state, f0B, f0C, f0D to 0, f0E to 0x18; copies the halfwords at +0x1E, +0x22, +0x26 into
 * pos.x, pos.y, pos.z and into the halfwords at +0x90, +0x92, +0x94. Sets fix2 = fix and pos2 = pos, then fCC =
 * ratan2(*D_800B51C4 - pos.x, *D_800B51C8 - pos.z). */
void func_80101D78(StgRec *arg0) {
    StgMove *m;
    u16 temp_a0;
    u16 temp_a1;
    u16 temp_v1;

    m = (StgMove *)arg0;
    temp_v1 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a1 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0E = 0x18;
    arg0->pos.x = temp_v1;
    *(s16 *)((u8 *)arg0 + 0x90) = temp_v1; /* PS1-layout */
    arg0->pos.y = temp_a0;
    *(s16 *)((u8 *)arg0 + 0x92) = temp_a0; /* PS1-layout */
    arg0->pos.z = temp_a1;
    *(s16 *)((u8 *)arg0 + 0x94) = temp_a1; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    arg0->fCC = ratan2(*D_800B51C4 - arg0->pos.x, *D_800B51C8 - arg0->pos.z);
}

/* anchor = func_80036294((s8)f0F) and fx = func_80031618(). When fx is non-NULL: fx kind = 1, f2 = 0x13, f3 = 0,
 * f0C = rec f01, f0D = rec f0D, f28 = rec fCC, f1C/f1E/f20 = the halfwords at anchor+0x188/0x18A/0x18C; then rec
 * f0C += 1 and f0E -= 1, and f08 += 1 when (s8)f0E reaches 0. Whether or not fx was allocated, f0D += 1. */
void func_80101E4C(StgRec *arg0) {
    StgRec *anchor;
    StgFx *fx;
    s8 left;

    anchor = (StgRec *)func_80036294((s8)arg0->f0F);
    fx = (StgFx *)func_80031618();
    if (fx != 0) {
        fx->kind = 1;
        fx->f2 = 0x13;
        fx->f3 = 0;
        fx->f0C = arg0->f01;
        fx->f0D = arg0->f0D;
        fx->f28 = arg0->fCC;
        fx->f1C = *(u16 *)((u8 *)anchor + 0x188); /* PS1-layout */
        fx->f1E = *(u16 *)((u8 *)anchor + 0x18A); /* PS1-layout */
        fx->f20 = *(u16 *)((u8 *)anchor + 0x18C); /* PS1-layout */
        arg0->f0C = arg0->f0C + 1;
        left = arg0->f0E - 1;
        arg0->f0E = left;
        if (left == 0) {
            arg0->f08 = arg0->f08 + 1;
        }
    }
    arg0->f0D = arg0->f0D + 1;
}

/* When the s8 at +0xC is 0, calls func_800318D8(rec). */
void func_80101F30(StgRec *arg0) {
    if (*(s8 *)((u8 *)arg0 + 0xC) == 0) { /* PS1-layout */
        func_800318D8((u8 *)arg0);
    }
}

void func_8002C8CC(u8 *, s32, s32, s32);
void func_80051BAC(u8 *);
extern u32 D_8011757C[];

/* Calls D_8011757C[f08](rec) through a PS1_FN table. When mask 0x01 of f03 is clear: f0F += 1, and f0F = 0 once
 * (s8)f0F is 6. Copies the halfwords at +0x90/+0x92/+0x94 into a local vector; when mask 0x01 of f03 is clear,
 * calls func_800341BC(vec, 0x20, 0, 0x4000 if state != 0 else 0x8000, f01, rec+0x9C, 0x08000000, 0, 0x80) and
 * func_80051BAC(rec). Always calls func_8002C8CC(rec, 0x3C, 0x200, 0). */
void func_80101F60(ObjHdr *h) {
    u16 sp[4]; /* 8 bytes read by func_800341BC; the 4th halfword is never written */

    PS1_FN(StgFn, D_8011757C[((StgRec *)h)->f08])((StgRec *)h);
    if (!(((StgRec *)h)->f03 & 1)) {
        ((StgRec *)h)->f0F = (u8)(((StgRec *)h)->f0F + 1);
    }
    if (*(s8 *)&((StgRec *)h)->f0F == 6) {
        ((StgRec *)h)->f0F = 0;
    }
    sp[0] = *(u16 *)((u8 *)h + 0x90); /* PS1-layout */
    sp[1] = *(u16 *)((u8 *)h + 0x92); /* PS1-layout */
    sp[2] = *(u16 *)((u8 *)h + 0x94); /* PS1-layout */
    PS1_RESIDUE(sp[3]);
    if (!(((StgRec *)h)->f03 & 1)) {
        /* the call is written in both arms (matching form): one call with a selected argument compiles differently */
        if (((StgRec *)h)->state != 0) {
            func_800341BC((u8 *)sp, 0x20, 0, 0x4000, ((StgRec *)h)->f01, (u8 *)h + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            func_800341BC((u8 *)sp, 0x20, 0, 0x8000, ((StgRec *)h)->f01, (u8 *)h + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        func_80051BAC((u8 *)h);
    }
    func_8002C8CC((u8 *)h, 0x3C, 0x200, 0);
}

extern u16 D_80117564[];
extern u16 D_80117566[];
extern u16 D_8011754C[12];
extern u16 D_8011754E[11];
s32 func_801029E0(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_80117564 with flag 0x80 of byte +3, else D_8011754C), and starts the motion: func_801029E0 may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's func_8010F47C (identical asm: tools/families.py). */
void func_80102088(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_8010F8E8, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    arg0->f0B = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f7C = 0;
    arg0->f44 = (u32)(-rsin(arg0->f64) * arg0->f9C) >> 4;
    arg0->f46 = -arg0->fA0 << 8;
    arg0->f48 = (u32)(-rcos(arg0->f64) * arg0->f9C) >> 4;
    arg0->f4C = 0;
    arg0->f50 = 0;
    arg0->f9C = 0;
    arg0->f88 = 0x3D48000E;
    arg0->f4E = 0x200;
    arg0->f8C = 0x2C808080;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x34) = arg0->f1C - ((u32)arg0->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24 - ((u32)arg0->f48 << 10); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x34) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x2C)); /* PS1-layout */
    arg0->f78 = 0;
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)arg0 + 0x96) = D_80117564[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80117566[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_8011754C[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_8011754E[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f74 = 1;
    arg0->f00 |= 2;
    if ((s16)func_801029E0(arg0)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    arg0->f0E &= 0xFB;
    arg0->f08++;
}

void func_80102D70(StgRec *arg0, StgFx *arg1);

/* Two tables of 4-byte entries: the halfword at +0 and the halfword at +2 are read through their own symbols. */
void func_80102C7C(StgRec *arg0);

/* Reads and clears the hit word f9C. With bit 0x20000000 set it takes f44/f46/f48 from the player's yaw (rsin/rcos, f46 = -0x1000), sets
 * state = 1 and carries on. Otherwise a hit is any of bits 0x1C000000 (state non-zero) or 0x1A000000 (state 0), and so is f7C non-zero
 * while bit 0 of f03 is clear (with bit 0 set, f7C is cleared instead). A hit calls func_80031618, passes its result (if any) to
 * func_80102D70, sets f00 = 0 and releases the record with func_800318D8. With no hit it copies fix and pos to fix2 and pos2, sets
 * f8C = 0x2C808080, stores bytes at +0x96 and +0x97 from tables indexed by f0F (which pair depends on bit 7 of f03), calls func_80102C7C
 * and func_80030150 (on both copies), and sets f08 = 3 and f0D = 0 when func_801029E0 returns non-zero. Separately, when f0C has reached 0x96 it
 * sets f08 = 3 and f0D = 0 too, otherwise it adds 1 to f0C. It stores pos.x, pos.y - 0x10 and pos.z at +0x90, +0x92 and +0x94. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80102280(StgRec *rec) {
    StgFx *fx;
    s16 *yaw;
    u32 flags;
    u8 life; /* unsigned copy of the s8 f0C: the compare is sltiu, not slti (matching form) */
    s32 frame_pad[6]; /* unused: the original frame is larger (matching form) */

    flags = rec->f9C;
    if (flags & 0x20000000) {
        yaw = &((PL_WORK *)D_800B51B0)->rot.y;
        /* a pointer to the yaw: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        rec->f44 = (-rsin(*yaw) * 0x20) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (-rcos(*yaw) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0;
        goto step;
    }
    if (rec->state != 0) {
        if (!(flags & 0x1C000000)) {
            goto step;
        }
        goto hit;
    }
    if (flags & 0x1A000000) {
        goto hit;
    }
step:
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
hit:
            rec->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                func_80102D70(rec, fx);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        *((u8 *)rec + 0x96) = D_80117564[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80117566[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_8011754C[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011754E[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    func_80102C7C(rec);
    func_80030150((s32 *)&((StgMove *)rec)->fix2, (s16 *)&((StgMove *)rec)->pos2);
    func_80030150((s32 *)&((StgMove *)rec)->fix, (s16 *)&((StgMove *)rec)->pos);
    if ((func_801029E0(rec) << 0x10) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
    life = rec->f0C;
    if (life >= 0x96U) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = life + 1;
    }
    /* store order kept for the match: the scheduler places the loads of pos.y and pos.z by it */
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    rec->pad75[1] = 0;
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102280);
#endif


/* Sets f88 = 0x3D48000E and f8C = 0x2C808080; copies the halfwords at +0x1E, +0x22, +0x26 into pos and into the
 * halfwords at +0x90/+0x92/+0x94. The bytes at +0x96/+0x97 come from D_80117564/D_80117566 when mask 0x80 of f03
 * is set, else from D_8011754C/D_8011754E, indexed by (s8)f0F * 2; the halfword at +0x98 = 0x20. fx =
 * func_80031618(); when non-NULL calls func_80102D70(rec, fx). Then f00 = 0 and func_800318D8(rec). */
void func_801024F4(StgRec *arg0) {
    s32 x, y, z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions func_80102088, func_80102894, Stg_state_tint_step (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original frame is 16 bytes larger (matching form) */

    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 48 lines (268 -> 276 B) */
        *((u8 *)arg0 + 0x96) = D_80117564[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80117566[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_8011754C[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_8011754E[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        func_80102D70(arg0, fx);
    }
    arg0->f00 = 0;
    func_800318D8((u8 *)arg0);
}

/* Reads and clears the hit word f9C. With bit 0x20000000 set it takes f44/f46/f48 from the player's yaw (rsin/rcos, f46 = -0x1000), sets
 * state = 1, f08 = 1, f4C = 0, f4E = 0x200 and f50 = 0. A hit is any of bits 0x1C000000 (state non-zero) or 0x1A000000 (state 0), or f0D
 * having reached 0x1E; it calls func_80031618, passes its result (if any) to func_80102D70, sets f00 = 0 and releases the record with
 * func_800318D8. Otherwise, when the word at +0x44 (f44, f46) or f48 is non-zero it stores bytes at +0x96 and +0x97 from tables indexed by f0F (which pair
 * depends on bit 7 of f03); it copies fix and pos to fix2 and pos2, calls func_80102C7C, func_80030150 (on both copies) and func_801029E0,
 * stores pos.x, pos.y - 0x10 and pos.z at +0x90, +0x92 and +0x94, and while f0D is below 0x1E toggles f8C between 0x2C808080 and 0x2CFFFFFF
 * (for every value of f0D from 0xF, for odd values before that) and adds 1 to f0D. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80102600(StgRec *rec) {
    StgFx *fx;
    s16 *yaw;
    u32 flags;
    s32 life;
    s16 mask; /* halfword mask: the original sign-extends it (sll/sra 16) before the AND (matching form) */
    s32 hitmask;
    s32 frame_pad[4]; /* unused: the original frame is 16 bytes larger (matching form) */

    flags = rec->f9C;
    if (flags & 0x20000000) {
        yaw = &((PL_WORK *)D_800B51B0)->rot.y;
        /* a pointer to the yaw: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        rec->f44 = (-rsin(*yaw) * 0x20) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (-rcos(*yaw) * 0x20) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->f4C = 0;
        rec->f4E = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
        goto step;
    }
    /* The hit test is shared by both masks and the state == 0 mask sits out of line after it (matching form: an if/else or a ternary
     * compiles to a different block layout). */
    if (rec->state == 0) {
        goto mask_low;
    }
    hitmask = 0x1C000000;
test_hit:
    if (flags & hitmask) {
        rec->f9C = 0;
        goto hit;
    }
    goto step;
mask_low:
    hitmask = 0x1A000000;
    goto test_hit;
step:
    rec->f9C = 0;
    if (*(s32 *)((u8 *)rec + 0x44) != 0 || rec->f48 != 0) { /* PS1-layout: a word over f44 and f46 */
        if (rec->f03 & 0x80) {
            *((u8 *)rec + 0x96) = D_80117564[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_80117566[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        } else {
            *((u8 *)rec + 0x96) = D_8011754C[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_8011754E[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    func_80102C7C(rec);
    func_80030150((s32 *)&((StgMove *)rec)->fix2, (s16 *)&((StgMove *)rec)->pos2);
    func_80030150((s32 *)&((StgMove *)rec)->fix, (s16 *)&((StgMove *)rec)->pos);
    func_801029E0(rec);
    /* store order and the late read of f0D are kept for the match: the scheduler places the loads by them */
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    life = rec->f0D;
    if (life < 0x1E) {
        mask = -1;
        if (life < 0xF) {
            mask = 1;
        }
        if (life & mask) {
            if (*(u8 *)&rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = (u8)rec->f0D + 1;
        return;
    }
hit:
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        func_80102D70(rec, fx);
    }
    rec->f00 = 0;
    func_800318D8((u8 *)rec);
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102600);
#endif

/* Sets f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0 and pad75[1] = 0, calls func_80030150(&fix, &pos); the
 * halfwords at +0x90/+0x92/+0x94 = pos.x, pos.y - 0x10, pos.z; fix2 = fix, pos2 = pos. The bytes at +0x96/+0x97
 * come from the D_8011754C or D_80117564 tables as in func_801024F4 (by mask 0x80 of f03), the halfword at +0x98 =
 * 0x20, and f00 |= 2. */
void func_80102894(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    /* unused frame slot shared with the sibling functions func_80102088, func_801024F4, Stg_state_tint_step (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original frame is larger (matching form) */

    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->f7C = 0;
    arg0->pad75[1] = 0;
    func_80030150((s32 *)&m->fix, (s16 *)&m->pos); /* kept as written: reread `m->fix` x2 cached in a local changes 31 lines (332 -> 364 B) */
    *(u16 *)((u8 *)arg0 + 0x90) = m->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = m->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = m->pos.z; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 31 lines (332 -> 336 B) */
        *((u8 *)arg0 + 0x96) = D_80117564[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80117566[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_8011754C[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_8011754E[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 func_8004B414(u8 *);
extern s8 Game_stage[];
void func_80102DC8(StgRec *, StgFx *);
/* hit = func_8004B414(rec). When hit is nonzero: with mask 0x1000 set, if |f46| <= 0xA00 sets ret = 1 and zeroes
 * f44, f46, f48, f4C, f4E, f50, else f46 = (|f46 * 0xA0|) >> 8 (stored to the s16) and f44, f48 >>= 1; then, still
 * in the mask 0x1000 case, for Game_stage[0] == 0xB and pos.y == -1 calls func_80031930(rec), func_8001A050(0x102,
 * &pos), allocates fx with func_80031618, copies the StgBlk52 at +0x88 into fx+0x14 when fx is non-NULL and calls
 * func_80102DC8(rec, fx) either way; otherwise calls func_8001A050(0xB3, &pos) and allocates an fx (kind 1, f2
 * 0x83, f3 0, same block copy when non-NULL). Without mask 0x1000: func_8001A050(0xB3) unless that stage/pos.y
 * case holds, then the same fx fill. Last, for any nonzero hit, func_8004AC8C(rec+0x44, hit). Returns ret. */
s32 func_801029E0(StgRec *arg0) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)arg0);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (arg0->f46 >= 0 ? arg0->f46 <= 0xA00 : -arg0->f46 <= 0xA00) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                s32 t = arg0->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                arg0->f46 = r;
                arg0->f44 = arg0->f44 >> 1;
                arg0->f48 = arg0->f48 >> 1;
            }
            if (Game_stage[0] == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_80102DC8(arg0, fx);
            } else {
                func_8001A050(0xB3, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == 0xB && arg0->pos.y == -1)) {
                func_8001A050(0xB3, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)arg0 + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Adds f4C/f4E/f50 to f44/f46/f48, clamps each to -0x6000..0x6000, adds each shifted left 8 to the words f1C/f20/f24 and stores pos
 * back to itself. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a field stored back to itself, the loads and stores the original has (devicelint D2; the plain form is 8-24 B short and the farm permuter's best is not a match); kept as the PC body. Its byte identity at commit 3098d7978 is the equivalence proof (no functest). */
void func_80102C7C(StgRec *rec) {
    rec->f44 += rec->f4C;
    rec->f46 += rec->f4E;
    rec->f48 += rec->f50;
    if (rec->f44 < -0x6000) {
        rec->f44 = -0x6000;
    } else if (rec->f44 > 0x6000) {
        rec->f44 = 0x6000;
    }
    if (rec->f46 < -0x6000) {
        rec->f46 = -0x6000;
    } else if (rec->f46 > 0x6000) {
        rec->f46 = 0x6000;
    }
    if (rec->f48 < -0x6000) {
        rec->f48 = -0x6000;
    } else if (rec->f48 > 0x6000) {
        rec->f48 = 0x6000;
    }
    rec->f1C += (u32)rec->f44 << 8;
    rec->f20 += (u32)rec->f46 << 8;
    rec->f24 += (u32)rec->f48 << 8;
    rec->pos.x = rec->pos.x;
    rec->pos.y = rec->pos.y;
    rec->pos.z = rec->pos.z;
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80102C7C);
#endif

/* Sets fx kind = 5, f2 = 0x80, f3 = 0x42 when rec state is 0 else 2, and copies rec pos into fx f38. */
void func_80102D70(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

/* Sets fx kind = 1, f2 = 0x19, f3 = 0 and copies rec pos into fx f38. */
void func_80102DC8(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_80117590[];

/* Runs the state handler of a stage record: calls the function that the table D_80117590 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80102E04(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117590[obj->f08])(obj);
}

s32 func_80030254(u8 *, StgRec *);
s32 func_80049C24(u8 *);

/* Sets f88 = 0x3D08000E, f8C = 0x2C808080, f10 = 0, f78 = 0, f00 |= 0x22; copies the halfwords at +0x1E, +0x22,
 * +0x26 into pos and the halfwords at +0x90/+0x92/+0x94; fix2 = fix, pos2 = pos; the bytes at +0x96/+0x97 =
 * 0xE0/0x20, the +0x98 halfword = 0x20, f0D = 0x14, the +0x9A halfword = 0. Switch on f03: case 3 sets +0x98 =
 * 0x30, f8C = 0x2C8080FF, f0D = 0x28 and falls into case 0, which sets f08 = 1, f09 = 0, state = 0, f0B = 0x78,
 * f0E = 0, f44/f48 from -rsin/-rcos(f64) * 9 >> 10, f46 = (pl->f3EA - pos.y) / ((func_80030254(rec, pl) + 0x24) /
 * 36), f4C/f4E/f50 = 0. Case 1: f08 = 2, f0B = 0x3C, f44 = 0x200, f46/f48/f4C/f4E/f50/f54/f58 = 0, f56 = (u16)f64.
 * Case 2: f08 = 3, f0B = 0x3C, f44 = (s32)((u32)(u8)f0C << 24) >> 20 (the signed low byte of f0C times 16), the others
 * zeroed as in case 1, f56 = (u16)f64. After
 * the switch: func_800318D8(rec) when func_80049C24(rec) is nonzero; always f9C = 0 and func_8001A050(0x1AF,
 * &pos). */
void func_80102E40(StgRec *arg0) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    arg0->f88 = 0x3D08000E;
    arg0->f8C = 0x2C808080;
    arg0->f10 = 0;
    arg0->f78 = 0;
    arg0->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    mode = arg0->f03;
    *((u8 *)arg0 + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f0D = 0x14;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)arg0 + 0x98) = 0x30; /* PS1-layout */
        arg0->f8C = 0x2C8080FF;
        arg0->f0D = 0x28;
        /* fallthrough */
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0x78;
        arg0->f0E = 0;
        arg0->f44 = (u32)(-rsin(arg0->f64) * 9) >> 10;
        arg0->f46 = (pl->f3EA - arg0->pos.y) / ((func_80030254((u8 *)arg0, (StgRec *)pl) + 0x24) / 36);
        arg0->f48 = (u32)(-rcos(arg0->f64) * 9) >> 10;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        break;
    case 1:
        arg0->f08 = 2;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f56 = (u16)arg0->f64;
        break;
    case 2:
        arg0->f08 = 3;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f44 = (s32)((u32)(u8)arg0->f0C << 24) >> 20;
        arg0->f56 = (u16)arg0->f64;
        break;
    }
    if (func_80049C24((u8 *)arg0) != 0) {
        func_800318D8((u8 *)arg0);
    }
    arg0->f9C = 0;
    func_8001A050(0x1AF, &arg0->pos);
}

extern u8 D_801175A4[8];
extern u8 D_801175A5[7]; /* PS1-layout: the same 8-byte table as D_801175A4, from its element 1 (the state is 0, 2, 4 or 6, so the index stays inside it) */

void func_8010310C(StgRec *arg0) {
    StgFx *fx;
    s32 next;

    /* word by word, not a struct copy: a struct copy shares the address of fix with the call below and moves its argument set-up */
    ((StgMove *)arg0)->fix2.x = ((StgMove *)arg0)->fix.x;
    ((StgMove *)arg0)->fix2.y = ((StgMove *)arg0)->fix.y;
    ((StgMove *)arg0)->fix2.z = ((StgMove *)arg0)->fix.z;
    ((StgMove *)arg0)->fix2.w = ((StgMove *)arg0)->fix.w;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B -= 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        /* the value set in each arm: one expression with a later override takes another register */
        if (arg0->state == 6) {
            next = 0;
        } else {
            next = arg0->state + 2;
        }
        arg0->state = next;
        *((u8 *)arg0 + 0x96) = D_801175A4[(u8)next]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_801175A5[arg0->state]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
        ((StgMove *)arg0)->fix.x += (u32)(arg0->f44 + arg0->f4C) << 16;
        ((StgMove *)arg0)->fix.y += (u32)arg0->f46 << 16;
        ((StgMove *)arg0)->fix.z += (u32)(arg0->f48 + arg0->f50) << 16;
        func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&((StgMove *)arg0)->pos);
        if (*(s8 *)&arg0->f0E == 0 || (arg0->f0E -= 1, *(s8 *)&arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
                fx->f1E = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
                fx->f20 = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
                arg0->f0E = 2;
            }
        }
        *(u16 *)((u8 *)arg0 + 0x90) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = ((StgMove *)arg0)->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = ((StgMove *)arg0)->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *((u8 *)arg0 + 0x96) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x40; /* PS1-layout */
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&((StgMove *)arg0)->pos, *(u16 *)((u8 *)arg0 + 0x98 /* PS1-layout */) + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* Sets fix2 = fix, pos2 = pos and f0B -= 1. When f0B is then 0, calls func_800318D8(rec); otherwise: state = 0 if
 * it was 6 else state + 2, the bytes at +0x96/+0x97 = D_801175A4/D_801175A5[state], the +0x9A halfword = (+0x9A +
 * 8) & 0x3F, func_8002FEA4(rec, f44, f46, f48); when (s8)f0E is 0, or becomes 0 after f0E -= 1, allocates an StgFx
 * (kind 1, f2 0xF, f3 4, f0C = 0, f1C/f1E/f20 from the halfwords at +0x90/+0x92/+0x94) and, only when it is
 * non-NULL, sets f0E = 2; then copies pos.x/y/z into +0x90/+0x92/+0x94. Whichever branch ran: when
 * func_80049C24(rec) is nonzero or f9C has mask 0x02000000, f08 = 4 with +0x96 = 0 and +0x97 = 0x40; else when
 * mask 0x01 of f00 is set, calls func_800341BC(&pos, (+0x98 halfword) + 0x10, 0, 0xA000, f01, rec+0x9C, f0D |
 * 0x08000000, 0, 0x80). Always f9C = 0. */
void func_80103368(StgRec *arg0) {
    StgFx *fx;
    s32 next;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B -= 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        /* the value set in each arm: one expression with a later override takes another register */
        if (arg0->state == 6) {
            next = 0;
        } else {
            next = arg0->state + 2;
        }
        arg0->state = next;
        *((u8 *)arg0 + 0x96) = D_801175A4[(u8)next]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_801175A5[arg0->state]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        if (*(s8 *)&arg0->f0E == 0 || (arg0->f0E -= 1, *(s8 *)&arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
                fx->f1E = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
                fx->f20 = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
                arg0->f0E = 2;
            }
        }
        *(u16 *)((u8 *)arg0 + 0x90) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = ((StgMove *)arg0)->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = ((StgMove *)arg0)->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *((u8 *)arg0 + 0x96) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x40; /* PS1-layout */
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&((StgMove *)arg0)->pos, *(u16 *)((u8 *)arg0 + 0x98 /* PS1-layout */) + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* Same body as func_80103368: sets fix2 = fix, pos2 = pos and f0B -= 1. When f0B is then 0, calls
 * func_800318D8(rec); otherwise: state = 0 if it was 6 else state + 2, the bytes at +0x96/+0x97 =
 * D_801175A4/D_801175A5[state], the +0x9A halfword = (+0x9A + 8) & 0x3F, func_8002FEA4(rec, f44, f46, f48); when
 * (s8)f0E is 0, or becomes 0 after f0E -= 1, allocates an StgFx (kind 1, f2 0xF, f3 4, f0C = 0, f1C/f1E/f20 from
 * the halfwords at +0x90/+0x92/+0x94) and, only when it is non-NULL, sets f0E = 2; then copies pos.x/y/z into
 * +0x90/+0x92/+0x94. Whichever branch ran: when func_80049C24(rec) is nonzero or f9C has mask 0x02000000, f08 = 4
 * with +0x96 = 0 and +0x97 = 0x40; else when mask 0x01 of f00 is set, calls func_800341BC(&pos, (+0x98 halfword) +
 * 0x10, 0, 0xA000, f01, rec+0x9C, f0D | 0x08000000, 0, 0x80). Always f9C = 0. */
void func_80103580(StgRec *arg0) {
    StgFx *fx;
    s32 next;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B -= 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        /* the value set in each arm: one expression with a later override takes another register */
        if (arg0->state == 6) {
            next = 0;
        } else {
            next = arg0->state + 2;
        }
        arg0->state = next;
        *((u8 *)arg0 + 0x96) = D_801175A4[(u8)next]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_801175A5[arg0->state]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        if (*(s8 *)&arg0->f0E == 0 || (arg0->f0E -= 1, *(s8 *)&arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
                fx->f1E = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
                fx->f20 = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
                arg0->f0E = 2;
            }
        }
        *(u16 *)((u8 *)arg0 + 0x90) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = ((StgMove *)arg0)->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = ((StgMove *)arg0)->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *((u8 *)arg0 + 0x96) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x40; /* PS1-layout */
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&((StgMove *)arg0)->pos, *(u16 *)((u8 *)arg0 + 0x98 /* PS1-layout */) + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80103798(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_801175AC[];

/* Runs the state handler of a stage record: calls the function that the table D_801175AC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801037B8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801175AC[obj->f08])(obj);
}

extern u8 D_801175B8[];
void func_80103A4C(StgRec *);
/* Zeroes f54, f58, f48, f46, f44, f50, f4E, f4C and sets f00 |= 6; calls func_8002F9C4(rec, NULL) and
 * func_80036478(rec+0xD8, 9, -0x60). Sets f78 = PS1_A(&D_801175B8), f74 = 0, clears the byte at +0xCC, fE8, the
 * words at +0xEC, fF8 and +0xFC and the halfword at +0x108; f08 = 1, f09 = 0, state = 0, f0B = 0; then calls
 * func_80103A4C(rec). */
void func_801037F4(StgRec *arg0) {
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    func_80036478((u8 *)arg0 + 0xD8, 9, -0x60);
    arg0->f78 = (s32)PS1_A(&D_801175B8);
    arg0->f74 = 0;
    *(u8 *)((u8 *)arg0 + 0xCC) = 0; /* PS1-layout */
    arg0->fE8 = 0;
    *(u32 *)((u8 *)arg0 + 0xEC) = 0; /* PS1-layout */
    arg0->fF8 = 0;
    *(u32 *)((u8 *)arg0 + 0xFC) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x108) = 0; /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    func_80103A4C(arg0);
}

s32 func_8003648C(void *, u8 *);
void func_80103B44(StgRec *);
extern u32 D_801175C4[];
extern u16 D_801175E0[];
void func_80103C20(StgRec *);
void func_80103D2C(StgRec *);

/* Sets pos2 = pos, fix2 = fix, rot2 = rot, fB4 = 0x808080 and pad75[0] = f74; calls func_80103B44(rec) and sets
 * fE8 = func_8003648C(rec+0xD8, rec); calls D_801175C4[f09](rec). When f08 != 2: copies pos to +0xAC, adds a
 * D_801175E0 entry (index from the post-incremented low byte of fCC, masked 0x1F) to fAE, builds a
 * RotMatrixYXZ(&rot, rec+0x8C) and ScaleMatrix(0x200, 0x200, 0x200), calls func_80103C20(rec), func_80103D2C(rec)
 * unless f09 is 6, and func_8002C8CC(rec, 0x28, 0x200, 0) when mask 0x02 of f00 is set. */
void func_801038A0(StgRec *arg0) {
    VECTOR scale;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fB4 = 0x808080;
    arg0->pad75[0] = arg0->f74;
    func_80103B44(arg0);
    arg0->fE8 = func_8003648C((u8 *)arg0 + 0xD8 /* PS1-layout */, (u8 *)arg0);
    PS1_FN(StgFn, D_801175C4[arg0->f09])(arg0);
    if (arg0->f08 != 2) {
        *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
        arg0->fAE = arg0->fAE + D_801175E0[(*(u8 *)&arg0->fCC)++];
        *(u8 *)&arg0->fCC = *(u8 *)&arg0->fCC & 0x1F;
        RotMatrixYXZ((SVECTOR *)&((StgMove *)arg0)->rot, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
        scale.vx = 0x200;
        scale.vy = 0x200;
        scale.vz = 0x200;
        ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */, &scale);
        func_80103C20(arg0);
        if (arg0->f09 != 6) {
            func_80103D2C(arg0);
        }
        if (arg0->f00 & 2) {
            func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
        }
    }
}

extern u16 D_80117620[];

/* When (rand() & 0xF) < 0xE: sets the byte at +0xCD to rand() & 1, f44 = 0x64, f46 = 0, f4E = 0, f09 = 0 and the
 * +0xCE halfword to D_80117620[rand() & 7]; otherwise f09 = 2 and the +0xD0 halfword = D_80117620[rand() & 7].
 * Always sets state = 0 and calls func_801038A0(rec). */
void func_80103A4C(StgRec *arg0) {
    u16 temp_v0;
    u16 temp_v1;

    if ((rand() & 0xF) < 0xE) {
        *(u8 *)((u8 *)arg0 + 0xCD) /* PS1-layout */ = (u8)(rand() & 1);
        arg0->f44 = 0x64;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v0 = D_80117620[rand() & 7];
        *(u8 *)((u8 *)arg0 + 0x9) /* PS1-layout */ = 0;
        *(u16 *)((u8 *)arg0 + 0xCE) /* PS1-layout */ = temp_v0;
    } else {
        temp_v1 = D_80117620[rand() & 7];
        *(u8 *)((u8 *)arg0 + 0x9) /* PS1-layout */ = 2;
        *(u16 *)((u8 *)arg0 + 0xD0) /* PS1-layout */ = temp_v1;
    }
    *(u8 *)((u8 *)arg0 + 0xA) /* PS1-layout */ = 0;
    func_801038A0(arg0);
}

/* When the word at +0xE8 is nonzero: f54 = 0x40, f44 = 0xC8, the +0x10A halfword = 0x20, the +0xD2 halfword =
 * 0x5A, f46 = 0, f4E = 0, f09 = 4, state = 0. */
void func_80103AFC(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0xE8) != 0) { /* PS1-layout */
        arg0->f54 = 0x40;
        arg0->f44 = 0xC8;
        *(s16 *)((u8 *)arg0 + 0x10A) = 0x20; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0xD2) = 0x5A; /* PS1-layout */
        arg0->f46 = 0;
        arg0->f4E = 0;
        arg0->f09 = 4;
        arg0->state = 0;
    }
}


/* The same function as st0e's func_80106380 (identical asm: tools/families.py).
 * The same function as st09's func_80116104 (identical asm: tools/families.py). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80103B44(StgRec *rec) {
    s32 facing;
    u8 *sub = (u8 *)rec + 0xCC; /* PS1-layout */

    if ((rec->f09 != 6) && (rec->fF8 & 0x38000000)) {
        *(u16 *)((u8 *)rec + 0x108) = 0; /* PS1-layout */
        facing = func_80031F84(&rec->pos, (u8 *)rec + 0x100 /* PS1-layout: the bearing record the callee reads */, rec->f56, 0);
        if (facing & 0xFFFF0000) {
            rec->f56 = (facing + 0x800) & 0xFFF;
        } else {
            rec->f56 = facing;
        }
        rec->f44 = 0x80; /* store order kept for the match: f44 first loads the 0x80 register before the -0x300 one */
        rec->f46 = -0x300;
        rec->f4E = 0x80;
        *(s16 *)(sub + 8) = 8; /* PS1-layout */
        rec->f74 = 1;
        func_8002FEA4((u8 *)rec, (s32) rec->f44, (s32) rec->f46, (s32) rec->f48);
        rec->f09 = 6;
        rec->state = 0;
        rec->f46 = (u16) rec->f46 + (u16) rec->f4E;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103B44);
#endif

/* Saves the halfword at +0x54 and zeroes it, clears the flag word at +0xEC and ORs 1 into it when func_8004B414 returns any of the 0xF00
 * bits. When byte +0x74 is 0 it reads func_80048E6C. If that height differs from the s16 at +0x2E, then with byte +0x75 equal to 0 pos and
 * fix are restored from pos2 and fix2 and 4 is ORed into the flag word; if it is equal, the height is stored in pos.y and (<< 16) in the
 * word at +0x38. In that +0x74 == 0 case it ORs 2 into the flag word. It then restores the halfword at +0x54. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80103C20(StgRec *rec) {
    StgMove *m;
    u16 saved_f54;
    u8 *blkCC;
    s32 ground_y;

    saved_f54 = *(u16 *)((u8 *)rec + 0x54) /* PS1-layout */;
    *(u16 *)((u8 *)rec + 0x54) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)rec + 0xEC) /* PS1-layout */ = 0;
    blkCC = (u8 *)rec + 0xCC; /* PS1-layout */
    if (func_8004B414((u8 *)rec) & 0xF00) {
        *(u32 *)((u8 *)rec + 0xEC) /* PS1-layout */ |= 1;
    }
    if (*(s8 *)((u8 *)rec + 0x74) /* PS1-layout */ == 0) {
        ground_y = func_80048E6C((u8 *)rec);
        if (ground_y != *(s16 *)((u8 *)rec + 0x2E) /* PS1-layout */) {
            if (*(s8 *)((u8 *)rec + 0x75) /* PS1-layout */ == 0) {
                m = (StgMove *)rec;
                m->pos = m->pos2;
                m->fix = m->fix2;
                *(u32 *)((u8 *)rec + 0xEC) /* PS1-layout */ |= 4;
            }
        } else {
            rec->pos.y = (s16)ground_y;
            *(u32 *)((u8 *)rec + 0x38) /* PS1-layout */ = (u32)ground_y << 0x10;
        }
        *(u32 *)(blkCC + 0x20) /* PS1-layout */ |= 2;
    }
    *(u16 *)((u8 *)rec + 0x54) /* PS1-layout */ = saved_f54;
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_80103C20);
#endif


/* Sets fF8 = 0, copies the 8 bytes of pos to +0xF0 and subtracts 0x28 from the halfword at +0xF2, then calls
 * func_800341BC(rec+0xF0, 0x28, 0, 0x8000, f01, rec+0xF8, (u16 at +0x108) | 0x04080000, 0x800000, 0). */
void func_80103D2C(StgRec *arg0) {
    arg0->fF8 = 0;
    *(StgPos *)((u8 *)arg0 + 0xF0) = ((StgMove *)arg0)->pos; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0xF2) -= 0x28; /* PS1-layout */
    func_800341BC((u8 *)arg0 + 0xF0, 0x28, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xF8, *(u16 *)((u8 *)arg0 + 0x108) | 0x04080000, 0x800000, 0); /* PS1-layout */
}

void func_80103DF4(StgRec *arg0);
void func_80103E30(StgRec *);

/* Calls func_80103DF4(rec) when state is 0, else func_80103E30(rec). */
void func_80103DB4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80103DF4(arg0);
    } else {
        func_80103E30(arg0);
    }
}

/* When f54 is 0xC0 increments state; otherwise adds 0x20 to f54. */
void func_80103DF4(StgRec *arg0) {
    s16 temp_v1;

    temp_v1 = arg0->f54;
    if (temp_v1 == 0xC0) {
        arg0->state += 1;
        return;
    }
    arg0->f54 = temp_v1 + 0x20;
}

s32 func_80103EFC(StgRec *arg0);
void func_80103F4C(StgRec *arg0);
void func_80103FAC(StgRec *arg0);

/* When func_80103EFC(rec) is 0, decrements the +0xCE halfword; when it reaches 0 calls func_80103A4C(rec) and
 * returns. Otherwise, when (rand() & 0xF) >= 0xA, adds 0x40 to f56 if the s8 at +0xCD is nonzero (else subtracts
 * 0x40) and masks f56 with 0xFFF. Then func_8002FEA4 and func_80103AFC(rec). */
void func_80103E30(StgRec *arg0) {
    u16 cnt;

    if (func_80103EFC(arg0) == 0) {
        cnt = *(u16 *)((u8 *)arg0 + 0xCE) /* PS1-layout */;
        cnt = (u16)(cnt - 1);
        *(u16 *)((u8 *)arg0 + 0xCE) /* PS1-layout */ = cnt;
        if (cnt == 0) {
            func_80103A4C(arg0);
            return;
        }
        if ((rand() & 0xF) >= 0xA) {
            if (*(s8 *)((u8 *)arg0 + 0xCD) /* PS1-layout */ != 0) {
                arg0->f56 = (s16)(arg0->f56 + 0x40);
            } else {
                arg0->f56 = (s16)(arg0->f56 - 0x40);
            }
            arg0->f56 = (s16)(arg0->f56 & 0xFFF);
        }
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        func_80103AFC(arg0);
    }
}

/* Returns 1 after func_80103F4C(rec) when mask 0x1 of fEC is set; else returns -1 after func_80103FAC(rec) when
 * mask 0x4 is set; else 0. */
s32 func_80103EFC(StgRec *arg0) {
    u32 flags = arg0->fEC;

    if (flags & 1) {
        func_80103F4C(arg0);
        return 1;
    }
    if (flags & 4) {
        func_80103FAC(arg0);
        return -1;
    }
    return 0;
}

/* Four words (0x34..0x43 of the record, 0x1C..0x2B). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
/* Copies pos2 to pos (via the 16 bytes at +0x34 to +0x1C), sets f09 = 1 and state = 0, and sets the +0xD6 halfword
 * to (f56 + 0x800) & 0xFFF. */
void func_80103F4C(StgRec *arg0) {
    arg0->pos = ((StgMove *)arg0)->pos2;
    *(StgQuad *)((u8 *)arg0 + 0x1C) = *(StgQuad *)((u8 *)arg0 + 0x34); /* PS1-layout */
    arg0->f09 = 1;
    arg0->state = 0;
    *(s16 *)((u8 *)arg0 + 0xD6) = (s16)(((u16)arg0->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

extern u32 D_80098928;

/* Sets f44 = 0x180, f46 = -0x200, f4E = 0x50, f54 = 0xE80; calls func_8001A050(0x15C, rec+0x14), sets f74 = 1,
 * calls func_8002FEA4 and adds (u16)f4E to f46. Then reads the state byte of the record at PS1_P(u32,
 * D_80098928)[f02], sets f09 = 5, state = 0 and the +0x108 halfword to that byte. */
void func_80103FAC(StgRec *arg0) {
    u8 st;

    arg0->f44 = 0x180;
    arg0->f46 = -0x200;
    arg0->f4E = 0x50;
    arg0->f54 = 0xE80;
    func_8001A050(0x15C, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
    arg0->f74 = 1;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    arg0->f46 = (u16)arg0->f46 + (u16)arg0->f4E;
    st = PS1_P(StgRec, PS1_P(u32, D_80098928)[arg0->f02])->state;
    arg0->f09 = 5;
    arg0->state = 0;
    *(u16 *)((u8 *)arg0 + 0x108) = st; /* PS1-layout */
}

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010405C(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0xCC; /* PS1-layout; the original keeps arg0 + 0xCC in a register and reads +0xA (= 0xD6) through it; two reads from arg0 + 0xD6 do not match */

    if (arg0->f56 == *(s16 *)((u8 *)arg0 + 0xD6) /* PS1-layout */) {
        func_80103A4C(arg0);
        return;
    }
    if (arg0->f54 != 0) {
        if (arg0->f54 >= 0x800) {
            arg0->f54 += 0x20;
        } else {
            arg0->f54 -= 0x20;
        }
        arg0->f54 &= 0xFFF;
    }
    if (*(s16 *)(sub + 0xA) /* PS1-layout: record +0xD6 */ < arg0->f56) {
        arg0->f56 -= 0x40;
    } else {
        arg0->f56 += 0x40;
    }
    arg0->f56 &= 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text", func_8010405C);
#endif

/* When f54 is nonzero: f54 += 0x20 if f54 >= 0x800, else f54 -= 0x20, then f54 &= 0xFFF. When the low halfword of
 * the word at +0xD0 is 0, calls func_80103A4C(rec) and returns; else decrements it, and calls func_80103AFC(rec)
 * when f09 is 2. */
void func_80104104(StgRec *arg0) {
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */

    if (arg0->f54 != 0) {
        if (arg0->f54 >= 0x800) {
            arg0->f54 += 0x20;
        } else {
            arg0->f54 -= 0x20;
        }
        arg0->f54 &= 0xFFF;
    }
    if (*(u16 *)&sub->f04 == 0) { /* PS1-layout: the low halfword of the word at +0xD0 is the counter */
        func_80103A4C(arg0);
        return;
    }
    *(u16 *)&sub->f04 = *(u16 *)&sub->f04 - 1;
    if (arg0->f09 == 2) {
        func_80103AFC(arg0);
    }
}

void func_801041CC(StgRec *);
void func_80104240(StgRec *arg0);

/* Calls func_801041CC(rec) when state is 0, else func_80104240(rec). */
void func_8010418C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_801041CC(arg0);
    } else {
        func_80104240(arg0);
    }
}

/* r = func_80031BEC(&pos, D_800B51C4, f56, 0x80). When (r << 16) is nonzero, f56 = (f56 + r) & 0xFFF; otherwise
 * state += 1. */
void func_801041CC(StgRec *arg0) {
    s32 temp_v0;

    temp_v0 = func_80031BEC((SVECTOR *) &arg0->pos, (SVECTOR *) D_800B51C4, arg0->f56, 0x80);
    if (((u32)temp_v0 << 0x10) != 0) {
        arg0->f56 = ((u16) arg0->f56 + temp_v0) & 0xFFF;
        return;
    }
    arg0->state += 1;
}

/* Does nothing unless func_80103EFC(rec) is 0. Then f54 = (u16)f54 + the +0x10A halfword; at f54 == 0x40 sets
 * +0x10A = 0x20, at f54 == 0x180 sets +0x10A = -0x20. When the +0xD2 halfword is nonzero: decrements it, calls
 * func_8002FEA4, and tests func_80031DCC(rec+0x1C, f56, 0x400, &pl->fix, D_800B5206[0], 0x800): a nonzero result
 * calls func_80103FAC(rec) only when (u32)f80 <= 0x9C40; a zero result with (u32)f80 > 0x3D08F falls to the same
 * code as a zero +0xD2 halfword, which sets the +0xD0 halfword = 0x1E, f09 = 3, state = 0. */
void func_80104240(StgRec *arg0) {
    s16 temp_v0;
    u16 temp_v0_2;
    u8 *pl = D_800B51B0; /* PS1-layout: Player_work base, kept across the calls */

    if (func_80103EFC(arg0) == 0) {
        temp_v0 = (u16) arg0->f54 + *(u16 *)((u8 *)arg0 + 0x10A); /* PS1-layout */
        arg0->f54 = temp_v0;
        if (temp_v0 == 0x40) {
            *(u16 *)((u8 *)arg0 + 0x10A) = 0x20; /* PS1-layout */
        }
        if (arg0->f54 == 0x180) {
            *(s16 *)((u8 *)arg0 + 0x10A) = -0x20; /* PS1-layout */
        }
        temp_v0_2 = *(u16 *)((u8 *)arg0 + 0xD2); /* PS1-layout */
        if (temp_v0_2 != 0) {
            temp_v0_2 = (u16) (temp_v0_2 - 1);
            *(u16 *)((u8 *)arg0 + 0xD2) = temp_v0_2; /* PS1-layout */
            func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
            if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&((PL_WORK *)pl)->fix, (s32) D_800B5206[0], 0x800) != 0) {
                if ((u32) arg0->f80 <= 0x9C40U) {
                    func_80103FAC(arg0);
                }
            } else if ((u32) arg0->f80 > 0x3D08FU) {
                goto block_10;
            }
        } else {
block_10:
            *(u16 *)((u8 *)arg0 + 0xD0) = 0x1E; /* PS1-layout */
            arg0->f09 = 3;
            arg0->state = 0;
        }
    }
}

void func_801043A8(StgRec *);
void func_80104470(StgRec *);

/* Calls func_801043A8(rec) when state is 0, else func_80104470(rec). */
void func_80104368(StgRec *arg0) {
    if (arg0->state == 0) {
        func_801043A8(arg0);
    } else {
        func_80104470(arg0);
    }
}

/* Sets f44 = 0 when mask 0x1 of the word at +0xEC is set. When (s8)f74 is 0: +0xD0 = 0x1E, +0x108 = 0, f09 = 3,
 * state = 0 and returns. Else when fF8 has mask 0x02000000: +0x108 = 0, f56 = (f56 + 0x800) & 0xFFF, state += 1
 * and returns. Otherwise calls func_8002FEA4 and adds (u16)f4E to f46. */
void func_801043A8(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0xEC) & 1) { /* PS1-layout */
        arg0->f44 = 0;
    }
    if ((s8) arg0->f74 == 0) {
        *(s16 *)((u8 *)arg0 + 0xD0) = 0x1E; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x108) = 0; /* PS1-layout */
        arg0->f09 = 3;
        arg0->state = 0;
        return;
    }
    if (arg0->fF8 & 0x02000000) {
        u8 st = arg0->state + 1;
        *(u16 *)((u8 *)arg0 + 0x108) = 0; /* PS1-layout */
        arg0->f56 = ((u16) arg0->f56 + 0x800) & 0xFFF;
        arg0->state = st;
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

/* Sets f44 = 0 when mask 0x1 of the word at +0xEC is set. When (s8)f74 is 0: +0xD0 = 0x1E, f09 = 3, state = 0;
 * otherwise calls func_8002FEA4 and adds (u16)f4E to f46. */
void func_80104470(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0xEC) & 1) { /* PS1-layout */
        arg0->f44 = 0;
    }
    if ((s8) arg0->f74 == 0) {
        *(s16 *)((u8 *)arg0 + 0xD0) = 0x1E; /* PS1-layout */
        arg0->f09 = 3;
        arg0->state = 0;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

/* Decrements the +0xD4 halfword and adds 0x200 to f54 (masked 0xFFF). When that count reaches 0, mask 0x1 of fEC
 * is set or (s8)f74 is 0: allocates an StgFx and, only when it is non-NULL, fills it (kind 5, f2 0x80, f3 0, f38 =
 * pos); then, whether or not fx was allocated, calls func_80047148(rec, &pos) and sets f08 = 2, f09 = 0, state =
 * 0. Otherwise calls func_8002FEA4 and adds (u16)f4E to f46. */
void func_801044F8(StgRec *r) {
    u16 cnt;
    s32 done;
    StgFx *fx;

    cnt = *(u16 *)&r->fD4 - 1;
    done = cnt == 0;
    r->f54 = (r->f54 + 0x200) & 0xFFF;
    *(u16 *)&r->fD4 = cnt;
    if (r->fEC & 1) {
        done = 1;
    }
    if ((s8)r->f74 == 0) {
        done = 1;
    }
    if (done) {
        fx = (StgFx *)func_80031618();
        if (fx != 0) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0;
            fx->f38 = r->pos;
        }
        func_80047148(r, &r->pos);
        r->f08 = 2;
        r->f09 = 0;
        r->state = 0;
        return;
    }
    func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
    r->f46 = (u16)r->f46 + r->f4E;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801045F8(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_80117630[];

/* Runs the state handler of a stage record: calls the function that the table D_80117630 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80104618(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117630[obj->f08])(obj);
}

/* A 3-byte lookup table in .data (head.data.s), copied to the stack by value (lb/sb), as the original does. */
typedef struct {
    u8 v[3];
} Tab3;
PS1_LAYOUT(Tab3, 3);

extern Tab3 D_80100004;
extern Tab3 D_80100008;

/* Sets kind |= 2 on the StgFx and switches on f3; every case also sets f14, f22, f23 and f18 to constants. Case 0:
 * f08 = 1, f24 = 0x30, f0B = 3. Case 1: f08 = 2, f09 = 1, f24 = 1, the +0xA halfword = 0, and f18/f26 chosen by
 * (s8)f0C of 0, 1, 2. Case 2: f08 = 3, f09 = f3, f26 = 0x10, f24 = 0x28, +0xA = 0. Case 3: f08 = 4, f09 = 0xC, f26
 * = 0, +0xA = 0, f24 and f0C from the Tab3 tables D_80100004 and D_80100008 at (s8)f0C, kind |= 0x20. Case 4: f08
 * = 3, f09 = 0, f26 = 0, f24 = 0x28, +0xA = 0, kind |= 0x20. */
void func_80104654(StgRec *arg0) {
    StgFx *h = (StgFx *)arg0;
    s32 c;

    h->kind |= 2;
    switch (h->f3) {
    case 0:
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f23 = 0x20;
        h->f24 = 0x30;
        h->f08 = 1;
        h->f18 = 0x2E808080;
        h->f0B = 3;
        return;
    case 1:
        /* Matching form: the sign-extended f0C is read into an s32 local first, then f24 and f14 are stored (the store order is kept for the
         * match; reading it in the switch or after f14 schedules the load elsewhere). */
        c = *(s8 *)&h->f0C;
        h->f24 = 1;
        h->f14 = 0x3D48000E;
        h->f08 = 2;
        h->f09 = 1;
        h->f22 = 0x40;
        h->f23 = 0x20;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        switch (c) {
        case 0:
            h->f18 = 0x2E000080;
            h->f26 = 8;
            return;
        case 1:
            h->f18 = 0x2E008000;
            h->f26 = 0x800;
            return;
        case 2:
            h->f18 = 0x2E008080;
            h->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* Matching form: f22 is stored between f14 and f18 (the store order is kept for the match). */
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f18 = 0x2E000080;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f26 = 0x10;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f24 = 0x28;
        h->f09 = h->f3;
        return;
    case 3:
        h->f14 = 0x3D48002E;
        h->f22 = 0xE0;
        h->f23 = 0x60;
        h->f08 = 4;
        h->f09 = 0xC;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f18 = 0x2E808080;
        h->f26 = 0;
        {
            /* the two lookup tables are copied from .data at this point of the case, after the stores above */
            Tab3 a = D_80100004;
            Tab3 b = D_80100008;

            h->f24 = a.v[*(s8 *)&h->f0C];
            h->f0C = b.v[*(s8 *)&h->f0C];
            h->kind |= 0x20;
        }
        return;
    case 4:
        h->f14 = 0x3D08000E;
        h->f22 = 0xE0;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f18 = 0x2E000080;
        h->f09 = 0;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f26 = 0;
        h->f24 = 0x28;
        h->kind |= 0x20;
        return;
    }
}

/* Decrements f0B; at 0 calls func_80031988(rec), else adds 0xFFDFDFE0 to the word at +0x18 and 8 to the halfword
 * at +0x24. */
void func_801048E4(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

/* Switch on f09. For f09 of 0: sets f09 = 1, picks f18 and f26 by (s8)f0C (0, 1, 2), then continues into the step
 * below; for f09 of 1 goes straight to it; for f09 >= 2 returns. The step: when (s16)f24 >= 0x20 sets f09 = 2 and
 * f24 = 0, else f24 = (s16)f24 + 6 and f18 += f26. */
void func_80104948(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = arg0->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        arg0->f09 = 1;
        switch (*(s8 *)&arg0->f0C) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            break;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            break;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            break;
        }
    }
    temp = arg0->f24;
    if (temp >= 0x20) {
        arg0->f09 = 2;
        arg0->f24 = 0;
        return;
    }
    arg0->f24 = temp + 6;
    arg0->f18 += arg0->f26;
}

/* When f24 (signed) is <= 0 calls func_80031988(rec); otherwise subtracts 8 from f24 and f26 from f18. */
void func_80104A2C(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        func_80031988((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0 calls func_80031988(rec); otherwise adds 0xFFF5F5F6 to the word at +0x18, adds f0C to the halfword
 * at +0x24 and decrements f09. */
void func_80104A80(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

extern u32 D_80117660[];

/* Calls D_80117660[f3](h) through a PS1_FN(StgFxFn) table. */
void func_80104AF0(ObjHdr *h) {
    PS1_FN(StgFxFn, D_80117660[((StgFx *)h)->f3])(((StgFx *)h));
}

extern u32 D_80117664[];

/* Calls D_80117664[f08](h) through a PS1_FN(StgFn) table. */
void func_80104B2C(StgFx *h) {
    PS1_FN(StgFn, D_80117664[((StgRec *)h)->f08])(((StgRec *)h));
}

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as the spark initialiser fills it in. */
typedef struct {
    u8 kind;         /* 0x00 */
    u8 f01;          /* 0x01 */
    u8 pad2[6];
    u8 f08;          /* 0x08 */
    u8 f09;          /* 0x09 */
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B */
    u8 pad0C;
    s8 f0D;          /* 0x0D */
    u8 pad0E[6];
    u32 f14;         /* 0x14 */
    u32 f18;         /* 0x18 */
    u16 f1C;         /* 0x1C */
    u16 f1E;         /* 0x1E */
    u16 f20;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 f24;         /* 0x24 */
    u8 pad26[6];
    u16 f2C;         /* 0x2C */
    s16 f2E;         /* 0x2E */
    u32 f30;         /* 0x30 */
    u32 f34;         /* 0x34 */
    u16 f38;         /* 0x38 */
    u16 f3A;         /* 0x3A */
    u16 f3C;         /* 0x3C */
    u8 pad3E[2];
    u8 f40;          /* 0x40 */
    u8 f41;          /* 0x41 */
    s16 f42;         /* 0x42 */
    u8 pad44[4];
} StgFxSparkInit;
extern u8 D_80117644[0x10];
extern u8 D_80117645[];

/* Sets f08 = 1, f40 = 0x80, f2E = 0x24, clears f09, f0A, f0B, f2C, f30 and f34, kind |= 2, f42 = f0D, f41 = rand()
 * & 3, f38/f3A/f3C = f1C/f1E/f20. f14 = 0x3D08002E, f18 = 0x2E000000 with f40 in each colour byte, f22/f23 from
 * D_80117644/D_80117645[f41 * 2], f24 = 0x20; calls func_800341BC(rec+0x1C, 0x20, 0, 0xA000, f01, rec+0x30,
 * 0x68000010, 0, 0x80). */
void func_80104B68(StgRec *h) {
    StgFxSparkInit *arg0 = (StgFxSparkInit *)h;
    u32 shade;

    arg0->f08 = 1;
    arg0->f40 = 0x80;
    arg0->f2E = 0x24;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0;
    arg0->f2C = 0;
    arg0->kind = arg0->kind | 2;
    arg0->f42 = arg0->f0D;
    arg0->f41 = rand() & 3;
    arg0->f30 = 0;
    arg0->f34 = 0;
    arg0->f38 = arg0->f1C;
    arg0->f3A = arg0->f1E;
    arg0->f3C = arg0->f20;
    shade = arg0->f40;
    arg0->f14 = 0x3D08002E;
    arg0->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
    /* f41 is read again for f23 (not cached in a local): caching it changes 8 lines and shrinks the function from 308 to 300 bytes */
    arg0->f22 = D_80117644[arg0->f41 * 2];
    arg0->f23 = D_80117645[arg0->f41 * 2];
    arg0->f24 = 0x20;
    func_800341BC((u8 *)arg0 + 0x1C /* PS1-layout */, 0x20, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x30 /* PS1-layout */, 0x68000010, 0, 0x80);
}

s32 func_80048EA4(u8 *, s32 *, s32, u32);
s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);
extern s32 D_80117654[3];

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as this handler sees the part before 0x28 and the flags. */
typedef struct {
    u8 pad0;
    u8 f01;          /* 0x01 */
    u8 pad2[6];
    u8 f08;          /* 0x08 */
    u8 pad9[0xF];
    u32 f18;         /* 0x18 */
    u16 f1C;         /* 0x1C */
    u16 f1E;         /* 0x1E */
    u16 f20;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 f24;         /* 0x24 */
    u8 pad26[8];
    s16 f2E;         /* 0x2E */
    u32 f30;         /* 0x30 */
    u8 pad34[0xC];
    u8 f40;          /* 0x40 */
    u8 pad41[3];
} StgFxSpark;
PS1_LAYOUT(StgFxSpark, 0x44);

/* PS1-layout: the part of the same record from 0x28 (angle, timers, the animation block at +8, the height base +0x12, the colour and frame bytes). */
typedef struct {
    s32 f0;          /* 0x28 */
    u16 f4;          /* 0x2C */
    s16 f6;          /* 0x2E */
    s32 f8;          /* 0x30 */
    u8 padC[6];
    u16 f12;         /* 0x3A */
    u8 pad14[4];
    u8 f18;          /* 0x40 */
    u8 f19;          /* 0x41 */
    u16 f1A;         /* 0x42 */
} StgFxSparkTail;
PS1_LAYOUT(StgFxSparkTail, 0x1C);

/* When func_80049C54(rec+0x1C, rec+0x1C, D_80117654, f01) is 0 and mask 0x02000000 of f30 is clear: f40 = 0x80
 * when the s16 at +0x2E is >= 6, else that value * 0x10; f18 = 0x2E000000 with f40 in each colour byte; steps the
 * byte at +0x41 (back to 0 at 7) and loads f22/f23 from D_80117644/D_80117645[that * 2]; f24 += 2; moves f1C/f20
 * by rsin/rcos terms and sets f1E from the halfword at +0x3A plus an rsin term (lowered to func_80048EA4's height
 * when that is lower); calls func_800341BC; clears the word at +0x30, decrements the halfword at +0x2E and does
 * f08 += 1 when it reaches 0. Otherwise f08 += 1. */
void func_80104C9C(StgRec *h) {
    StgFxSpark *arg0 = (StgFxSpark *)h;
    StgFxSparkTail *t = (StgFxSparkTail *)((u8 *)arg0 + 0x28 /* PS1-layout */);
    StgPos sp; /* func_80048EA4 copies all eight bytes of the position; w is never written (stack residue on the PS1) */
    s32 ang;

    if (func_80049C54((u8 *)arg0 + 0x1C /* PS1-layout */, (u8 *)arg0 + 0x1C /* PS1-layout */, D_80117654, arg0->f01) == 0 && !(arg0->f30 & 0x02000000)) {
        if (arg0->f2E >= 6) {
            arg0->f40 = 0x80;
        } else {
            arg0->f40 = arg0->f2E * 0x10;
        }
        arg0->f18 = 0x2E000000 | ((u32)t->f18 << 16) | ((u32)t->f18 << 8) | t->f18;
        t->f19 = t->f19 + 1;
        if (t->f19 >= 7) {
            t->f19 = 0;
        }
        arg0->f22 = D_80117644[t->f19 * 2];
        arg0->f23 = D_80117645[t->f19 * 2];
        arg0->f24 = arg0->f24 + 2;
        t->f1A = t->f1A + 1;
        ang = (t->f0 + ((s32)((u32)rsin((u32)(t->f1A & 0x3F) << 6) << 8) >> 12)) & 0xFFF;
        arg0->f1C = arg0->f1C + ((rsin(ang) * 0x28) >> 12);
        arg0->f20 = arg0->f20 + ((rcos(ang) * 0x28) >> 12);
        t->f4 = (t->f4 + 0x20) & 0xFFF;
        arg0->f1E = t->f12 + ((rsin(t->f4) * 0x50) >> 12);
        sp.x = arg0->f1C;
        sp.y = arg0->f1E;
        sp.z = arg0->f20;
        PS1_RESIDUE(sp.w);
        sp.y = func_80048EA4((u8 *)&sp, D_80117654, 0, arg0->f01);
        if (sp.y < (s16)arg0->f1E) {
            arg0->f1E = sp.y;
        }
        func_800341BC((u8 *)arg0 + 0x1C /* PS1-layout */, arg0->f24, 0, 0xA000, arg0->f01, (u8 *)t + 8 /* PS1-layout */, 0x68000010, 0, 0x80);
        t->f8 = 0;
        t->f6 = t->f6 - 1;
        if (t->f6 == 0) {
            arg0->f08 = arg0->f08 + 1;
        }
    } else {
        arg0->f08 = arg0->f08 + 1;
    }
}

/* obj = func_80036294((s8)f0C); decrements the byte at obj+0xC, then calls func_80031988(rec). */
void func_80104F10(StgRec *arg0) {
    StgRec *obj = (StgRec *)func_80036294(*(s8 *)&arg0->f0C);
    obj->f0C = (u8)(obj->f0C - 1);
    func_80031988((u8 *)arg0);
}

extern u32 D_80117670[];

/* Runs the state handler of a stage record: calls the function that the table D_80117670 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80104F54(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80117670[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}
