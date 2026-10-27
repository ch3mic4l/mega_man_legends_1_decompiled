#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgmove.h"
#include "stgturn.h"
#include "plwork.h"
#include "playerpos.h"
#include "actorhelpers.h"
#include "bearing.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8010BCC8(StgRec *arg0);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8011CCBC[];
extern u8 D_8011CDCC[];
extern u8 D_8011CDD8[];
extern u8 D_8011CE28[];
extern u8 D_8011CE68[];
extern u8 D_8011CEF0[];
void func_80100330(void);
extern s32 D_800989FC;
void func_801005F4(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void);
void func_8010071C(StgRec *arg0);
extern u32 D_8011DD64[];
void func_8010074C(StgRec *arg0);
void func_80100AF8(void);
s32 func_8002FE74(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];
void func_80100D14(s8 arg0);
void func_80103A48(u8 *arg0);
extern u8 D_8011DEA4[];
s32 func_80105190(StgRec *arg0);
void func_80105D20(StgRec *arg0);
void func_801063A4(StgRec *arg0);
u8 *func_80031618(void);
s32 func_8004B414(u8 *rec);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_80106424(StgRec *arg0);
extern u8 D_8011DF08[];
s32 func_80106C44(StgRec *arg0);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8011DF18[];
void func_801076FC(StgRec *arg0);
extern u32 D_8011DF34[];
void func_80107CDC(ObjHdr *h);
void func_80108098(StgRec *h);
void func_80063BC8(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void func_80108384(StgRec *arg0);
void func_80108C70(u8 *arg0);
extern u8 D_8011DFB8[];
s32 func_80109BB8(StgRec *arg0);
extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);
void func_80109ED4(ObjHdr *h);
s32 func_8003648C(void *arg0, u8 *arg1);
extern u32 D_8011DFC4[];
typedef void StgU8Fn(u8 *);
void func_8010A574(StgRec *arg0, s32 arg1);
void func_8010A9B0(u8 *arg0);
void func_8010B998(u8 *arg0);
void func_8010BE0C(StgRec *arg0);
void func_8010C470(StgRec *arg0);
extern u32 D_8011E060[];
void func_8010C5F8(StgRec *arg0);
void func_8010C6DC(StgRec *arg0);
void func_8010C6F8(StgRec *arg0);
void func_8010C720(StgRec *arg0);
s32 func_80048E6C(u8 *rec);
extern u32 D_8011E07C[];
void func_8010CAB4(StgRec *arg0);
void func_8010CC98(StgRec *arg0);
void func_8010D2FC(u8 *arg0);
extern u32 D_8011E09C[];
void func_8010D584(ObjHdr *h);
extern u32 D_8011E0D8[];
void func_8010DED8(StgRec *arg0);
void func_8010E248(StgRec *);
void func_8010E2C8(StgRec *);
void func_8010E208(StgRec *arg0);
void func_8010E3B0(StgRec *arg0);
void func_8010E460(StgRec *arg0);
s32 func_8010F8E8();
extern u32 D_8011E110[];
void func_8010EA34(StgRec *arg0);
s8 func_8010FA68();
extern u32 D_8011E128[];
void func_8010EDD4(StgRec *arg0);
extern u32 D_8011E134[];
void func_8010F020(StgRec *arg0);
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
extern u32 D_8011E154[];
void func_8010FBB8(ObjHdr *h);
void func_8005D6E8(u8 *);
s32 func_80112918(StgRec *);
void func_8001DA8C(u32 n);
extern u32 D_8011E168[];
extern s8 Game_stage;
void func_80110018(StgRec *arg0);
void func_8011396C(StgRec *arg0, StgFx *arg1);
void func_801139C4(StgRec *arg0, StgFx *arg1);
extern u32 D_8011E2BC[];
void func_80113A00(ObjHdr *h);
void func_80114394(StgRec *arg0);
extern u32 D_8011E2D8[];
void func_801143B4(ObjHdr *h);
void func_801149F0(StgRec *h);
void func_80114A10(StgRec *arg0);
void func_800398E0(s32 arg0);
s32 func_80031E60(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);

/* The block at 0xBC of the record (PS1-layout: offsets from 0xBC in the comments): flag halfword, state timer, effect counter, hit word, parent. */
typedef struct {
    u16 f00;        /* 0x00 (StgRec fBC) */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 (fC0), the state timer */
    u16 f06;        /* 0x06 (fC2), the effect counter */
    u8 f08;         /* 0x08 (fC4) */
    u8 pad09[0xB];
    u32 f14;        /* 0x14 (fD0), hit word */
    u8 pad18[0x1C];
    u32 f34;        /* 0x34 (fF0), address of the parent StgRec */
} StgBlkBC;
PS1_LAYOUT(StgBlkBC, 0x38);

void func_80115014(StgRec *arg0) {
    StgBlkBC *blk = (StgBlkBC *)((u8 *)arg0 + 0xBC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgPos savePos;
    StgPos saveRot;
    StgPos32 saveFix;
    u16 t; /* matching form: an s32 local changes the timer's unsigned halfword reads and the decrement/store scheduling (19 listing lines) */
    s32 turn;
    s32 hitMask;
    StgFx *fx;

    if (arg0->fD0 & 0x02000000) {
        blk->f08 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->f54 = 0;
        arg0->f56 = PS1_P(StgRec, blk->f34)->f56;
        arg0->f58 = 0xC00;
        arg0->f0E |= 0x10;
        blk->f04 = 0xA;
        blk->f06 = 0;
        blk->f00 = (blk->f00 & 0xFFEF) | 0x48;
        func_8001A050(0xC5, &arg0->pos);
    case 1:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t < 0) {
            arg0->state = 2;
            arg0->f44 = 0x100;
            blk->f08 = 0x20;
            blk->f04 = 0x14;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
            } else {
                func_8002FEA4((u8 *)arg0, -0x40, 0, 0);
            }
            break;
        }
    case 2:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
            /* matching: the halfword is read unsigned (lhu), then halved with its sign */
            s32 h = (s32)((u32)(u16)arg0->f44 << 16) >> 17;
            arg0->f44 = h;
            func_8002FEA4((u8 *)arg0, (h + 8) * 0x10, 0xA0, 0);
            break;
        }
        arg0->state = 3;
        arg0->f46 = 0xC;
        arg0->f4E = 4;
        arg0->f44 = 0x30;
        arg0->f4C = 0x10;
        blk->f04 = 8;
    case 3:
        if (blk->f04 != 0) {
            arg0->f44 = arg0->f44 + arg0->f4C;
            blk->f04 = blk->f04 - 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, 0, 0);
        if ((func_8004B414((u8 *)arg0) & 0x3F00) || (blk->f14 & 0x02000000)) {
            if (blk->f04 == 0) {
                arg0->state = 5;
                arg0->f0E |= 4;
                func_800398E0(0xA);
                func_8001A050(0xC6, &arg0->pos);
            }
        }
        if (func_80031E60((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)&((StgMove *)arg0)->fix, arg0->f56, 0x400) != 0) {
            arg0->state = 4;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)arg0, (arg0->f44 + 8) * 0x10, 0, 0);
        hitMask = func_8004B414((u8 *)arg0);
        arg0->f44 = (s32)((u32)(u16)arg0->f44 << 16) >> 17; /* matching: unsigned read (lhu) of f44, halved with its sign; stored after the call */
        if (hitMask & 0x3F00) {
            arg0->state = 5;
            arg0->f0E |= 4;
            func_800398E0(0xA);
            func_8001A050(0xC6, &arg0->pos);
        }
        if (arg0->f44 == 0) {
            arg0->state = 5;
            arg0->f0E |= 4;
        }
        break;
    case 5:
        if (!(arg0->f0E & 8)) {
            break;
        }
        turn = func_80031BEC(&PS1_P(StgRec, blk->f34)->f180[arg0->f0D], (SVECTOR *)&arg0->pos, arg0->f56, 0x20);
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if ((s16)turn != 0) {
            break;
        }
        arg0->state = 6;
        savePos = arg0->pos;
        saveFix = ((StgMove *)arg0)->fix;
        saveRot = ((StgMove *)arg0)->rot;
        ((StgMove *)arg0)->rot = ((StgMove *)PS1_P(StgRec, blk->f34))->rot;
        arg0->pos = *(StgPos *)&PS1_P(StgRec, blk->f34)->f180[arg0->f0D];
        ((StgMove *)arg0)->fix.x = (s32)((u32)arg0->pos.x << 16);
        ((StgMove *)arg0)->fix.y = (s32)((u32)arg0->pos.y << 16);
        ((StgMove *)arg0)->fix.z = (s32)((u32)arg0->pos.z << 16);
        func_8002FEA4((u8 *)arg0, 0x400, 0, 0);
        arg0->f44 = (arg0->pos.x - savePos.x) / 32;
        arg0->f46 = (arg0->pos.y - savePos.y) / 32;
        arg0->f48 = (arg0->pos.z - savePos.z) / 32;
        arg0->pos = savePos;
        ((StgMove *)arg0)->fix = saveFix;
        ((StgMove *)arg0)->rot = saveRot;
        blk->f04 = 0x20;
    case 6:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
            goto move_step; /* the same step as case 7's: one shared block in the original */
        }
        arg0->state = 7;
        arg0->f44 = (PS1_P(StgRec, blk->f34)->f180[arg0->f0D].vx - arg0->pos.x) / 16;
        arg0->f46 = (PS1_P(StgRec, blk->f34)->f180[arg0->f0D].vy - arg0->pos.y) / 16;
        arg0->f48 = (PS1_P(StgRec, blk->f34)->f180[arg0->f0D].vz - arg0->pos.z) / 16;
        blk->f04 = 0x10;
    case 7:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
move_step:
            arg0->pos.x = arg0->pos.x + arg0->f44;
            arg0->pos.y = arg0->pos.y + arg0->f46;
            arg0->pos.z = arg0->pos.z + arg0->f48;
            ((StgMove *)arg0)->fix.x = (s32)((u32)arg0->pos.x << 16);
            ((StgMove *)arg0)->fix.y = (s32)((u32)arg0->pos.y << 16);
            ((StgMove *)arg0)->fix.z = (s32)((u32)arg0->pos.z << 16);
            break;
        }
        arg0->state = 8;
        blk->f04 = 4;
        func_8001A050(0xC7, &arg0->pos);
    case 8:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t < 0) {
            blk->f00 = (blk->f00 | 0x11) & 0xFFB7;
            arg0->f0E = (arg0->f0E | 2) & 0xE7;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
            } else {
                func_8002FEA4((u8 *)arg0, -0x40, 0, 0);
            }
        }
        break;
    }
    if (arg0->state < 5) {
        if (!(blk->f06++ & 1)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                savePos = arg0->pos;
                saveFix = ((StgMove *)arg0)->fix;
                func_8002FEA4((u8 *)arg0, -0x300, 0, 0);
                fx->kind = 9;
                fx->f2 = 0xF;
                fx->f3 = 0;
                fx->f1C = arg0->pos.x;
                fx->f1E = arg0->pos.y;
                fx->f20 = arg0->pos.z;
                arg0->pos = savePos;
                ((StgMove *)arg0)->fix = saveFix;
            }
        }
    }
}

s32 func_801157F0(StgRec *arg0) {
    s32 v = arg0->fD0;
    s32 dmg = v & 0x00FFFFFF;

    if (dmg != 0) {
        if (v & 0x38000000) {
            /* `arg0->f6E` is read 2 times: cached in a local it gives 5 differing lines (formlint) */
            arg0->f6E = arg0->f6E - dmg;
            if (arg0->f6E <= 0) {
                arg0->f09 = 1;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared by one halfword store; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                func_8001A050(0xA2, &arg0->pos);
            } else {
                func_8001A050(0xA0, &arg0->pos);
            }
            arg0->fB4 = 0x00FFFFFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_8011E304[];

/* ObjCallR handler (objhdr.h): no result. */
void func_80115898(ObjHdr *h) {
    PS1_FN(StgFn, D_8011E304[((StgRec *)h)->f08])((StgRec *)h);
    *(u32 *)((u8 *)(StgRec *)h + 0xBC) = 0; /* PS1-layout */
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_80115A0C(StgRec *arg0);
void func_801158E4(StgRec *arg0) {
    VECTOR scale;
    u8 sp20;
    MATRIX *mat;

    sp20 = 0;
    arg0->f00 |= 6;
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)&arg0->pos; /* PS1-layout: the 8 bytes at 0xAC */
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(s32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: word over f64 and f66 */
    arg0->f70 = 0;
    *(s32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout: word at 0x74 */
    func_8002F9C4((u8 *)arg0, &sp20);
    mat = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout: the matrix from 0x8C */
    arg0->f6E = 0x400;
    arg0->fB4 = 0x808080;
    arg0->f08 = 1;
    *(s16 *)((u8 *)arg0 + 0xCC) = 0; /* PS1-layout: halfword at 0xCC */
    *(s16 *)((u8 *)arg0 + 0xD8) = 0; /* PS1-layout: halfword at 0xD8 */
    arg0->f78 = 0;
    arg0->f09 = 0;
    *(s16 *)((u8 *)arg0 + 0x0A) = 0; /* PS1-layout: state and f0B together */
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout: word over fBC and fBE (one sw in the original) */
    *(s16 *)((u8 *)arg0 + 0xD0) = arg0->f0C; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0xD2) = arg0->f0D; /* PS1-layout */
    /* the narrow (s8) cast is kept: the plain form (no cast) drops the sll/sra 24 sign extension of f0E and changes 10 lines, shrinking the function from 296 to 288 bytes */
    *(s16 *)((u8 *)arg0 + 0xD4) = (s8)arg0->f0E; /* PS1-layout */
    /* the narrow (s8) cast is kept: the plain form (no cast) drops the sll/sra 24 sign extension of f0F and changes 12 lines, shrinking the function from 296 to 288 bytes */
    *(s16 *)((u8 *)arg0 + 0xD6) = (s8)arg0->f0F; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0xDA) = arg0->f56; /* PS1-layout: halfword at 0xDA */
    RotMatrix((SVECTOR *)((u8 *)arg0 + 0x54), mat); /* PS1-layout: the rotation, 3 halfwords from 0x54 */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    func_80115A0C(arg0);
}

extern u32 D_8011E310[];
extern s32 D_8011E9B8[3]; /* the scale vector: x here, y = D_8011E9BC, z = D_8011E9C0 (each also stored through its own symbol) */
extern s32 D_8011E9BC;
extern s32 D_8011E9C0;
void func_80115A0C(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgPos *pos = &m->pos;
    MATRIX *mat;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    arg0->fB4 = 0x808080;
    *(s16 *)((u8 *)arg0 + 0xCE) = (s16)rand(); /* PS1-layout: halfword over the upper half of fCC */
    if (*(u32 *)&arg0->fBC & 0x39000000) { /* PS1-layout: word over fBC and fBE */
        func_8001A050(0xA3, pos);
    }
    PS1_FN(StgFn, D_8011E310[arg0->f09])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)&m->pos; /* PS1-layout: the 8 bytes at 0xAC */
    mat = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout: the matrix, translation included, from 0x8C */
    RotMatrix((SVECTOR *)&m->rot, mat);
    D_8011E9B8[0] = 0x200;
    D_8011E9BC = 0x200;
    D_8011E9C0 = 0x200;
    ScaleMatrix(mat, (VECTOR *)D_8011E9B8);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x50, 0x200, 0);
    }
    if (arg0->f00 & 1) {
        func_800341BC((u8 *)pos, 0x50, 0, 0xE000, arg0->f01, (u8 *)arg0 + 0xBC, /* PS1-layout */ ((arg0->f03 & 0x7F) * 2) | 0x29000000, 0, 0x80);
    }
}

void func_80115BD0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800318D8((u8 *)arg0);
}

typedef struct {
    u8 pad0[6];
    s16 f06;
    s16 f08;
    s16 f0A;
    s16 f0C;
} StgSub6;

/* Per-frame pacing of an object that moves back and forth (f0A is negated at each turn). Reads and writes a block at +0xCC (halfwords f06, f08, f0A, f0C). State 0 counts the halfword
 * at +0xD0 down, then falls into state 1; state 1 moves the object with func_8002FEA4(obj, f0A << 4, 0, 0) until f06 has counted below 0
 * (when bit 0x04000000 of the word at +0xBC is set it first negates f0A and refills f06 from the difference with f0D), then falls into state 2;
 * state 2 counts f08 down, then reloads f06 from f0D and f08 from f0E, negates f0A and goes back to state 1. Every frame it sets f56 from
 * f0C and then advances f0C by (f03 & 0x7F) * 0x10, masked to 0xFFF, so f0C is a turning angle. What the object is in the stage was not seen. */
void func_80115BF0(StgRec *obj) {
    StgSub6 *sw = (StgSub6 *)((u8 *)obj + 0xCC); /* PS1-layout */

    obj->f56 = *(u16 *)((u8 *)obj + 0xDA); /* PS1-layout */
    switch (obj->state) {
    case 0:
        *(s16 *)((u8 *)obj + 0xD0) -= 1; /* PS1-layout */
        if (*(s16 *)((u8 *)obj + 0xD0) >= 0) { /* PS1-layout */
            break;
        }
        obj->state = 1;
        /* fallthrough */
    case 1:
        if (*(u32 *)((u8 *)obj + 0xBC) & 0x04000000) { /* PS1-layout */
            sw->f0A = -sw->f0A;
            sw->f06 = (obj->f0D - sw->f06 < 0) ? (sw->f06 - obj->f0D) : (obj->f0D - sw->f06);
        }
        sw->f06 -= 1;
        if (sw->f06 >= 0) {
            func_8002FEA4((u8 *)obj, (u32)(s32)sw->f0A << 4, 0, 0);
            break;
        }
        obj->state = 2;
        /* fallthrough */
    case 2:
        sw->f08 -= 1;
        if (sw->f08 >= 0) {
            break;
        }
        obj->state = 1;
        sw->f06 = obj->f0D;
        sw->f08 = (s8)obj->f0E; /* cast stays: without it 5 differing lines (392 -> 384 B) */
        sw->f0A = -sw->f0A;
        break;
    }
    obj->f56 = sw->f0C;
    sw->f0C = (sw->f0C + ((obj->f03 & 0x7F) * 0x10)) & 0xFFF;
}

extern u32 D_8011E314[];

void func_80115D78(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011E314[arg0->f08])(arg0);
}

void func_80036478(u8 *, u8, u32);
extern u8 D_8011E320[];
void func_8011600C(StgRec *);
void func_80115DB4(StgRec *arg0) {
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
    arg0->f78 = (s32)PS1_A(&D_8011E320);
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
    func_8011600C(arg0);
}

void func_80116104(StgRec *);
void func_801161E0(StgRec *r);
void func_801162EC(StgRec *arg0);
extern u32 D_8011E32C[];
extern u16 D_8011E348[];

/* Per-frame step of a stage object (kind not shown): saves the previous position, fixed-point position and rotation, sets fB4
 * to 0x808080, copies f74 to the byte after it, runs func_80116104 and stores func_8003648C's result at fE8, runs the state
 * handler D_8011E32C[f09]. Unless f08 is 2 it copies the position to +0xAC, steps a 32-entry phase byte at +0xCC through
 * D_8011E348 into fAE, builds the matrix at +0x8C from the rotation (RotMatrixYXZ) scaled by 0x200, calls func_801161E0,
 * func_801162EC (not in state 6) and func_8002C8CC with 0x28 when f00 bit 1 is set. */
void func_80115E60(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    MATRIX *mat;
    s32 scale[3];
    u32 phase;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    ((StgRec *)obj)->fB4 = 0x808080;
    *(u8 *)((u8 *)obj + 0x75) = ((StgRec *)obj)->f74; /* PS1-layout: the byte after f74 */
    func_80116104((StgRec *)obj);
    ((StgRec *)obj)->fE8 = func_8003648C((u8 *)obj + 0xD8, (u8 *)obj); /* PS1-layout */
    PS1_FN(StgFn, D_8011E32C[((StgRec *)obj)->f09])((StgRec *)obj);
    if (((StgRec *)obj)->f08 != 2) {
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&m->pos; /* PS1-layout: the 8 bytes at 0xAC */
        mat = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout: the matrix from 0x8C */
        phase = *(u8 *)((u8 *)obj + 0xCC); /* PS1-layout */
        *(u8 *)((u8 *)obj + 0xCC) = phase + 1; /* PS1-layout */
        ((StgRec *)obj)->fAE += D_8011E348[phase];
        *(u8 *)((u8 *)obj + 0xCC) &= 0x1F; /* PS1-layout */
        RotMatrixYXZ((SVECTOR *)&m->rot, mat);
        scale[0] = 0x200;
        scale[1] = 0x200;
        scale[2] = 0x200;
        ScaleMatrix(mat, (VECTOR *)scale);
        func_801161E0((StgRec *)obj);
        if (((StgRec *)obj)->f09 != 6) {
            func_801162EC((StgRec *)obj);
        }
        if (((StgRec *)obj)->f00 & 2) {
            func_8002C8CC((u8 *)obj, 0x28, 0x200, 0);
        }
    }
}

extern u16 D_8011E388[];

void func_8011600C(StgRec *arg0) {
    u16 temp_v0;
    u16 temp_v1;

    if ((rand() & 0xF) < 0xE) {
        *(u8 *)((u8 *)arg0 + 0xCD) = rand() & 1; /* PS1-layout: the byte at 0xCD inside fCC */
        arg0->f44 = 0x64;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v0 = D_8011E388[rand() & 7];
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xCE) = temp_v0; /* PS1-layout: the halfword at 0xCE inside fCC */
    } else {
        temp_v1 = D_8011E388[rand() & 7];
        arg0->f09 = 2;
        *(u16 *)&arg0->fD0 = temp_v1;
    }
    arg0->state = 0;
    func_80115E60(arg0);
}

void func_801160BC(StgRec *arg0) {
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

s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
/* The same function as st0e's func_80106380 (identical asm: tools/families.py). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80116104(StgRec *arg0) {
    s32 temp_v0;
    u8 *sub = (u8 *)arg0 + 0xCC; /* PS1-layout */

    if ((arg0->f09 != 6) && (arg0->fF8 & 0x38000000)) {
        *(u16 *)((u8 *)arg0 + 0x108) = 0; /* PS1-layout */
        temp_v0 = func_80031F84(&arg0->pos, (u8 *)arg0 + 0x100 /* PS1-layout: the bearing record the callee reads */, arg0->f56, 0);
        if (temp_v0 & 0xFFFF0000) {
            arg0->f56 = (temp_v0 + 0x800) & 0xFFF;
        } else {
            arg0->f56 = temp_v0;
        }
        arg0->f44 = 0x80; /* store order kept for the match: f44 first loads the 0x80 register before the -0x300 one */
        arg0->f46 = -0x300;
        arg0->f4E = 0x80;
        *(s16 *)(sub + 8) = 8; /* PS1-layout */
        arg0->f74 = 1;
        func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
        arg0->f09 = 6;
        arg0->state = 0;
        arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_80116104);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801161E0(StgRec *r) {
    StgMove *m;
    u16 temp_s2;
    u8 *temp_s1;
    s32 temp_v0;

    temp_s2 = *(u16 *)((u8 *)r + 0x54) /* PS1-layout */;
    *(u16 *)((u8 *)r + 0x54) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)r + 0xEC) /* PS1-layout */ = 0;
    temp_s1 = (u8 *)r + 0xCC;
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0xEC) /* PS1-layout */ |= 1;
    }
    if (*(s8 *)((u8 *)r + 0x74) /* PS1-layout */ == 0) {
        temp_v0 = func_80048E6C((u8 *)r);
        if (temp_v0 != *(s16 *)((u8 *)r + 0x2E) /* PS1-layout */) {
            if (*(s8 *)((u8 *)r + 0x75) /* PS1-layout */ == 0) {
                m = (StgMove *)r;
                m->pos = m->pos2;
                m->fix = m->fix2;
                *(u32 *)((u8 *)r + 0xEC) /* PS1-layout */ |= 4;
            }
        } else {
            r->pos.y = (s16)temp_v0;
            *(u32 *)((u8 *)r + 0x38) /* PS1-layout */ = (u32)temp_v0 << 0x10;
        }
        *(u32 *)(temp_s1 + 0x20) /* PS1-layout */ |= 2;
    }
    *(u16 *)((u8 *)r + 0x54) /* PS1-layout */ = temp_s2;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_801161E0);
#endif

void func_801162EC(StgRec *arg0) {
    arg0->fF8 = 0;
    *(StgPos *)((u8 *)arg0 + 0xF0) = ((StgMove *)arg0)->pos; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0xF2) -= 0x28; /* PS1-layout */
    func_800341BC((u8 *)arg0 + 0xF0, 0x28, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xF8, *(u16 *)((u8 *)arg0 + 0x108) | 0x04080000, 0x800000, 0); /* PS1-layout */
}

void func_801163B4(StgRec *arg0);
void func_801163F0(StgRec *arg0);

void func_80116374(StgRec *arg0) {
    if (arg0->state == 0) {
        func_801163B4(arg0);
    } else {
        func_801163F0(arg0);
    }
}

void func_801163B4(StgRec *arg0) {
    s16 temp_v1;

    temp_v1 = arg0->f54;
    if (temp_v1 == 0xC0) {
        arg0->state += 1;
        return;
    }
    arg0->f54 = temp_v1 + 0x20;
}

s32 func_801164BC(StgRec *);
void func_801163F0(StgRec *arg0) {
    /* u16 kept: widening `cnt` to s32/u32 gives 6 differing lines (204 -> 196 B) (formlint) */
    u16 cnt;

    if (func_801164BC(arg0) == 0) {
        cnt = *(u16 *)((u8 *)arg0 + 0xCE) /* PS1-layout */;
        cnt = cnt - 1;
        *(u16 *)((u8 *)arg0 + 0xCE) /* PS1-layout */ = cnt;
        if (cnt == 0) {
            func_8011600C(arg0);
            return;
        }
        if ((rand() & 0xF) >= 0xA) {
            if (*(s8 *)((u8 *)arg0 + 0xCD) /* PS1-layout */ != 0) {
                arg0->f56 = arg0->f56 + 0x40;
            } else {
                arg0->f56 = arg0->f56 - 0x40;
            }
            arg0->f56 = arg0->f56 & 0xFFF;
        }
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        func_801160BC(arg0);
    }
}

void func_8011650C(StgRec *arg0);
void func_8011656C(StgRec *arg0);
/* The same function as st0e's func_80106738 (identical asm: tools/families.py). */
s32 func_801164BC(StgRec *arg0) {
    if (arg0->fEC & 1) {
        func_8011650C(arg0);
        return 1;
    }
    if (arg0->fEC & 4) {
        func_8011656C(arg0);
        return -1;
    }
    return 0;
}

/* Four words (0x34..0x43 of the record, 0x1C..0x2B). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
void func_8011650C(StgRec *arg0) {
    arg0->pos = ((StgMove *)arg0)->pos2;
    *(StgQuad *)((u8 *)arg0 + 0x1C) = *(StgQuad *)((u8 *)arg0 + 0x34); /* PS1-layout */
    arg0->f09 = 1;
    arg0->state = 0;
    *(s16 *)((u8 *)arg0 + 0xD6) = (s16)(((u16)arg0->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

extern u32 D_80098928;
void func_8011656C(StgRec *arg0) {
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
void func_8011661C(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0xCC; /* PS1-layout; the original keeps arg0 + 0xCC in a register and reads +0xA (= 0xD6) through it; two reads from arg0 + 0xD6 do not match */

    if (arg0->f56 == *(s16 *)((u8 *)arg0 + 0xD6) /* PS1-layout */) {
        func_8011600C(arg0);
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
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_8011661C);
#endif

void func_801166C4(StgRec *arg0) {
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
        func_8011600C(arg0);
        return;
    }
    *(u16 *)&sub->f04 = *(u16 *)&sub->f04 - 1;
    if (arg0->f09 == 2) {
        func_801160BC(arg0);
    }
}

void func_8011678C(StgRec *arg0);
void func_80116800(StgRec *arg0);

void func_8011674C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8011678C(arg0);
    } else {
        func_80116800(arg0);
    }
}

void func_8011678C(StgRec *arg0) {
    s32 temp_v0;

    temp_v0 = func_80031BEC((SVECTOR *) &arg0->pos, (SVECTOR *) D_800B51C4, arg0->f56, 0x80);
    if (((u32)temp_v0 << 0x10) != 0) {
        arg0->f56 = ((u16) arg0->f56 + temp_v0) & 0xFFF;
        return;
    }
    arg0->state += 1;
}

extern u8 D_800B51B0[];
extern s16 D_800B5206[];
void func_80116800(StgRec *arg0) {
    /* s16 kept: widening `temp_v0` to s32 gives 6 differing lines (296 -> 288 B) (formlint) */
    s16 temp_v0;
    u32 temp_v0_2;
    u8 *pl = D_800B51B0; /* PS1-layout: Player_work base, kept across the calls */

    if (func_801164BC(arg0) == 0) {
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
            temp_v0_2 = temp_v0_2 - 1;
            *(u16 *)((u8 *)arg0 + 0xD2) = temp_v0_2; /* PS1-layout */
            func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
            if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&((PL_WORK *)pl)->fix, (s32) D_800B5206[0], 0x800) != 0) {
                if ((u32) arg0->f80 <= 0x9C40U) {
                    func_8011656C(arg0);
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

void func_80116968(StgRec *arg0);
void func_80116A30(StgRec *arg0);

void func_80116928(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80116968(arg0);
    } else {
        func_80116A30(arg0);
    }
}

void func_80116968(StgRec *arg0) {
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

void func_80116A30(StgRec *arg0) {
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

void func_80047148(void *, void *);
void func_80116AB8(StgRec *r) {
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

void func_80116BB8(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

extern u32 D_8011E398[];

void func_80116BD8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011E398[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_80115014", D_8010029C);

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_80115014", D_801002A0);
