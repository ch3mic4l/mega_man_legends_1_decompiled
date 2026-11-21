#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
s32 func_8002D404(u32, s32, s32, u32);
void func_8002D320(u32, u32, s32);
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
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx);
void func_80032488(void *rec);
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
void func_80106EE4(u8 *rec, void *cur);
extern u8 D_800C4C48[];

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD, then switches on f08 (scene = D_800C4C48; scene byte +9 and word +0x10 are tested).
 * 0: f00 |= 2, func_8002F9C4(rec, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAC = 4, f78 = 0, fAD = 0xFF, the table at +0x4E0 gets f02 = 0, func_80106E94(.., 0) and func_80106EBC(.., 0), f08++.
 * 1: fAD = 0xFF; on byte 3 / word 0xA, func_80106EBC(.., 2), f08++.
 * 2: byte 3 / word 0x2D: func_80106E94(.., 2) and func_80106EBC(.., 0); byte 4 / word 1: func_80106E94(.., 1), func_80106EBC(.., 1), fAC = 5, f08++.
 * 3: fAD = 0xFF; on byte 4 / word 0xA, f08++.
 * 4: byte 5 / word 1: func_80106EBC(.., 3); byte 5 / word 0x1E: func_80106E94(.., 3). Then fA4 3, 0x11, 0x19, 0x20 sets scene byte +7 to 1, 2, 3, 4.
 * Finally func_80106EE4(rec, table); if fAC != fAD, func_800322A8(rec, fAC, table f02), else func_80032488(rec). */
/* FAKEMATCH(ps1-split, edited body): the scene byte +7 (the top byte of SceneRec f04, the state word) goes in through PS1_SET_WORD_BYTE (a byte store inside a declared word, R1, user 2026-11-19); byte +9 and the counter word as SceneRec f09 / f10 (no hand casts); functest st17_func_80106B70 */
void func_80106B70(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTabRec *tab;
    SceneRec *scene;
    /* NEEDED (formlint plain variants): local anim: u8 -> u32: 1 differing lines. local anim: u8 -> s32:
     * 1 differing lines.
     */
    u8 anim;
    s32 counter;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    scene = (SceneRec *)D_800C4C48;
    obj->fAD = obj->fAC;
    tab = (StgTabRec *)((u8 *)obj + 0x4E0) /* PS1-layout */;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        obj->f158 = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* the word store, then f15E on top: both stay for the match */
        obj->f15E = 0x4210;
        obj->fAC = 4;
        obj->f78 = 0;
        obj->fAD = 0xFF;
        tab->f02 = 0;
        func_80106E94(obj, (StgInitA *)tab, 0);
        func_80106EBC(obj, (StgInitB *)tab, 0);
        obj->f08 += 1;
        break;
    case 1:
        obj->fAD = 0xFF;
        if (scene->f09 == 3 && scene->f10 == 0xA) {
            func_80106EBC(obj, (StgInitB *)tab, 2);
            obj->f08 += 1;
        }
        break;
    case 2:
        if (scene->f09 == 3 && scene->f10 == 0x2D) {
            func_80106E94(obj, (StgInitA *)tab, 2);
            func_80106EBC(obj, (StgInitB *)tab, 0);
        } else if (scene->f09 == 4 && scene->f10 == 1) {
            func_80106E94(obj, (StgInitA *)tab, 1);
            func_80106EBC(obj, (StgInitB *)tab, 1);
            obj->fAC = 5;
            obj->f08 += 1;
        }
        break;
    case 3:
        obj->fAD = 0xFF;
        if (scene->f09 == 4 && scene->f10 == 0xA) {
            obj->f08 += 1;
        }
        break;
    case 4:
        if (scene->f09 == 5) {
            counter = scene->f10;
            if (counter == 1) {
                func_80106EBC(obj, (StgInitB *)tab, 3);
            } else if (counter == 0x1E) {
                func_80106E94(obj, (StgInitA *)tab, 3);
            }
        }
        switch (obj->fA4) {
        case 3:
            PS1_SET_WORD_BYTE(scene->f04, 3, 1); /* scene byte +7: the state word's top byte */
            break;
        case 0x11:
            PS1_SET_WORD_BYTE(scene->f04, 3, 2); /* scene byte +7: the state word's top byte */
            break;
        case 0x19:
            PS1_SET_WORD_BYTE(scene->f04, 3, 3); /* scene byte +7: the state word's top byte */
            break;
        case 0x20:
            PS1_SET_WORD_BYTE(scene->f04, 3, 4); /* scene byte +7: the state word's top byte */
            break;
        }
        break;
    }
    func_80106EE4((u8 *)obj, tab);
    anim = obj->fAC;
    if (anim != obj->fAD) {
        func_800322A8((u8 *)obj, anim, tab->f02);
        return;
    }
    func_80032488(obj);
}

extern u32 D_8011B5A4[];
/* Resets the first script cursor: fE = 0, fC = 0, fD = -1, f04 = D_8011B5A4[script_index]. */
void func_80106E94(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8011B5A4[script_index];
}

extern u32 D_8011B5B4[];
/* Resets the second script cursor: f11 = 0, fF = 0, f10 = -1, f08 = D_8011B5B4[script_index]. */
void func_80106EBC(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8011B5B4[script_index];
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
/* Steps the two byte scripts (f04 indexed by fE, f08 indexed by f11): the next byte 0x7E holds the index, 0x7F wraps it to 0, anything else advances it.
 * The byte at the index goes to fC (fF); when it differs from fD (f10), func_8002D320(rec f88, 0x110010 (0x130012), func_8002D404(byte, 0x33, 0x37, 5)) is called. fD (f10) then takes the byte. */
void func_80106EE4(u8 *rec, void *cur) {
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
