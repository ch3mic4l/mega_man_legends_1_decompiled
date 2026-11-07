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

/* Save the object transform and step its f08 sequence using scene byte +9 and word +0x10.
 * Select and step the two script cursors at +0x4E0, then select or advance animation.
 * The object and script-table roles are not identified. */
#ifdef NON_MATCHING
void func_80109334(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTabRec *t;
    u8 *sc;
    s32 a;
    s32 v;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    sc = D_800C4C48;
    obj->fAD = obj->fAC;
    t = (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match */
        obj->f15E = 0x4210;
        obj->fAC = 1;
        obj->f78 = 0;
        obj->fAD = 0xFF;
        t->f02 = 0;
        func_8010971C(obj, (StgInitA *)t, 5);
        func_80109744(obj, (StgInitB *)t, 5);
        obj->f08 += 1;
        break;
    case 1:
        if (obj->fA4 == 0x1D) {
            func_8010971C(obj, (StgInitA *)t, 6);
            obj->fAD = 0xFF;
            t->f02 = 0x1D;
            obj->f08 += 1;
        }
        break;
    case 2:
        obj->fAD = 0xFF;
        v = *(s32 *)(sc + 0x10); /* PS1-layout */
        if (v == 0x32) {
            func_80109744(obj, (StgInitB *)t, 0xA);
        } else if (v == 0x5A) {
            func_8010971C(obj, (StgInitA *)t, 0);
            func_80109744(obj, (StgInitB *)t, 6);
            obj->f08 += 1;
        } else if (v == 0xA0) {
            obj->f08 += 1;
        }
        break;
    case 3:
        switch (sc[9]) { /* PS1-layout: scene byte +9 */
        case 1:
            break;
        case 2:
            if (*(s32 *)(sc + 0x10) == 1) { /* PS1-layout */
                obj->fAC = 2;
                t->f02 = 0;
                func_80109744(obj, (StgInitB *)t, 0);
                obj->f08 += 1;
            }
            break;
        }
        break;
    case 4:
        switch (*(s32 *)(sc + 0x10)) { /* PS1-layout */
        case 0xA:
            func_8010971C(obj, (StgInitA *)t, 7);
            func_80109744(obj, (StgInitB *)t, 7);
            break;
        case 0x3C:
            func_8010971C(obj, (StgInitA *)t, 8);
            func_80109744(obj, (StgInitB *)t, 8);
            break;
        case 0x82:
            func_8010971C(obj, (StgInitA *)t, 2);
            func_80109744(obj, (StgInitB *)t, 2);
            obj->fAC = 3;
            t->f02 = 0;
            obj->f08 += 1;
            break;
        }
        break;
    case 5:
        if (sc[9] == 2) { /* PS1-layout: scene byte +9 */
            v = *(s32 *)(sc + 0x10); /* PS1-layout */
            if (v == 0x96) {
                func_8010971C(obj, (StgInitA *)t, 8);
                func_80109744(obj, (StgInitB *)t, 8);
            } else if (v == 0xC8) {
                func_8010971C(obj, (StgInitA *)t, 2);
                func_80109744(obj, (StgInitB *)t, 2);
            }
        } else if (sc[9] == 3) {
            if (*(s32 *)(sc + 0x10) == 1) { /* PS1-layout */
                obj->fAC = 4;
                t->f02 = 0;
                obj->f08 += 1;
            }
        }
        break;
    case 6:
        v = *(s32 *)(sc + 0x10); /* PS1-layout */
        if (v == 1) {
            func_8010971C(obj, (StgInitA *)t, 9);
            func_80109744(obj, (StgInitB *)t, 9);
        } else if (v == 0x3C) {
            func_8010971C(obj, (StgInitA *)t, 4);
            func_80109744(obj, (StgInitB *)t, 4);
        }
        break;
    }
    func_8010976C((u8 *)obj, t);
    /* NEEDED (formlint plain variants): cast (u8) removed: 1 differing lines.
     */
    a = (u8)obj->fAC;
    if (a != obj->fAD) {
        func_800322A8((u8 *)obj, a, t->f02);
        return;
    }
    func_80032488(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109334);
#endif

extern u32 D_8011BA68[];
/* Reset the first byte-script cursor and select its script from D_8011BA68.
 * The owner argument is unused; the script contents are not identified. */
void func_8010971C(void *unused_0, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8011BA68[script_index];
}

extern u32 D_8011BA90[];
/* Reset the second byte-script cursor and select its script from D_8011BA90.
 * The owner argument is unused; the script contents are not identified. */
void func_80109744(void *unused_0, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8011BA90[script_index];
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
    StgRec *obj = (StgRec *)h;
    StgScriptCur *cursor = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = cursor->fE;
    /* `cursor->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f04)[idx + 1] == 0x7F) {
            cursor->fE = 0;
        } else {
            cursor->fE = idx + 1;
        }
    }
    cursor->fC = PS1_P(u8, cursor->f04)[cursor->fE];
    if ((s8)cursor->fC != cursor->fD) {
        func_8002D320(obj->f88, 0x110010, func_8002D404((s8)cursor->fC, 0x2A, 0x40, 6));
    }
    cursor->fD = cursor->fC;
    idx2 = cursor->f11;
    /* `cursor->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f08)[idx2 + 1] == 0x7F) {
            cursor->f11 = 0;
        } else {
            cursor->f11 = idx2 + 1;
        }
    }
    cursor->fF = PS1_P(u8, cursor->f08)[cursor->f11];
    if ((s8)cursor->fF != cursor->f10) {
        func_8002D320(obj->f88, 0x130012, func_8002D404((s8)cursor->fF, 0x2A, 0x40, 6));
    }
    cursor->f10 = cursor->fF;
}

extern s32 D_8011BACC[];

/* Reset the first text cursor and delay, and select its script from D_8011BACC.
 * The script contents are not identified. */
#ifdef NON_MATCHING
void func_801098B4(u8 *record_bytes, s32 script_index) {
    s32 v;

    *(u8 *)(record_bytes + 0x4) = 0; /* PS1-layout */
    /* device: carry temp across a store, refused 2026-11-02 */
    v = D_8011BACC[script_index]; /* PS1-layout */
    *(u8 *)(record_bytes + 0x5) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0x8) = v; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_801098B4);
#endif

extern s32 D_8011BAEC[];

/* Reset the second text cursor and delay, and select its script from D_8011BAEC.
 * The script contents are not identified. */
#ifdef NON_MATCHING
void func_801098D4(u8 *record_bytes, s32 script_index) {
    s32 v;

    *(u8 *)(record_bytes + 0x6) = 0; /* PS1-layout */
    /* device: carry temp across a store, refused 2026-11-02 */
    v = D_8011BAEC[script_index]; /* PS1-layout */
    *(u8 *)(record_bytes + 0x7) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0xC) = v; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_801098D4);
#endif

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

/* Step two delayed byte-script cursors, passing their current bytes through
 * func_8002D404 and func_8002D320 with the owner f88. Values 0x7E/0x7F are script
 * control values; the script contents are not identified. */
void func_801098F4(void *obj_bytes, void *cursor) {
    St17TextCur *c = (St17TextCur *)cursor;
    s8 ch;

    if (c->f05 == 0) {
        ch = *(s8 *)(PS1_P(u8, c->f08) + c->f04);
        if (ch != 0x7E) {
            if (ch == 0x7F) {
                c->f04 = 0;
            }
            func_8002D320(((StgRec *)obj_bytes)->f88, 0x110010, func_8002D404(*(s8 *)(PS1_P(u8, c->f08) + c->f04), 0x2A, 0x40, 6));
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
            func_8002D320(((StgRec *)obj_bytes)->f88, 0x130012, func_8002D404(*(s8 *)(PS1_P(u8, c->f0C) + c->f06), 0x2A, 0x40, 6));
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
#ifdef NON_MATCHING
void func_80109A58(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *cur = (u8 *)obj + 0x4E0; /* PS1-layout */
    u8 *scene; /* the scene record's address is loaded into a register before the tests, as in the original */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    scene = D_800C4C48;
    if (D_800C4C51 == 2) {
        if (D_800C4C58 == 1) {
            obj->f00 |= 2;
            func_8002F9C4((u8 *)obj, NULL);
            obj->f158 = 0x02000200;
            /* device: cast word store at +0x15C, refused 2026-11-04 */
            *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: word over f15C and f15E */
            obj->f15E = 0x4210;
            obj->f78 = 0;
            obj->f44 = 0;
            obj->f46 = 0;
            obj->f48 = 0;
            obj->f0C = 0;
            obj->f0D = 0;
            func_801098B4(cur, 0);
            func_801098D4(cur, 0);
            func_800322A8((u8 *)obj, 5, 0);
        } else if ((u32)(D_800C4C58 - 0x16) < 0x28 || D_800C4C58 >= 0x1AF) {
            func_80032488(obj);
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
        func_801098F4(obj, cur);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109A58);
#endif

void func_8010A3A8(void *arg0, void *arg1);
extern u32 D_8011BAF4[];

/* Dispatch the object f09 handler, advance animation when f0D is zero,
 * then step the paired halfword scripts through func_8010A3A8. The object kind is unknown.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across calls only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80109CA4(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab = (StgTabRec *)((StgRec *)h)->f4E0; /* PS1-layout */
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn, D_8011BAF4[obj->f09])(obj);
    if (obj->f0D == 0) {
        func_80032488(obj);
    }
    func_8010A3A8(obj, tab);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109CA4);
#endif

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

/* Initialize the object and select animation and f09 from scene byte D_800C4C50.
 * Reset its paired script cursor through func_8010A364 and advance f0D. The object kind is unknown. */
#ifdef NON_MATCHING
void func_80109D18(StgRec *obj) {
    St19Ent *cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */

    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x42100200; /* PS1-layout: word over f15C and f15E */
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, NULL);
    switch (D_800C4C50) {
    case 2:
        func_800322A8((u8 *)obj, 1, 0);
        obj->f09 = 1;
        break;
    case 4:
        obj->pos.z = 0xFA;
        func_800322A8((u8 *)obj, 3, 0);
        obj->f09 = 3;
        break;
    case 8:
        obj->pos.z = 0xF0;
        func_800322A8((u8 *)obj, 4, 0);
        obj->f09 = 4;
        break;
    case 11:
        func_800322A8((u8 *)obj, 7, 0);
        obj->f09 = 5;
        obj->f0D = (u8) obj->f0D + 1;
        break;
    }
    func_8010A364((u8 *)obj, cursor, 0);
    obj->state = 0;
    obj->f0D = (u8) obj->f0D + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109D18);
#endif


/* On entry reset f0D and select paired script 0; scene word D_800C4C58
 * later changes f0D or selects scripts 1 and 2. The object and scripts are not identified.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80109E5C(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    St19Ent *cursor;

    cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */
    if (obj->state == 0) {
        obj->f0D = 0;
        obj->state += 1;
        func_8010A364((u8 *)obj, cursor, 0);
    }
    switch (D_800C4C58) {
    case 0x14:
        obj->f0D = (u8) obj->f0D + 1;
        return;
    case 0x23:
        func_8010A364((u8 *)obj, cursor, 1);
        return;
    case 0x122:
        func_8010A364((u8 *)obj, cursor, 2);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109E5C);
#endif


/* On entry select animation 2 and paired script 3, then select scripts 4 and 5
 * at the specified scene-word values. The object and scripts are not identified.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80109F28(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    St19Ent *cursor;

    cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 2, 0);
        func_8010A364((u8 *)obj, cursor, 3);
        obj->f0D = 0;
        obj->state += 1;
    }
    switch (D_800C4C58) {
    case 0x19:
        func_8010A364((u8 *)obj, cursor, 4);
        return;
    case 0x55:
        func_8010A364((u8 *)obj, cursor, 5);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109F28);
#endif

/* On entry reset f0D and select paired script 6; select script 7 when
 * D_800C4C58 reaches 0x37. The object and scripts are not identified.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80109FD4(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    St19Ent *cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */

    if (obj->state == 0) {
        func_8010A364((u8 *)obj, cursor, 6);
        obj->f0D = 0;
        obj->state += 1;
    }
    if (D_800C4C58 == 0x37) {
        func_8010A364((u8 *)obj, cursor, 7);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_80109FD4);
#endif

/* Select paired scripts and animations, and update f0D, at specific values
 * of scene word D_800C4C58. The object and script contents are not identified.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010A04C(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    St19Ent *cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */

    switch (D_800C4C58) {
    case 0x2D:
    case 0x1:
        func_8010A364((u8 *)obj, cursor, 8);
        return;
    case 0x5:
        func_8010A364((u8 *)obj, cursor, 9);
        obj->f0D = 0;
        return;
    case 0x50:
        func_800322A8((u8 *)obj, 5, 0);
        obj->f0D = 0;
        return;
    case 0x78:
        func_800322A8((u8 *)obj, 6, 0);
        func_8010A364((u8 *)obj, cursor, 8);
        obj->f0D = 0;
        return;
    case 0xB4:
        func_8010A364((u8 *)obj, cursor, 9);
        obj->f0D = (u8) obj->f0D + 1;
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010A04C);
#endif

/* Select paired script 0x0A once when state is zero, then advance state.
 * The object and script contents are not identified. */
void func_8010A168(StgRec *obj) {
    if (obj->state == 0) {
        func_8010A364((u8 *)obj, (St19Ent *)((u8 *)obj + 0x4E0), 0xA); /* PS1-layout */
        obj->state = (u8) (obj->state + 1);
    }
}

/* Select paired scripts and animations, and reset f0D for animation changes,
 * at specific values of D_800C4C58. The object and script contents are not identified.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010A1B4(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    St19Ent *cursor = (St19Ent *)((u8 *)obj + 0x4E0); /* PS1-layout */

    switch (D_800C4C58) {
    case 0x1E0:
    case 0xA5:
    case 0x32:
        func_8010A364((u8 *)obj, cursor, 0xC);
        break;
    case 0x5A:
        func_8010A364((u8 *)obj, cursor, 0xD);
        break;
    case 0xB9:
        func_800322A8((u8 *)obj, 7, 0);
        obj->f0D = 0;
        break;
    /* 0xC8 and 0x104 (and 0x5A and 0x168 below) keep separate, identical bodies: grouping either pair as one case changes 20 listing lines (22 for the other) and the size. */
    case 0xC8:
        func_8010A364((u8 *)obj, cursor, 0xE);
        break;
    case 0x104:
        func_8010A364((u8 *)obj, cursor, 0xE);
        break;
    case 0xEB:
    case 0x136:
        func_8010A364((u8 *)obj, cursor, 0xF);
        break;
    case 0x140:
        func_800322A8((u8 *)obj, 8, 0);
        func_8010A364((u8 *)obj, cursor, 0xA);
        obj->f0D = 0;
        break;
    case 0x168:
        func_8010A364((u8 *)obj, cursor, 0xD);
        break;
    case 0x1AE:
    case 0x1:
        func_8010A364((u8 *)obj, cursor, 0xB);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010A1B4);
#endif

extern s32 D_8011BC88[];
/* Reset both halfword-script cursors and select the same D_8011BC88 script for each.
 * The owner argument is unused; the script contents are not identified. */
void func_8010A364(u8 *unused_0, St19Ent *cursor, s32 script_index) {
    cursor->f08 = -1;
    cursor->f02 = -1;
    cursor->f04 = 0;
    cursor->f00 = 0;
    cursor->f0A = 0;
    cursor->f06 = 0;
    cursor->f0C = D_8011BC88[script_index];
    cursor->f10 = D_8011BC88[script_index];
}

/* Advance two halfword-script cursors, using 0x3FFF to stop and 0x7FFF to wrap.
 * Send changed values through func_8002D404 and func_8002D320 with owner f88.
 * The script contents are not identified. */
void func_8010A3A8(void *obj_bytes, void *cursor) {
    StgTabRec *t = (StgTabRec *)cursor;
    u16 val;

    /* NEEDED (formlint plain variants): reread t->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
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
        func_8002D320(((StgRec *)obj_bytes)->f88, 0x110010, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = (s16)t->f00;

    /* NEEDED (formlint plain variants): reread t->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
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
        func_8002D320(((StgRec *)obj_bytes)->f88, 0x130012, func_8002D404((s16)val, 0x2A, 0x40, 6));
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

/* Initialize the object transform, life, animation and sub-record at +0x4E0.
 * Clear eight paired table words and enter f08 == 1. The object kind and tables are unknown. */
void func_8010A530(StgRec *obj) {
    StgSpawnCur *c;
    u32 i;
    s16 h;

    *(u16 *)&obj->f158 = 0x200; /* PS1-layout: halfword at the low half of the word */
    *(u16 *)((u8 *)obj + 0x15A) = 0x200; /* PS1-layout */
    obj->f15C = 0x200;
    obj->f15E = 0x4210;
    obj->f54 = 0;
    obj->f56 = 0x400;
    obj->f58 = 0;
    obj->f48 = 0;
    obj->f46 = 0;
    obj->f44 = 0;
    obj->f50 = 0;
    obj->f4E = 0;
    obj->f4C = 0;
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, NULL);
    c = (StgSpawnCur *)((u8 *)obj + 0x4E0); /* PS1-layout */
    func_8005D4D4();
    obj->f0C = 0;
    obj->f78 = 0;
    h = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + obj->f02 * 4))[8] << 4; /* PS1-layout: entry of the table, byte +8 */
    obj->fB2 = 0;
    obj->f74 = 1;
    c->pos.x = 0;
    c->pos.y = 0;
    c->pos.z = 0;
    obj->fB0 = h;
    obj->f6E = h;
    c->pos2 = c->pos;
    c->f00 = (u16)obj->f56 + 0x400;
    obj->pos.x = (u16)c->pos.x;
    obj->pos.z = (u16)c->pos.z - 0xE00;
    obj->pos.y = (u16)c->pos.y - 0x800;
    obj->f1C = (u32)(s32)obj->pos.x << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    for (i = 0; i < 0x40; i += 8) {
        *(u32 *)(D_80122AC8 + i) = 0;
        *(u32 *)(D_80122ACC + i) = 0;
    }
    c->f02 = 0x80;
    c->f04 = 0x3C;
    c->f06 = 0;
    func_800322A8((u8 *)obj, 0, 0);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
}

void St17_apply_first_hit(StgRec *);
void func_8010A884(StgRec *);
extern u32 D_8011BCE0[];

/* Copies pos, fix and rot to pos2, fix2 and rot2, sets f15E and fAD, then calls
 * St17_apply_first_hit and the D_8011BCE0 handler for f09. Calls func_800322A8 when the
 * byte fAC differs from fAD, else func_80032488, and func_8010A884 unless f08 is 2 or
 * f09 is 3. */
void func_8010A6D0(StgRec *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->fAD = obj->fAC;
    St17_apply_first_hit(obj);
    PS1_FN(StgFn, D_8011BCE0[obj->f09])(obj);
    /* NEEDED: no first cast: 14 lines, 284 vs 276 B; no call-argument cast:
     * 5 lines, 284 vs 276 B (the fAC view is signed, the asm reads it with lbu). */
    if ((u8)obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, (u8)obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
    if ((obj->f08 != 2) && (obj->f09 != 3)) {
        func_8010A884(obj);
    }
}
void func_8010B68C(StgRec *);

void func_8001A008(u16 arg0, s32 arg1, s32 arg2);

/* Outside state 3, applies the first nonzero low-24-bit hit from the eight
 * near-object entries to the actor's life, plays hit sound 0xA0 and sets
 * f15E to 0x7FFF. Exhausted life starts the cursor effect group.
 * Called by func_8010A6D0. */
void St17_apply_first_hit(StgRec *actor) {
    s32 entry_offset;
    u32 hit;

    if (actor->f09 != 3) {
        /* Original a0 holds this mask before the loop. const keeps 2 differing
         * lines (160 B); this named, set-once non-const mask MATCHES (160 B). */
        u32 hit_mask = 0x00FFFFFF;
        entry_offset = 0;
        do {
            hit = *(u32 *)(D_80122AC8 + entry_offset) & hit_mask; /* PS1-layout: the entry's word, 8-byte stride */
            if (hit != 0) {
                goto found;
            }
            entry_offset += 8;
        } while (entry_offset < 0x40);
        return;
    found:
        actor->f6E -= hit;
        func_8001A008(0xA0, 0, 0);
        actor->f15E = 0x7FFF;
        if (actor->f6E <= 0) {
            func_8010B68C(actor);
        }
    }
}

extern u8 D_80122A88[0x40];
extern s8 D_8011BCF0[];
extern s16 D_8011BCF8[];

/* Fills the eight 8-byte entries of D_80122AC8: each copies one of the object's vectors (selected by
 * D_8011BCF0) to D_80122A88 and registers it as a near object (func_800341BC) with the angle D_8011BCF8.
 * Only the first entry passes 0 as the last argument; the rest pass 0x80. */
void func_8010A884(StgRec *obj) {
    u32 i;

    for (i = 0; i < 8; i++) {
        *(u32 *)(D_80122AC8 + (i << 3)) = 0; /* PS1-layout */
        *(SVECTOR *)&D_80122A88[i * 8] = *(SVECTOR *)((u8 *)obj + 0x180 + D_8011BCF0[i] * 8); /* PS1-layout */
        if (i == 0) {
            func_800341BC(D_80122A88, D_8011BCF8[i], 0, 0x8000, ((u8 *)obj)[1], D_80122AC8, 0x04080000, 0, 0); /* PS1-layout */
        } else {
            func_800341BC(&D_80122A88[i * 8], D_8011BCF8[i], 0, 0x8000, ((u8 *)obj)[1], &D_80122AC8[i * 8], 0x04080000, 0, 0x80); /* PS1-layout */
        }
    }
}
void func_8010B58C(StgRec *arg0);
void func_8010B5DC(StgRec *arg0);
void func_8010BE04(StgRec *arg0);

/* Move the object around its stored angle and height, decrement its two timers,
 * and trigger func_8010BE04 or a random transition through func_8010B58C/func_8010B5DC.
 * The object kind is not identified. */
void func_8010A9CC(StgRec *obj) {
    StgTabRec *t = (StgTabRec *)obj->f4E0; /* PS1-layout */
    s16 orbit_angle;
    /* NEEDED (formlint plain variants): local heading: u16 -> u32: 1 differing lines. local
     * heading: u16 -> s32: 1 differing lines.
     */
    u16 heading;

    heading = (obj->f56 - 0xC) & 0xFFF;
    orbit_angle = (heading - 0x400) & 0xFFF;
    obj->f56 = heading;
    t->f00 = orbit_angle;
    obj->pos.x = (s16) ((u32) (rsin((s32) orbit_angle) * 7) >> 3);
    obj->pos.y = t->f0A - 0x800;
    obj->pos.z = (s16) ((u32) (rcos((s32) t->f00) * 7) >> 3);
    obj->f1C = (u32)(s32)obj->pos.x << 0x10;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    if (t->f04 == 0) {
        if (t->f06 == 2) {
            t->f04 = 0xC8;
            t->f06 = 0;
        } else {
            t->f04 = 0xF;
            t->f06 = (u16) t->f06 + 1;
        }
        func_8010BE04(obj);
        func_8001A008(0x1A3, 0, 0);
    } else {
        t->f04 = t->f04 - 1;
    }
    if (t->f02 == 0) {
        if (!(rand() & 0x3F)) {
            if (rand() & 1) {
                func_8010B5DC(obj);
                return;
            }
            func_8010B58C(obj);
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

/* Move the object while its +0x4E2 timer counts down; at zero, save a position
 * and heading, offset that position through func_8002FFC4, reset the timer and advance state.
 * The object kind is not identified. */
void func_8010AB78(StgRec *obj) {
    StgCursor *c = (StgCursor *)((u8 *)obj + 0x4E0); /* PS1-layout */
    StgPos32 fixed_pos;

    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    if (c->f02 == 0) {
        obj->fAC = 1;
        c->pos = obj->pos;
        c->f22 = (obj->f56 - 0x400) & 0xFFF;
        fixed_pos.x = (u32)(s32)c->pos.x << 0x10;
        fixed_pos.y = (u32)(s32)c->pos.y << 0x10;
        fixed_pos.z = (u32)(s32)c->pos.z << 0x10;
        PS1_RESIDUE(fixed_pos.w);
        func_8002FFC4((s16 *)&c->pos, (s32 *)&fixed_pos, c->f22, 0x7000, 0, 0);
        c->f02 = 0x40;
        c->f04 = 0;
        c->f22 = (c->f22 + 0x800) & 0xFFF;
        obj->state++; /* state = state + 1 loads the byte after the halfword and differs by 8 lines */
        return;
    }
    c->f02 = c->f02 - 1;
}

/* Update animation and the stored orbit position while the +0x4E2 timer counts down.
 * At zero, play sound 0x1A4, reset the timer and advance state. The object kind is unknown. */
void func_8010AC6C(StgRec *obj) {
    StgCursor *c = (StgCursor *)((u8 *)obj + 0x4E0); /* PS1-layout */
    StgPos record;
    StgPos32 fixed_pos;

    /* NEEDED (formlint plain variants): reread obj->fA7 x2 cached in a new local of the field's own
     * type: 11 differing lines, size 416 -> 404 B.
     */
    if ((u8)obj->fAC == 1 && obj->fA7 != 0) {
        obj->fAC = 3;
    }
    if (c->f02 == 0x14) {
        obj->fAC = 2;
    }
    if ((u8)obj->fAC == 2 && obj->fA7 != 0) {
        obj->fAC = 0;
    }
    if (c->f02 == 0) {
        obj->fAC = 0;
        func_8001A008(0x1A4, 0, 0);
        c->f02 = 0x58;
        c->f04 = 0;
        obj->state = obj->state + 1;
        return;
    }
    record = c->pos;
    fixed_pos.x = (u32)(s32)record.x << 0x10;
    fixed_pos.y = (u32)(s32)record.y << 0x10;
    fixed_pos.z = (u32)(s32)record.z << 0x10;
    PS1_RESIDUE(fixed_pos.w);
    func_8002FFC4((s16 *)&record, (s32 *)&fixed_pos, c->f22, 0x7000, 0, 0);
    c->f22 = (c->f22 - 0x20) & 0xFFF;
    ((StgMove *)obj)->pos = record;
    ((StgMove *)obj)->fix = fixed_pos;
    obj->f56 = (obj->f56 - 0x20) & 0xFFF;
    c->f02 = c->f02 - 1;
}

void func_8010B968(StgRec *arg0);

/* Move the object and run func_8010B968 while its +0x4E2 timer counts down.
 * At zero, save and offset a position, reset the timer and advance state.
 * The object kind is not identified. */
void func_8010AE0C(StgRec *obj) {
    StgCursor *c = (StgCursor *)((u8 *)obj + 0x4E0); /* PS1-layout */
    StgPos32 fixed_pos;

    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    if (c->f02 == 0) {
        obj->fAC = 1;
        c->pos = obj->pos;
        c->f22 = (obj->f56 - 0x400) & 0xFFF;
        fixed_pos.x = (u32)(s32)c->pos.x << 0x10;
        fixed_pos.y = (u32)(s32)c->pos.y << 0x10;
        fixed_pos.z = (u32)(s32)c->pos.z << 0x10;
        PS1_RESIDUE(fixed_pos.w);
        func_8002FFC4((s16 *)&c->pos, (s32 *)&fixed_pos, c->f22, 0x7000, 0, 0);
        c->f02 = 0x40;
        c->f22 = (c->f22 + 0x800) & 0xFFF;
        obj->state++; /* state = state + 1 changes the load order of the byte and the halfword (8 lines in the twin func_8010AB78) */
        return;
    }
    func_8010B968(obj);
    c->f02 = c->f02 - 1;
}

/* Update animation and the stored orbit position while the +0x4E2 timer counts down.
 * At zero, reset the timer to 0x18 and advance state. The object kind is unknown. */
void func_8010AF08(StgRec *obj) {
    StgCursor *c = (StgCursor *)((u8 *)obj + 0x4E0); /* PS1-layout */
    StgPos record;
    StgPos32 fixed_pos;

    /* NEEDED (formlint plain variants): reread obj->fA7 x2 cached in a new local of the field's own
     * type: 11 differing lines, size 396 -> 384 B.
     */
    if ((u8)obj->fAC == 1 && obj->fA7 != 0) {
        obj->fAC = 3;
    }
    if (c->f02 == 0x14) {
        obj->fAC = 2;
    }
    if ((u8)obj->fAC == 2 && obj->fA7 != 0) {
        obj->fAC = 0;
    }
    if (c->f02 == 0) {
        obj->fAC = 0;
        c->f02 = 0x18;
        obj->state = obj->state + 1;
        return;
    }
    record = c->pos;
    fixed_pos.x = (u32)(s32)record.x << 0x10;
    fixed_pos.y = (u32)(s32)record.y << 0x10;
    fixed_pos.z = (u32)(s32)record.z << 0x10;
    PS1_RESIDUE(fixed_pos.w);
    func_8002FFC4((s16 *)&record, (s32 *)&fixed_pos, c->f22, 0x7000, 0, 0);
    c->f22 = (c->f22 - 0x20) & 0xFFF;
    ((StgMove *)obj)->pos = record;
    ((StgMove *)obj)->fix = fixed_pos;
    obj->f56 = (obj->f56 - 0x20) & 0xFFF;
    c->f02 = c->f02 - 1;
}

void func_8010B520(StgRec *arg0);

/* Move the object, decrement its +0x4E2 timer, and call func_8010B520 at zero.
 * The object kind is not identified. */
void func_8010B094(StgRec *obj) {
    s16 timer;

    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    timer = *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */;
    if (timer == 0) {
        func_8010B520(obj);
        return;
    }
    *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ = (s16) (timer - 1);
}

extern u32 D_8011BD1C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011BD1C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010B0F4(StgRec *obj) {
    PS1_FN(StgFn, D_8011BD1C[obj->state])(obj);
}

/* Move the object; when fA7 is nonzero, select animation 4, set the +0x4E2
 * timer to 0x22 and advance state. The object kind is not identified. */
void func_8010B130(StgRec *obj) {
    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    if (obj->fA7 != 0) {
        obj->fAC = 4;
        *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ = 0x22;
        obj->state += 1;
    }
}

/* Count down +0x4E2 while moving and turning the object; at zero,
 * select animation 7 and advance state. The object kind is not identified. */
void func_8010B190(StgRec *obj) {
    s16 *cnt = (s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */;

    if (*cnt == 0) {
        obj->fAC = 7;
        obj->state = (u8) (obj->state + 1);
        return;
    }
    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    if (*cnt >= 3) {
        obj->f56 = (s16) ((obj->f56 - 0x20) & 0xFFF);
    }
    *cnt = (s16) (*cnt - 1);
}

/* When fA7 is nonzero, set the movement fields and +0x4E2 timer,
 * play sound 0x1A7 and advance state. The object kind is not identified. */
void func_8010B224(StgRec *obj) {
    if (obj->fA7 != 0) {
        obj->f44 = 0x400;
        obj->f46 = 0x900;
        obj->f48 = 0;
        *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ = 0x20;
        func_8001A008(0x1A7, 0, 0);
        obj->state += 1;
    }
}

/* Move the object while decrementing +0x4E2; at zero, reset that timer,
 * clear +0x4E4 and advance state. The object kind is not identified. */
void func_8010B290(StgRec *obj) {
    if (*(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ == 0) {
        *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ = 0x5A;
        *(s16 *)((u8 *)obj + 0x4E4) /* PS1-layout */ = 0;
        obj->state += 1;
        return;
    }
    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ -= 1;
}

extern s8 D_8011BD38[];
void func_8010BC00(StgRec *arg0);

/* Offset object height through D_8011BD38 while counting down +0x4E2 and calling
 * func_8010BC00. At zero, set movement fields, play sound 0x1A8 and advance state.
 * The object and height table are not identified. */
void func_8010B300(StgRec *obj) {
    s16 timer;
    /* NEEDED (formlint plain variants): local height: u16 -> u32: 9 differing lines, size 180 ->
     * 172 B. local height: u16 -> s32: 9 differing lines, size 180 -> 172 B.
     */
    u16 height;

    timer = *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */;
    if (timer == 0) {
        obj->f44 = 0x500;
        obj->f46 = 0x180;
        *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ = 0x40;
        func_8001A008(0x1A8, 0, 0);
        obj->state += 1;
        return;
    }
    height = obj->pos.y + D_8011BD38[timer & 0xF];
    obj->pos.y = height;
    obj->f20 = (u32) height << 0x10;
    func_8010BC00(obj);
    *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ -= 1;
}

/* Move the object and count down +0x4E2; at zero, select animation 8
 * and advance state. The object kind is not identified. */
void func_8010B3B4(StgRec *obj) {
    if (*(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ == 0) {
        obj->fAC = 8;
        obj->state += 1;
        return;
    }
    func_8002FEA4((u8 *)obj, obj->f44, obj->f46, obj->f48);
    *(s16 *)((u8 *)obj + 0x4E2) /* PS1-layout */ -= 1;
}

/* Turn the object heading and call func_8010B520 when fA7 is nonzero.
 * The object kind is not identified. */
void func_8010B420(StgRec *obj) {
    *(u16 *)((u8 *)obj + 0x56) = (u16)((*(u16 *)((u8 *)obj + 0x56) - 0x20) & 0xFFF); /* PS1-layout */
    if (*(s8 *)((u8 *)obj + 0xA7) != 0) { /* PS1-layout */
        func_8010B520(obj);
    }
}

void func_8001D854(u8 arg0);
void func_8005D4E8(void);
extern u8 D_80098788;

/* Run func_8010B7A4 and count down the sub-record timer. Gate the
 * func_8001D854/func_8005D4E8 calls and eventual f08/f09 reset on D_80098788.
 * The object kind is not identified.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0029ad971 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010B458(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    s16 timer;
    StgTabRec *sub;

    func_8010B7A4((u8 *)obj);
    sub = (StgTabRec *)obj->f4E0; /* PS1-layout */
    if ((obj->state == 0) && (D_80098788 == 0)) {
        func_8001D854(0x10);
        func_8005D4E8();
        obj->state = (u8) (obj->state + 1);
    }
    timer = sub->f02;
    if (timer == 0) {
        if ((obj->state != 0) && (D_80098788 == 0)) {
            obj->f0C = 1;
            obj->f08 = 2;
            obj->f09 = 0;
            obj->state = 0;
        }
    } else {
        sub->f02 = timer - 1;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010B458);
#endif

/* Restore the saved position and heading, synchronize fixed-point position,
 * reset the three sub-record counters and return to f09/state zero. The object kind is unknown. */
void func_8010B520(StgRec *obj) {
    obj->pos = *(StgPos *)((u8 *)obj + 0x4F0); /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x4E2) = 0x80; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x4E4) = 0x1E; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x4E6) = 0; /* PS1-layout */
    obj->f09 = 0;
    obj->state = 0;
    /* the heading copy is written before the fixed-point positions: placed after them, its load is scheduled later and 4 lines differ */
    obj->f56 = *(u16 *)((u8 *)obj + 0x4F8); /* PS1-layout */
    obj->f1C = (u32)(s32)obj->pos.x << 0x10;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
PS1_LAYOUT(Bytes8, 8);

/* Save position and heading, initialize movement and the +0x4E2 timer,
 * and enter f09 == 1 with state zero. The object kind is not identified. */
void func_8010B58C(StgRec *obj) {
    *(Bytes8 *)((u8 *)obj + 0x4F0) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x4E2) = 0x40; /* PS1-layout */
    obj->f44 = 0x600;
    obj->f46 = 0;
    obj->f48 = 0;
    obj->f09 = 1;
    obj->state = 0;
    *(u16 *)((u8 *)obj + 0x4F8) = obj->f56; /* PS1-layout */
}

/* Set a saved position opposite the current heading, select animation 5,
 * play sound 0x1A6 and enter f09 == 2 with state zero. The object kind is unknown. */
void func_8010B5DC(StgRec *obj) {
    s16 orbit_angle;
    /* NEEDED (formlint plain variants): local heading: s16 -> s32: 1 differing lines.
     */
    s16 heading;

    heading = (obj->f56 + 0x800) & 0xFFF;
    orbit_angle = (heading - 0x400) & 0xFFF;
    *(s16 *)((u8 *)obj + 0x4F8) = heading; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x4E0) = orbit_angle; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x4F0) = (s16) ((u32) (rsin((s32) orbit_angle) * 7) >> 3); /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x4F2) = (s16) (*(s16 *)((u8 *)obj + 0x4EA) - 0x800); /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x4F4) = (s16) ((u32) (rcos((s32) *(s16 *)((u8 *)obj + 0x4E0)) * 7) >> 3); /* PS1-layout */
    obj->fAC = 5;
    func_8001A008(0x1A6, 0, 0);
    obj->f46 = -0x600;
    obj->f44 = 0;
    obj->f48 = 0;
    obj->f09 = 2;
    obj->state = 0;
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

/* Start of the cursor effect group (called by St17_apply_first_hit when the life runs out): resets the cursor block at +0x4E0, silences voices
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
/* FUNCTIONAL: 2 lines off (the inits of j and of the &c->fx[i] cursor are swapped); the earlier MATCH needed an increment and decrement that cancel (devicelint D2). The assembly-based functest covers countdown, allocations and cursor updates. */
void func_8010B7A4(u8 *a0) {
    StgRec *rec = (StgRec *)a0;
    StgCursorFx *c = (StgCursorFx *)((u8 *)rec + 0x4E0); /* PS1-layout */
    StgPos pos;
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
    for (i = 0, j = 0; i < 4; i++, j += 2) {
        pos = *(StgPos *)&((StgEffectPoints *)rec)->points[D_8011BCC8[j]];
        pos.y = pos.y - D_8011BCC9[j];
        PS1_P(StgFx, c->fx[i])->f1C = pos.x;
        PS1_P(StgFx, c->fx[i])->f1E = pos.y;
        PS1_P(StgFx, c->fx[i])->f20 = pos.z;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010B7A4);
#endif

void func_8010BA40(StgRec *obj, s32 slot, s32 angle_idx);

/* At or below the f80 threshold, count down +0x4E4 and periodically call
 * func_8010BA40 twice with a value chosen from f80 thresholds, then play sound 0x1A5.
 * The meaning of f80 and the spawned records is not identified. */
void func_8010B968(StgRec *obj) {
    s32 spawn_value;
    u32 hp;
    /* NEEDED (formlint plain variants): local cnt: s16 -> s32: 14 differing lines, size 216 -> 212
     * B.
     */
    s16 cnt;

    if ((u32)obj->f80 <= 0xF42400U) {
        cnt = *(s16 *)((u8 *)obj + 0x4E4); /* PS1-layout */
        if (cnt == 0) {
            *(s16 *)((u8 *)obj + 0x4E4) = 2; /* PS1-layout */
            /* store first, then a fresh unsigned read of the word: kept for the match (no fold with the compare above) */
            hp = (u32)obj->f80;
            spawn_value = hp <= 0x53EC60U;
            if (hp <= 0x557300U) {
                spawn_value = 2;
            }
            if (hp <= 0x225510U) {
                spawn_value = 3;
            }
            func_8010BA40(obj, 0, spawn_value);
            func_8010BA40(obj, 1, spawn_value);
            func_8001A008(0x1A5, 0, 0);
            return;
        }
        *(s16 *)((u8 *)obj + 0x4E4) = (s16)(cnt - 1); /* PS1-layout */
    }
}

u8 *func_80031518(void);
extern u8 D_8011BD60[4];
extern s16 D_8011BD64[4];
/* The two (x, z) halfword pairs at 0x8011BD6C (8 bytes) that the data split cuts into D_8011BD6C and D_8011BD6E (the z of pair v is read through the second symbol): v is 0 or 1. */
extern s16 D_8011BD6C[4];
extern s16 D_8011BD6E[3];

/* Rotates an offset by f56 plus or minus D_8011BD64[angle_idx] (func_80030150 rounds it),
 * then takes a record from the func_80031518 pool: f00 = 3, pos from the f180 point
 * D_8011BD60[slot] with y - 8, func_8002FFC4 with the slot's D_8011BD6C pair, and
 * f44 / f48 from the rounded offset shifted left 8. */
void func_8010BA40(StgRec *obj, s32 slot, s32 angle_idx) {
    StgPos32Arr offs;
    StgPosArr pt;
    StgRec *o;

    /* the call is written in each arm: a shared angle local compiles to a shorter sequence */
    if (slot == 0) {
        Offset_rotate_y(offs.values, (obj->f56 - D_8011BD64[angle_idx]) & 0xFFF, 0x400, 0, 0);
    } else {
        Offset_rotate_y(offs.values, (obj->f56 + D_8011BD64[angle_idx]) & 0xFFF, 0x400, 0, 0);
    }
    func_80030150(offs.values, pt.values);
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 4;
        o->pos.x = obj->f180[D_8011BD60[slot]].vx;
        o->pos.y = obj->f180[D_8011BD60[slot]].vy - 8;
        o->pos.z = obj->f180[D_8011BD60[slot]].vz;
        o->f1C = (u32)(s32)o->pos.x << 0x10;
        o->f20 = (u32)(s32)o->pos.y << 0x10;
        o->f24 = (u32)(s32)o->pos.z << 0x10;
        func_8002FFC4((s16 *)&o->pos, (s32 *)((u8 *)o + 0x1C) /* PS1-layout */, obj->f56, D_8011BD6C[slot * 2], 0, D_8011BD6E[slot * 2]);
        o->f44 = (u32)(s32)pt.point.x << 8;
        o->f46 = 0x3000;
        o->f48 = (u32)(s32)pt.point.z << 8;
        o->f4C = 0;
        o->f4E = 0;
        o->f50 = 0;
    }
}

void func_8010BC84(StgRec *r, s32 v);

/* Count down sub-record f04 and periodically call func_8010BC84 for two indices,
 * advance f06 modulo four and play sound 0x1A9. The object kind is unknown. */
void func_8010BC00(StgRec *obj) {
    StgTabRec *tab = (StgTabRec *)obj->f4E0; /* PS1-layout */

    if (tab->f04 == 0) {
        tab->f04 = 2;
        func_8010BC84(obj, tab->f06);
        func_8010BC84(obj, tab->f06 + 4);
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

/* Rotates an offset by f56 plus a random D_8011BD9C entry (func_80030150 rounds it), then
 * takes a record from the func_80031518 pool: f00 = 3, pos from f180[5] with y minus
 * D_8011BD94[v & 3], func_8002FFC4 with the D_8011BD74 pair v, f44 / f48 from the rounded
 * offset shifted left 8 and f46 from a random D_8011BDAC entry. */
void func_8010BC84(StgRec *r, s32 v) {
    s32 offs[4];
    s16 pt[4]; /* the fourth halfword is the pad of the 8-byte position pair; it fills the frame */
    StgRec *o;

    Offset_rotate_y(offs, (r->f56 + D_8011BD9C[rand() & 7]) & 0xFFF, 0x400, 0, 0);
    func_80030150(offs, pt);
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
        o->f44 = (u32)(u16)pt[0] << 8;
        o->f46 = D_8011BDAC[rand() & 7];
        o->f48 = (u32)(u16)pt[2] << 8;
        o->f4C = 0;
        o->f4E = 0;
        o->f50 = 0;
    }
}

/* Allocate a record with f03 == 6 at stored vector 10, targeting the player sub-record.
 * Build its matrix from random rotation and constant scale. The record role is not identified. */
void func_8010BE04(StgRec *obj) {
    VECTOR record;
    SVECTOR object_rec;
    MATRIX *m;
    StgRec *o;

    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 1;
        o->f03 = 6;
        o->f02 = 0;
        o->fB8 = PS1_A((u8 *)((PL_WORK *)D_800B51B0) + 0x3A8) /* PS1-layout */;
        o->pos.x = obj->f180[10].vx;
        o->pos.y = obj->f180[10].vy - 0x100;
        o->pos.z = obj->f180[10].vz;
        o->f1C = (u32)(s32)o->pos.x << 0x10;
        o->f20 = (u32)(s32)o->pos.y << 0x10;
        o->f24 = (u32)(s32)o->pos.z << 0x10;
        object_rec.vz = 0; /* the zero rotation store stays before the random calls: after the second one four lines change */
        object_rec.vx = -(rand() & 0x3FF);
        m = (MATRIX *)((u8 *)o + 0x8C); /* PS1-layout */
        object_rec.vy = rand() & 0xFFF;
        RotMatrixYXZ(&object_rec, m);
        record.vz = 0x200; /* scale stores in z, y, x order: x, y, z changes two lines */
        record.vy = 0x200;
        record.vx = 0x200;
        ScaleMatrix(m, &record);
    }
}

/* Update the object through func_8010B7A4, then advance its animation.
 * The object kind is not identified. */
void func_8010BEF0(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    func_8010B7A4(record_bytes);
    func_80032488(record_bytes);
}

void func_8010C30C(StgRec *, u8 *);
extern u32 D_8011BDBC[];
typedef void StgFnScene3(StgRec *, StgRec *, u32 *);

/* Save the transform, dispatch f08 with the scene and +0x440 sub-record,
 * select or advance animation, then copy stored vectors through func_8010C30C.
 * The object and handler table are not identified. */
void func_8010BF20(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->fAD = obj->fAC;
    PS1_FN(StgFnScene3, D_8011BDBC[obj->f08])(obj, (StgRec *)D_800C4C48, (u32 *)((u8 *)obj + 0x440) /* PS1-layout */);
    if ((u8)obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, (u8)obj->fAC, obj->f0D);
    } else {
        func_80032488(obj);
    }
    func_8010C30C(obj, (u8 *)obj + 0x440 /* PS1-layout */);
}
s32 func_80105A0C(StgRec *arg0, s32 arg1, void *arg2);

/* Initialize object flags, animation fields and movement; store the record
 * returned by func_80105A0C in the supplied sub-record, then advance f08.
 * The scene argument is unused; the object kind is not identified. */
#ifdef NON_MATCHING
void func_8010C014(StgRec *obj, StgRec *unused_1, u32 *sub) {
    obj->f00 = obj->f00 | 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    obj->f15E = 0x4210;
    obj->fAD = 0xFF;
    obj->f78 = 0;
    obj->fAC = 0;
    obj->f44 = 0x300;
    obj->f46 = 0;
    obj->f48 = 0;
    obj->f0C = 0;
    obj->f0D = 0;
    *sub = func_80105A0C(obj, 2, (u8 *)sub + 4); /* PS1-layout */
    obj->f09 = 0;
    obj->f08 = obj->f08 + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80109334", func_8010C014);
#endif


void func_8003187C(u8 *arg0);

/* Step f09 using the supplied scene state and counter, releasing the sub-record
 * object through func_8003187C between scene transitions. The object kind is unknown. */
void func_8010C0C0(StgRec *obj, StgRec *scene, u32 *sub) {
    switch (obj->f09) {
    case 0:
        if (scene->f09 == 0 && scene->f10 >= 0x3C) {
            func_8002FEA4((u8 *)obj, 0x100, 0, 0);
            return;
        }
        if (scene->f09 == 1) {
            if (scene->f10 != 1) {
                return;
            }
            obj->f09 += 1;
            return;
        }
        return;
    case 1:
        func_8003187C(PS1_P(u8, *sub));
        obj->f09 += 1;
        return;
    case 2:
        if (scene->f09 == 5) {
            obj->f09 = 0;
            obj->f08 += 1;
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

/* Copy nine stored vectors beginning at object +0x188 to sub-record +4.
 * The destination sub-record role is not identified. */
void func_8010C30C(StgRec *obj, u8 *record_bytes) {
    s8 i; /* matching: a signed-byte loop index (an s32 i changes 22 lines and the size); asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    s32 off;

    i = 0;
    do {
        off = i * 8; /* the source offset is a separate local and the destination recomputes i * 8: this keeps the two address adds in the original operand order */
        *(Bytes8 *)(record_bytes + i * 8 + 4) = *(Bytes8 *)((u8 *)obj + off + 0x188); /* PS1-layout */
        i++;
    } while (i < 9);
}
