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

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD (unsigned), then switches on f08 with t = rec + 0x4E0.
 * 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAC = 6, fAD = 0xFF, f78 = 0, t f02 = 0x37, t f00 = 0, func_801072E0(rec, t, 0), func_80107308(rec, t, 0), f08++, then as 1.
 * 1: f08++ when t f00 == 0x92. 2: fAC = 7, t f02 = 0, f08++. 3: f08++ when fA7 == -1. 4: fAC = 8, f08++. 5: nothing.
 * Then t f00 += 1 and, by D_800C4C58: 0x1E, 0x37, 0x91: func_80107308(rec, t, 1); 0x87: func_801072E0(rec, t, 1) and func_80107308(rec, t, 0); 0x2D, 0xAF: func_80107308(rec, t, 0).
 * Then func_80107330(rec, t). If fAC differs from fAD, func_800322A8(rec, fAC, t f02); else func_80032488(rec). */
#ifdef NON_MATCHING
void func_8010702C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTabRec *t;
    u8 a;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->fAD = *(u8 *)&obj->fAC; /* fAC is s8 in StgRec; the original loads it unsigned */
    t = (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        obj->f15E = 0x4210;
        obj->fAC = 6;
        obj->fAD = 0xFF;
        obj->f78 = 0;
        t->f02 = 0x37;
        t->f00 = 0;
        func_801072E0(obj, (StgInitA *)t, 0);
        func_80107308(obj, (StgInitB *)t, 0);
        obj->f08 += 1;
        /* fall through */
    case 1:
        if (t->f00 == 0x92) {
            obj->f08 += 1;
        }
        break;
    case 2:
        obj->fAC = 7;
        t->f02 = 0;
        obj->f08 += 1;
        break;
    case 3:
        if (obj->fA7 == -1) {
            obj->f08 += 1;
        }
        break;
    case 4:
        obj->fAC = 8;
        obj->f08 += 1;
        break;
    case 5: /* empty arm kept: the jump table has six entries */
        break;
    }
    *(u16 *)t += 1; /* PS1-layout: a bare halfword store; a struct-field store lets cc1 hoist the D_800C4C58 load above it */
    switch (D_800C4C58) { /* the arms with identical bodies (0x1E, 0x37, 0x91) are kept apart: merged, cc1 compiles them to one shared block */
    case 0x1E:
        func_80107308(obj, (StgInitB *)t, 1);
        break;
    case 0x37:
        func_80107308(obj, (StgInitB *)t, 1);
        break;
    case 0x87:
        func_801072E0(obj, (StgInitA *)t, 1);
        func_80107308(obj, (StgInitB *)t, 0);
        break;
    case 0x91:
        func_80107308(obj, (StgInitB *)t, 1);
        break;
    case 0xAF:
    case 0x2D:
        func_80107308(obj, (StgInitB *)t, 0);
        break;
    }
    func_80107330((u8 *)obj, t);
    a = *(u8 *)&obj->fAC;
    if (a != obj->fAD) {
        func_800322A8((u8 *)obj, a, t->f02);
        return;
    }
    func_80032488(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_8010702C);
#endif

extern u32 D_8011B5F8[];
/* Resets the first script cursor of cursor: fE = fC = 0, fD = -1, f04 = D_8011B5F8[script_index]. */
void func_801072E0(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8011B5F8[script_index];
}

extern u32 D_8011B600[];
/* Resets the second script cursor of cursor: f11 = fF = 0, f10 = -1, f08 = D_8011B600[script_index]. */
void func_80107308(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8011B600[script_index];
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
/* Steps the two byte scripts of cur (first at f04 and fE, second at f08 and f11): next byte 0x7E holds, 0x7F wraps to 0, else advances. When the byte read (fC, then fF) differs from the previous one (fD, then f10), calls func_8002D320(rec f88, 0x110010, func_8002D404(byte, 0x33, 0x37, 5)) (0x130012 for the second). */
void func_80107330(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *cursor = (StgScriptCur *)cur;
    /* NEEDED (formlint plain variants): local idx: s8 -> s32: 16 differing lines.
     */
    s8 idx;
    /* NEEDED (formlint plain variants): local idx2: s8 -> s32: 18 differing lines, size 328 -> 320
     * B.
     */
    s8 idx2;

    idx = cursor->fE;
    /* NEEDED (formlint plain variants): reread cursor->f04 x3 cached in a new local of the field's
     * own type: 8 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f04)[idx + 1] == 0x7F) {
            cursor->fE = 0;
        } else {
            cursor->fE = idx + 1;
        }
    }
    cursor->fC = PS1_P(u8, cursor->f04)[cursor->fE];
    if ((s8)cursor->fC != cursor->fD) {
        func_8002D320(obj->f88, 0x110010, func_8002D404((s8)cursor->fC, 0x33, 0x37, 5));
    }
    cursor->fD = cursor->fC;
    idx2 = cursor->f11;
    /* NEEDED (formlint plain variants): reread cursor->f08 x3 cached in a new local of the field's
     * own type: 7 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f08)[idx2 + 1] == 0x7F) {
            cursor->f11 = 0;
        } else {
            cursor->f11 = idx2 + 1;
        }
    }
    cursor->fF = PS1_P(u8, cursor->f08)[cursor->f11];
    if ((s8)cursor->fF != cursor->f10) {
        func_8002D320(obj->f88, 0x130012, func_8002D404((s8)cursor->fF, 0x33, 0x37, 5));
    }
    cursor->f10 = cursor->fF;
}

extern u32 D_8011B618[];

/* Clears bytes +4 and +5 of cursor_bytes and sets the word at +8 = D_8011B618[script_index]. */
#ifdef NON_MATCHING
void func_80107478(u8 *cursor_bytes, s32 script_index) {
    u32 word;

    cursor_bytes[4] = 0; /* PS1-layout: fields of the enclosing record */
    /* device: carry temp across a store, refused 2026-11-02 */
    word = D_8011B618[script_index];
    cursor_bytes[5] = 0; /* PS1-layout: fields of the enclosing record */
    *(u32 *)(cursor_bytes + 8) = word; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107478);
#endif

extern u32 D_8011B63C[];

/* Clears bytes +6 and +7 of cursor_bytes and sets the word at +0xC = D_8011B63C[script_index]. */
#ifdef NON_MATCHING
void func_80107498(u8 *cursor_bytes, s32 script_index) {
    u32 word;

    cursor_bytes[6] = 0; /* PS1-layout: fields of the enclosing record */
    /* device: carry temp across a store, refused 2026-11-02 */
    word = D_8011B63C[script_index];
    cursor_bytes[7] = 0; /* PS1-layout: fields of the enclosing record */
    *(u32 *)(cursor_bytes + 0xC) = word; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107498);
#endif

/* The script cursors (two text streams) at 0x4 of the sub-record handed to func_801074B8 (PS1-layout, as the setters above). */
typedef struct {
    u8 pad0[4];
    s8 f4, f5, f6, f7;
    u32 f8, fC;
} StgTxtCur;
PS1_LAYOUT(StgTxtCur, 0x10);

/* Steps two text scripts of record_bytes (first: pointer f8, index f4, wait f5; second: pointer fC, index f6, wait f7). When the wait byte is 0 and the byte at the index is not 0x7E: (a 0x7F byte first resets the index to 0) calls func_8002D320(rec f88, 0x110010 (0x130012 for the second), func_8002D404(byte, 0x33, 0x37, 5)), loads the wait from the next byte and advances the index by 2. A nonzero wait is decremented. */
void func_801074B8(u8 *obj_bytes, u8 *record_bytes) {
    StgTxtCur *t = (StgTxtCur *)record_bytes;

    /* The text pointer is re-read at every use (a local copy changes the register use and the load order). */
    if (t->f5 == 0) {
        if (PS1_P(s8, t->f8)[t->f4] != 0x7E) {
            if (PS1_P(s8, t->f8)[t->f4] == 0x7F) {
                t->f4 = 0;
            }
            func_8002D320(((StgRec *)obj_bytes)->f88, 0x110010, func_8002D404(PS1_P(s8, t->f8)[t->f4], 0x33, 0x37, 5));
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
            func_8002D320(((StgRec *)obj_bytes)->f88, 0x130012, func_8002D404(PS1_P(s8, t->fC)[t->f6], 0x33, 0x37, 5));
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

/* State handler with t = rec + 0x4E0 and scene = D_800C4C48. Copies pos, fix, rot to pos2, fix2, rot2, then switches on f08.
 * 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, f78, f44, f46, f48, f0C, f0D = 0, func_80107478(t, 0), func_80107498(t, 0), func_800322A8(rec, 1, 0), f08++.
 * 2: f48 = 0x20, f08++, then as 3: func_8002FEA4(rec, f48, 0, 0), func_80032488(rec). 1 and 4: func_80033A28(rec), func_8003346C(rec).
 * If scene byte +9 == 6: by the scene word at +0x10: 0x2D, 0xA0, 0xC8: func_80107478(t, 1); 0x35, 0xA8, 0xD0: func_80107478(t, 0); 0x41: func_80107498(t, 2); 0x96, 0xE6: func_80107498(t, 0); 0xDA: func_80107498(t, 1). Then func_801074B8(rec, t). */
#ifdef NON_MATCHING
void func_8010761C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *t;
    u8 *sc;
    s32 v;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    sc = D_800C4C48;
    t = (u8 *)obj + 0x4E0; /* PS1-layout */
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        obj->f15E = 0x4210;
        obj->f78 = 0;
        obj->f44 = 0;
        obj->f46 = 0;
        obj->f48 = 0;
        obj->f0C = 0;
        obj->f0D = 0;
        func_80107478(t, 0);
        func_80107498(t, 0);
        func_800322A8((u8 *)obj, 1, 0);
        obj->f08 += 1;
        break;
    case 2:
        obj->f48 = 0x20;
        obj->f08 += 1;
        /* fall through */
    case 3:
        func_8002FEA4((u8 *)obj, obj->f48, 0, 0);
        func_80032488(obj);
        break;
    case 1:
    case 4:
        func_80033A28((u8 *)obj);
        func_8003346C((u8 *)obj);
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
        func_801074B8((u8 *)obj, t);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_8010761C);
#endif

void func_80107AEC(void *arg0, void *arg1);
extern u32 D_8011B648[];

/* Per-frame step of a stage object: runs the handler D_8011B648[f09], calls func_80032488 when f0D is 0,
 * then calls func_80107AEC with the record and the block at +0x4E0. */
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

/* Init: f158 = 0x02000200, word at f15C = 0x42100200, f00 |= 2, func_8002F9C4(rec, 0), func_800322A8(rec, 1, 0), func_80107AA4(rec, rec + 0x4E0, 6), f0D = 0, f09++. */
#ifdef NON_MATCHING
void func_801078F0(StgRec *obj) {
    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x42100200; /* PS1-layout */
    obj->f00 |= 0x2;
    func_8002F9C4((u8 *)obj, 0);
    func_800322A8((u8 *)obj, 1, 0);
    func_80107AA4(obj, (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */, 6);
    obj->f0D = 0;
    obj->f09 += 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_801078F0);
#endif

/* By D_800C4C58 with t = rec + 0x4E0: 0x1E: func_800322A8(rec, 2, 0) and func_80107AA4(rec, t, 0); 0x2D: func_80107AA4(.., 1); 0x5F: 2; 0x64: 3; 0x78: func_800322A8(rec, 3, 0); 0x8C: func_80107AA4(.., 4); 0xBE: func_80107AA4(.., 5).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80107970(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *record_bytes = (u8 *)r;
    StgTabRec *t = (StgTabRec *)(record_bytes + 0x4E0) /* PS1-layout */;

    switch (D_800C4C58) {
    case 0x1E:
        func_800322A8(record_bytes, 2, 0);
        func_80107AA4((StgRec *)record_bytes, t, 0);
        break;
    case 0x2D:
        func_80107AA4((StgRec *)record_bytes, t, 1);
        break;
    case 0x5F:
        func_80107AA4((StgRec *)record_bytes, t, 2);
        break;
    case 0x64:
        func_80107AA4((StgRec *)record_bytes, t, 3);
        break;
    case 0x78:
        func_800322A8(record_bytes, 3, 0);
        break;
    case 0x8C:
        func_80107AA4((StgRec *)record_bytes, t, 4);
        break;
    case 0xBE:
        func_80107AA4((StgRec *)record_bytes, t, 5);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107970);
#endif

extern u32 D_8011B700[];
extern u32 D_8011B71C[];

/* Resets the halfword scripts of t: f04 = f00 = f0A = f06 = 0, f08 = f02 = -1, f0C = D_8011B700[script_index], f10 = D_8011B71C[script_index]. */
void func_80107AA4(StgRec *unused, StgTabRec *t, s32 script_index) {
    t->f04 = 0;
    t->f00 = 0;
    t->f0A = 0;
    t->f06 = 0;
    t->f08 = -1;
    t->f02 = -1;
    t->f0C = D_8011B700[script_index];
    t->f10 = D_8011B71C[script_index];
}

/* Steps the two halfword scripts of t (first: pointer f0C, index f04; second: pointer f10, index f0A): next halfword 0x3FFF holds, 0x7FFF wraps to 0, else advances. The halfword read (f00, then f06) is compared with the previous one (f02, then f08); when it differs, calls func_8002D320(rec f88, 0x110010 (0x130012 for the second), func_8002D404(value, 0x33, 0x37, 5)). The previous value is then updated. */
void func_80107AEC(void *owner_bytes, void *cursor_bytes) {
    StgTabRec *t = (StgTabRec *)cursor_bytes;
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
        func_8002D320(((StgRec *)owner_bytes)->f88, 0x110010, func_8002D404((s16)val, 0x33, 0x37, 5));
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
        func_8002D320(((StgRec *)owner_bytes)->f88, 0x130012, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f08 = (s16)t->f06;
}

void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
void func_80107EF8(u8 *rec, void *cur);
extern u8 D_800C4C51;

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD (unsigned), then switches on f08 with t = rec + 0x4E0.
 * 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAC = 1, f78 = 0, fAD = 0xFF, t f02 = 0, func_80107EA8(rec, t, 0), func_80107ED0(rec, t, 0), f08++.
 * 1: fAD = 0xFF; if D_800C4C51 == 3 and D_800C4C58 == 0xA: func_80107EA8(rec, t, 2), f08++.
 * 2: by D_800C4C58: 0x1E, 0x46: func_80107ED0(rec, t, 2); 0x32: func_80107EA8(rec, t, 2); 0x8C: func_80107EA8(rec, t, 2) and then as 0x3C: func_80107ED0(rec, t, 1).
 * Then func_80107EF8(rec, t). If fAC differs from fAD, func_800322A8(rec, fAC, t f02); else func_80032488(rec). */
#ifdef NON_MATCHING
void func_80107C38(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTabRec *t;
    u8 a;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->fAD = *(u8 *)&obj->fAC; /* fAC is s8 in StgRec; the original loads it unsigned */
    t = (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        obj->f15E = 0x4210;
        obj->fAC = 1;
        obj->f78 = 0;
        obj->fAD = 0xFF;
        t->f02 = 0;
        func_80107EA8(obj, (StgInitA *)t, 0);
        func_80107ED0(obj, (StgInitB *)t, 0);
        obj->f08 += 1;
        break;
    case 1:
        obj->fAD = 0xFF;
        if (D_800C4C51 == 3 && D_800C4C58 == 0xA) {
            func_80107EA8(obj, (StgInitA *)t, 2);
            obj->f08 += 1;
        }
        break;
    case 2:
        switch (D_800C4C58) { /* 0x1E and 0x46 have identical bodies, kept apart as in the original layout */
        case 0x1E:
            func_80107ED0(obj, (StgInitB *)t, 2);
            break;
        case 0x32:
            func_80107EA8(obj, (StgInitA *)t, 2);
            break;
        case 0x46:
            func_80107ED0(obj, (StgInitB *)t, 2);
            break;
        case 0x8C:
            func_80107EA8(obj, (StgInitA *)t, 2);
            /* fall through */
        case 0x3C:
            func_80107ED0(obj, (StgInitB *)t, 1);
            break;
        }
        break;
    }
    func_80107EF8((u8 *)obj, t);
    a = *(u8 *)&obj->fAC;
    if (a != obj->fAD) {
        func_800322A8((u8 *)obj, a, t->f02);
        return;
    }
    func_80032488(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80107C38);
#endif

extern u32 D_8011B774[];
/* Resets the first script cursor of cursor: fE = fC = 0, fD = -1, f04 = D_8011B774[script_index]. */
void func_80107EA8(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8011B774[script_index];
}

extern u32 D_8011B780[];
/* Resets the second script cursor of cursor: f11 = fF = 0, f10 = -1, f08 = D_8011B780[script_index]. */
void func_80107ED0(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8011B780[script_index];
}

/* Steps the two byte scripts of cur (first at f04 and fE, second at f08 and f11): next byte 0x7E holds, 0x7F wraps to 0, else advances. When the byte read (fC, then fF) differs from the previous one (fD, then f10), calls func_8002D320(rec f88, 0x10000F, func_8002D404(byte, 0x33, 0x37, 5)) (0x120011 for the second). */
void func_80107EF8(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *cursor = (StgScriptCur *)cur;
    /* NEEDED (formlint plain variants): local idx: s8 -> s32: 16 differing lines.
     */
    s8 idx;
    /* NEEDED (formlint plain variants): local idx2: s8 -> s32: 18 differing lines, size 328 -> 320
     * B.
     */
    s8 idx2;

    idx = cursor->fE;
    /* NEEDED (formlint plain variants): reread cursor->f04 x3 cached in a new local of the field's
     * own type: 8 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f04)[idx + 1] == 0x7F) {
            cursor->fE = 0;
        } else {
            cursor->fE = idx + 1;
        }
    }
    cursor->fC = PS1_P(u8, cursor->f04)[cursor->fE];
    if ((s8)cursor->fC != cursor->fD) {
        func_8002D320(obj->f88, 0x10000F, func_8002D404((s8)cursor->fC, 0x33, 0x37, 5));
    }
    cursor->fD = cursor->fC;
    idx2 = cursor->f11;
    /* NEEDED (formlint plain variants): reread cursor->f08 x3 cached in a new local of the field's
     * own type: 7 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f08)[idx2 + 1] == 0x7F) {
            cursor->f11 = 0;
        } else {
            cursor->f11 = idx2 + 1;
        }
    }
    cursor->fF = PS1_P(u8, cursor->f08)[cursor->f11];
    if ((s8)cursor->fF != cursor->f10) {
        func_8002D320(obj->f88, 0x120011, func_8002D404((s8)cursor->fF, 0x33, 0x37, 5));
    }
    cursor->f10 = cursor->fF;
}

void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
void func_8010837C(u8 *rec, void *cur);

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD (unsigned), then switches on f08 with t = rec + 0x4E0 and scene = D_800C4C48.
 * 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAC = 1, f78 = 0, fAD = 0xFF, t f02 = 0, func_8010832C(rec, t, 1), func_80108354(rec, t, 0), f08++.
 * 1: fAD = 0xFF; if D_800C4C51 == 3: D_800C4C58 == 0x37 gives func_8010832C(rec, t, 3); 0x41 gives func_80108354(rec, t, 2) and f08++.
 * 2: if D_800C4C51 == 3 and D_800C4C58 == 0x73: func_80108354(rec, t, 0); else if scene byte +9 == 4 and scene word +0x10 == 1: fAC = 2, func_8010832C(rec, t, 1), func_80108354(rec, t, 1), f08++.
 * 3: by D_800C4C58: 0x28, 0xA: func_80108354(rec, t, 3); 0x4B, 0x1E: func_80108354(rec, t, 1); 0x5A: func_8010832C(rec, t, 3).
 * Then func_8010837C(rec, t). If fAC differs from fAD, func_800322A8(rec, fAC, t f02); else func_80032488(rec). */
#ifdef NON_MATCHING
void func_80108040(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTabRec *t;
    u8 *sc;
    u8 a;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    sc = D_800C4C48;
    obj->fAD = *(u8 *)&obj->fAC; /* fAC is s8 in StgRec; the original loads it unsigned */
    t = (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        obj->f15E = 0x4210;
        obj->fAC = 1;
        obj->f78 = 0;
        obj->fAD = 0xFF;
        t->f02 = 0;
        func_8010832C(obj, (StgInitA *)t, 1);
        func_80108354(obj, (StgInitB *)t, 0);
        obj->f08 += 1;
        break;
    case 1:
        obj->fAD = 0xFF;
        if (D_800C4C51 == 3) {
            if (D_800C4C58 == 0x37) {
                func_8010832C(obj, (StgInitA *)t, 3);
            } else if (D_800C4C58 == 0x41) {
                func_80108354(obj, (StgInitB *)t, 2);
                obj->f08 += 1;
            }
        }
        break;
    case 2:
        if (D_800C4C51 == 3 && D_800C4C58 == 0x73) {
            func_80108354(obj, (StgInitB *)t, 0);
        } else if (sc[9] == 4) {
            if (*(u32 *)(sc + 0x10) == 1) { /* PS1-layout */
                obj->fAC = 2;
                func_8010832C(obj, (StgInitA *)t, 1);
                func_80108354(obj, (StgInitB *)t, 1);
                obj->f08 += 1;
            }
        }
        break;
    case 3:
        switch (D_800C4C58) {
        case 0x28:
        case 0xA:
            func_80108354(obj, (StgInitB *)t, 3);
            break;
        case 0x4B:
        case 0x1E:
            func_80108354(obj, (StgInitB *)t, 1);
            break;
        case 0x5A:
            func_8010832C(obj, (StgInitA *)t, 3);
            break;
        }
        break;
    }
    func_8010837C((u8 *)obj, t);
    a = *(u8 *)&obj->fAC;
    if (a != obj->fAD) {
        func_800322A8((u8 *)obj, a, t->f02);
        return;
    }
    func_80032488(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108040);
#endif

extern u32 D_8011B7F4[];
/* Resets the first script cursor of cursor: fE = fC = 0, fD = -1, f04 = D_8011B7F4[script_index]. */
void func_8010832C(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8011B7F4[script_index];
}

extern u32 D_8011B804[];
/* Resets the second script cursor of cursor: f11 = fF = 0, f10 = -1, f08 = D_8011B804[script_index]. */
void func_80108354(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8011B804[script_index];
}

/* Steps the two byte scripts of cur (first at f04 and fE, second at f08 and f11): next byte 0x7E holds, 0x7F wraps to 0, else advances. When the byte read (fC, then fF) differs from the previous one (fD, then f10), calls func_8002D320(rec f88, 0x10000F, func_8002D404(byte, 0x33, 0x37, 5)) (0x120011 for the second). */
void func_8010837C(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *cursor = (StgScriptCur *)cur;
    /* NEEDED (formlint plain variants): local idx: s8 -> s32: 16 differing lines.
     */
    s8 idx;
    /* NEEDED (formlint plain variants): local idx2: s8 -> s32: 18 differing lines, size 328 -> 320
     * B.
     */
    s8 idx2;

    idx = cursor->fE;
    /* NEEDED (formlint plain variants): reread cursor->f04 x3 cached in a new local of the field's
     * own type: 8 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f04)[idx + 1] == 0x7F) {
            cursor->fE = 0;
        } else {
            cursor->fE = idx + 1;
        }
    }
    cursor->fC = PS1_P(u8, cursor->f04)[cursor->fE];
    if ((s8)cursor->fC != cursor->fD) {
        func_8002D320(obj->f88, 0x10000F, func_8002D404((s8)cursor->fC, 0x33, 0x37, 5));
    }
    cursor->fD = cursor->fC;
    idx2 = cursor->f11;
    /* NEEDED (formlint plain variants): reread cursor->f08 x3 cached in a new local of the field's
     * own type: 7 differing lines, size 328 -> 324 B.
     */
    if (PS1_P(s8, cursor->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f08)[idx2 + 1] == 0x7F) {
            cursor->f11 = 0;
        } else {
            cursor->f11 = idx2 + 1;
        }
    }
    cursor->fF = PS1_P(u8, cursor->f08)[cursor->f11];
    if ((s8)cursor->fF != cursor->f10) {
        func_8002D320(obj->f88, 0x120011, func_8002D404((s8)cursor->fF, 0x33, 0x37, 5));
    }
    cursor->f10 = cursor->fF;
}

extern u32 D_8011B820[];

/* Clears bytes +4 and +5 of cursor_bytes and sets the word at +8 = D_8011B820[script_index]. */
#ifdef NON_MATCHING
void func_801084C4(u8 *cursor_bytes, s32 script_index) {
    u32 word;

    cursor_bytes[4] = 0; /* PS1-layout: fields of the enclosing record */
    /* device: carry temp across a store, refused 2026-11-02 */
    word = D_8011B820[script_index];
    cursor_bytes[5] = 0; /* PS1-layout: fields of the enclosing record */
    *(u32 *)(cursor_bytes + 8) = word; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_801084C4);
#endif

extern u32 D_8011B83C[];

/* Clears f06 and f07 of r and sets the word at f0C = D_8011B83C[arg1]. */
#ifdef NON_MATCHING
void func_801084E4(StgRec *r, s32 arg1) {
    u32 word;

    r->f06 = 0;
    /* device: carry temp across a store, refused 2026-11-02 */
    word = D_8011B83C[arg1];
    r->f07 = 0;
    *(u32 *)((u8 *)r + 0xC) = word; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_801084E4);
#endif

/* Steps two text scripts of record_bytes (first: pointer f8, index f4, wait f5; second: pointer fC, index f6, wait f7). When the wait byte is 0 and the byte at the index is not 0x7E: (a 0x7F byte first resets the index to 0) calls func_8002D320(rec f88, 0x10000F (0x120011 for the second), func_8002D404(byte, 0x33, 0x37, 5)), loads the wait from the next byte and advances the index by 2. A nonzero wait is decremented. */
void func_80108504(u8 *obj_bytes, u8 *record_bytes) {
    StgTxtCur *t = (StgTxtCur *)record_bytes;

    /* The text pointer is re-read at every use (a local copy changes the register use and the load order). */
    if (t->f5 == 0) {
        if (PS1_P(s8, t->f8)[t->f4] != 0x7E) {
            if (PS1_P(s8, t->f8)[t->f4] == 0x7F) {
                t->f4 = 0;
            }
            func_8002D320(((StgRec *)obj_bytes)->f88, 0x10000F, func_8002D404(PS1_P(s8, t->f8)[t->f4], 0x33, 0x37, 5));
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
            func_8002D320(((StgRec *)obj_bytes)->f88, 0x120011, func_8002D404(PS1_P(s8, t->fC)[t->f6], 0x33, 0x37, 5));
            t->f7 = PS1_P(s8, t->fC)[t->f6 + 1];
            t->f6 = t->f6 + 2;
        }
    } else {
        t->f7 = t->f7 - 1;
    }
}

void func_80108504(u8 *arg0, u8 *arg1);

/* State handler with t = rec + 0x4E0 and scene = D_800C4C48. Copies pos, fix, rot to pos2, fix2, rot2, then switches on f08.
 * 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, f78, f44, f46, f48, f0C, f0D = 0, func_801084C4(t, 0), func_801084E4(t, 0), func_800322A8(rec, 3, 0), f08++.
 * 1 and 3: func_80032488(rec). 2: nothing.
 * Then by the scene word at +0x10: 0xA, 0x69: func_801084E4(t, 1); 0x55: func_801084E4(t, 0) and func_801084C4(t, 1); 0x96: func_801084E4(t, 0); 0xA0, 0xAA: func_801084C4(t, 1). Then func_80108504(rec, t). */
#ifdef NON_MATCHING
void func_80108668(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *t;
    u8 *sc;
    s32 v;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    t = (u8 *)obj + 0x4E0; /* PS1-layout */
    sc = D_800C4C48; /* the scene base is formed before the first switch in the original; reading it at the use site changes the code */
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is stored on top; kept for matching, a single final word changes code generation */
        obj->f15E = 0x4210;
        obj->f78 = 0;
        obj->f44 = 0;
        obj->f46 = 0;
        obj->f48 = 0;
        obj->f0C = 0;
        obj->f0D = 0;
        func_801084C4(t, 0);
        func_801084E4((StgRec *)t, 0);
        func_800322A8((u8 *)obj, 3, 0);
        obj->f08 += 1;
        break;
    case 1:
    case 3:
        func_80032488(obj);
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
    func_80108504((u8 *)obj, t);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108668);
#endif

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2, then switches on f08. 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, f78, f44, f46, f48, f0C, f0D = 0, func_800322A8(rec, 1, 0), f08++. 1: nothing. 2: func_80032488(rec). */
#ifdef NON_MATCHING
void func_80108864(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    switch (((StgRec *)h)->f08) {
    case 0:
        ((StgRec *)h)->f00 |= 2;
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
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
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108864);
#endif

/* If f08 == 0: f00 |= 2, func_8002F9C4(rec, NULL), f158 = 0x02000200, word at f15C = 0x42100200, f78 = 0, func_800322A8(rec, 0, 0), f08++; else func_80032488(rec). */
#ifdef NON_MATCHING
void func_80108998(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 0x2;
        func_8002F9C4((u8 *)h, NULL);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        ((StgRec *)h)->f78 = 0;
        func_800322A8((u8 *)h, 0, 0);
        ((StgRec *)h)->f08 += 1;
    } else {
        func_80032488((StgRec *)h);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108998);
#endif

typedef void StgFnArgs(StgRec *, void *, void *);
extern u32 D_8011B844[];
void func_801091EC(StgRec *, void *);

/* The per-frame step of an st17 stage object (queued-object table entry): the same step as the st0a and st1a ones with another
 * table (D_8011B844 by f08) and sub-record (the script cursor at f4E0). It saves the previous position, fixed-point position and
 * angle, copies fAC to fAD, calls the state handler, runs func_801091EC on the cursor, then func_800322A8 (animation change to
 * fAC; the cursor's halfword at +2 as the third argument) if fAC changed, else func_80032488 (the animation tick). h: the
 * object. The name stays: the object's role is not known.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0029ad971 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80108A28(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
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
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108A28);
#endif

void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);

/* Init: f00 |= 2, func_8002F9C4(arg0, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAC = 9, f78 = 0, fAD = 0xFF, the first two halfwords of arg2 = 0, func_8010919C(arg0, arg2, 6), func_801091C4(arg0, arg2, 9), f09 = 0, f08++. */
#ifdef NON_MATCHING
void func_80108B28(StgRec *arg0, void *unused, void *arg2) {
    arg0->f00 |= 0x2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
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
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010702C", func_80108B28);
#endif
