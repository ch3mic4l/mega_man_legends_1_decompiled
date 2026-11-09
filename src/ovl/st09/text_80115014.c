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
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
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

/* Per-frame state machine on state; B = the block at +0xBC, P = the record whose address is B+0x34. First: when fD0 has mask 0x02000000, B+8 = 0. 0: state 1, f54 = 0, f56 = P's f56, f58 = 0xC00, mask 0x10 ORed into f0E, B+4 = 0xA, B+6 = 0, B+0 = (B+0 & 0xFFEF) | 0x48, sound 0xC5 at pos, then falls into 1. 1: B+4 is decremented; below 0 -> state 2, f44 = 0x100, B+8 = 0x20, B+4 = 0x14 (falls into 2); otherwise func_8002FEA4 with +0x40 when the new B+4 is odd, -0x40 when even. 2: B+4 decremented; 0 or more -> f44 halved and func_8002FEA4 with (f44 + 8) * 0x10, 0xA0; below 0 -> state 3, f46 = 0xC, f4E = 4, f44 = 0x30, f4C = 0x10, B+4 = 8. 3: when B+4 is nonzero, f44 += f4C and B+4 is decremented; func_8002FEA4 with f44 * 0x10; when func_8004B414 returns mask 0x3F00 or B+0x14 has mask 0x02000000, and B+4 is 0 -> state 5, mask 4 ORed into f0E, func_800398E0(0xA), sound 0xC6; then, as a separate test (it can override state 5), when func_80031E60 (against D_800B51B0's fix and rot.y, with 0x800, 0x400) returns nonzero -> state 4. 4: func_8002FEA4 with (f44 + 8) * 0x10; f44 is halved; a func_8004B414 result with mask 0x3F00 -> state 5 with the same mask 4, func_800398E0(0xA) and sound 0xC6; f44 == 0 -> state 5, mask 4 ORed into f0E. 5: waits until f0E has mask 8; then func_80031BEC turns f56 towards P's f180 entry f0D (step 0x20); when the turn is 0 -> state 6: pos, fix and rot are saved, rot is taken from P, pos from the f180 entry, func_8002FEA4(0x400, 0, 0) is called, f44/f46/f48 = (new pos - saved pos) / 32, the saved values are restored, B+4 = 0x20. 6: B+4 decremented; 0 or more -> pos += f44/f46/f48 and fix = pos << 16; below 0 -> state 7, f44/f46/f48 = (the f180 entry - pos) / 16, B+4 = 0x10. 7: same step; below 0 -> state 8, B+4 = 4, sound 0xC7. 8: B+4 decremented; below 0 -> B+0 = (B+0 | 0x11) & 0xFFB7 and f0E = (f0E | 2) & 0xE7; otherwise func_8002FEA4 with +0x40 (odd) or -0x40 (even). Last: when state is below 5, on every other call (B+6 even before its increment) a record from func_80031618 (when it gets one) gets kind 9, f2 = 0xF, f3 = 0 and f1C/f1E/f20 = the pos after func_8002FEA4(-0x300, 0, 0) (pos and fix are restored). */
void func_80115014(StgRec *r) {
    StgBlkBC *blk = (StgBlkBC *)((u8 *)r + 0xBC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgPos savePos;
    StgPos saveRot;
    StgPos32 saveFix;
    u16 t; /* matching form: an s32 local changes the timer's unsigned halfword reads and the decrement/store scheduling (19 listing lines) */
    s32 turn;
    s32 hitMask;
    StgFx *fx;

    if (r->fD0 & 0x02000000) {
        blk->f08 = 0;
    }
    switch (r->state) {
    case 0:
        r->state = 1;
        r->f54 = 0;
        r->f56 = PS1_P(StgRec, blk->f34)->f56;
        r->f58 = 0xC00;
        r->f0E |= 0x10;
        blk->f04 = 0xA;
        blk->f06 = 0;
        blk->f00 = (blk->f00 & 0xFFEF) | 0x48;
        func_8001A050(0xC5, &r->pos);
    case 1:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t < 0) {
            r->state = 2;
            r->f44 = 0x100;
            blk->f08 = 0x20;
            blk->f04 = 0x14;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                func_8002FEA4((u8 *)r, 0x40, 0, 0);
            } else {
                func_8002FEA4((u8 *)r, -0x40, 0, 0);
            }
            break;
        }
    case 2:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
            /* matching: the halfword is read unsigned (lhu), then halved with its sign */
            s32 h = (s32)((u32)(u16)r->f44 << 16) >> 17;
            r->f44 = h;
            func_8002FEA4((u8 *)r, (h + 8) * 0x10, 0xA0, 0);
            break;
        }
        r->state = 3;
        r->f46 = 0xC;
        r->f4E = 4;
        r->f44 = 0x30;
        r->f4C = 0x10;
        blk->f04 = 8;
    case 3:
        if (blk->f04 != 0) {
            r->f44 = r->f44 + r->f4C;
            blk->f04 = blk->f04 - 1;
        }
        func_8002FEA4((u8 *)r, r->f44 * 0x10, 0, 0);
        if ((func_8004B414((u8 *)r) & 0x3F00) || (blk->f14 & 0x02000000)) {
            if (blk->f04 == 0) {
                r->state = 5;
                r->f0E |= 4;
                func_800398E0(0xA);
                func_8001A050(0xC6, &r->pos);
            }
        }
        if (func_80031E60((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)&((StgMove *)r)->fix, r->f56, 0x400) != 0) {
            r->state = 4;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)r, (r->f44 + 8) * 0x10, 0, 0);
        hitMask = func_8004B414((u8 *)r);
        r->f44 = (s32)((u32)(u16)r->f44 << 16) >> 17; /* matching: unsigned read (lhu) of f44, halved with its sign; stored after the call */
        if (hitMask & 0x3F00) {
            r->state = 5;
            r->f0E |= 4;
            func_800398E0(0xA);
            func_8001A050(0xC6, &r->pos);
        }
        if (r->f44 == 0) {
            r->state = 5;
            r->f0E |= 4;
        }
        break;
    case 5:
        if (!(r->f0E & 8)) {
            break;
        }
        turn = func_80031BEC(&PS1_P(StgRec, blk->f34)->f180[r->f0D], (SVECTOR *)&r->pos, r->f56, 0x20);
        r->f56 = (r->f56 + turn) & 0xFFF;
        if ((s16)turn != 0) {
            break;
        }
        r->state = 6;
        savePos = r->pos;
        saveFix = ((StgMove *)r)->fix;
        saveRot = ((StgMove *)r)->rot;
        ((StgMove *)r)->rot = ((StgMove *)PS1_P(StgRec, blk->f34))->rot;
        r->pos = *(StgPos *)&PS1_P(StgRec, blk->f34)->f180[r->f0D];
        ((StgMove *)r)->fix.x = (s32)((u32)r->pos.x << 16);
        ((StgMove *)r)->fix.y = (s32)((u32)r->pos.y << 16);
        ((StgMove *)r)->fix.z = (s32)((u32)r->pos.z << 16);
        func_8002FEA4((u8 *)r, 0x400, 0, 0);
        r->f44 = (r->pos.x - savePos.x) / 32;
        r->f46 = (r->pos.y - savePos.y) / 32;
        r->f48 = (r->pos.z - savePos.z) / 32;
        r->pos = savePos;
        ((StgMove *)r)->fix = saveFix;
        ((StgMove *)r)->rot = saveRot;
        blk->f04 = 0x20;
    case 6:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
            goto move_step; /* the same step as case 7's: one shared block in the original */
        }
        r->state = 7;
        r->f44 = (PS1_P(StgRec, blk->f34)->f180[r->f0D].vx - r->pos.x) / 16;
        r->f46 = (PS1_P(StgRec, blk->f34)->f180[r->f0D].vy - r->pos.y) / 16;
        r->f48 = (PS1_P(StgRec, blk->f34)->f180[r->f0D].vz - r->pos.z) / 16;
        blk->f04 = 0x10;
    case 7:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
move_step:
            r->pos.x = r->pos.x + r->f44;
            r->pos.y = r->pos.y + r->f46;
            r->pos.z = r->pos.z + r->f48;
            ((StgMove *)r)->fix.x = (s32)((u32)r->pos.x << 16);
            ((StgMove *)r)->fix.y = (s32)((u32)r->pos.y << 16);
            ((StgMove *)r)->fix.z = (s32)((u32)r->pos.z << 16);
            break;
        }
        r->state = 8;
        blk->f04 = 4;
        func_8001A050(0xC7, &r->pos);
    case 8:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t < 0) {
            blk->f00 = (blk->f00 | 0x11) & 0xFFB7;
            r->f0E = (r->f0E | 2) & 0xE7;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                func_8002FEA4((u8 *)r, 0x40, 0, 0);
            } else {
                func_8002FEA4((u8 *)r, -0x40, 0, 0);
            }
        }
        break;
    }
    if (r->state < 5) {
        if (!(blk->f06++ & 1)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                savePos = r->pos;
                saveFix = ((StgMove *)r)->fix;
                func_8002FEA4((u8 *)r, -0x300, 0, 0);
                fx->kind = 9;
                fx->f2 = 0xF;
                fx->f3 = 0;
                fx->f1C = r->pos.x;
                fx->f1E = r->pos.y;
                fx->f20 = r->pos.z;
                r->pos = savePos;
                ((StgMove *)r)->fix = saveFix;
            }
        }
    }
}

/* dmg = fD0 & 0x00FFFFFF. When it is nonzero: with mask 0x38000000 set in fD0, f6E -= dmg; at 0 or less f09 = 1, the halfword at +0xA (state and f0B) is cleared and sound 0xA2 plays, otherwise sound 0xA0; then, in either case, fB4 = 0x00FFFFFF. Without that mask, sound 0xA3. Returns 1. */
s32 func_801157F0(StgRec *r) {
    s32 v = r->fD0;
    s32 dmg = v & 0x00FFFFFF;

    if (dmg != 0) {
        if (v & 0x38000000) {
            /* `arg0->f6E` is read 2 times: cached in a local it gives 5 differing lines (formlint) */
            r->f6E = r->f6E - dmg;
            if (r->f6E <= 0) {
                r->f09 = 1;
                *(u16 *)((u8 *)r + 0xA) = 0; /* PS1-layout: state and f0B cleared by one halfword store; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                func_8001A050(0xA2, &r->pos);
            } else {
                func_8001A050(0xA0, &r->pos);
            }
            r->fB4 = 0x00FFFFFF;
        } else {
            func_8001A050(0xA3, &r->pos);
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
/* Init: mask 6 ORed into f00; the 8 bytes at +0xAC = the 8 bytes of pos; f54, f58, the word at +0x64, f70, the word at +0x74 = 0; func_8002F9C4 with a byte 0; f6E = 0x400, fB4 = 0x808080, f08 = 1; the halfwords at +0xCC and +0xD8, f78, f09 and the halfword at +0xA, and the word at +0xBC = 0; halfwords at +0xD0, +0xD2, +0xD4, +0xD6 = f0C, f0D, (s8)f0E, (s8)f0F; halfword at +0xDA = f56. RotMatrix of the 3 halfwords at +0x54 into the matrix at +0x8C, scaled by 0x200 on each axis (ScaleMatrix); ends with func_80115A0C. */
void func_801158E4(StgRec *r) {
    VECTOR scale;
    u8 flag;
    MATRIX *mat;

    flag = 0;
    r->f00 |= 6;
    *(Bytes8 *)((u8 *)r + 0xAC) = *(Bytes8 *)&r->pos; /* PS1-layout: the 8 bytes at 0xAC */
    r->f54 = 0;
    r->f58 = 0;
    *(s32 *)((u8 *)r + 0x64) = 0; /* PS1-layout: word over f64 and f66 */
    r->f70 = 0;
    *(s32 *)((u8 *)r + 0x74) = 0; /* PS1-layout: word at 0x74 */
    func_8002F9C4((u8 *)r, &flag);
    mat = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout: the matrix from 0x8C */
    r->f6E = 0x400;
    r->fB4 = 0x808080;
    r->f08 = 1;
    *(s16 *)((u8 *)r + 0xCC) = 0; /* PS1-layout: halfword at 0xCC */
    *(s16 *)((u8 *)r + 0xD8) = 0; /* PS1-layout: halfword at 0xD8 */
    r->f78 = 0;
    r->f09 = 0;
    *(s16 *)((u8 *)r + 0x0A) = 0; /* PS1-layout: state and f0B together */
    *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout: word over fBC and fBE (one sw in the original) */
    *(s16 *)((u8 *)r + 0xD0) = r->f0C; /* PS1-layout */
    *(s16 *)((u8 *)r + 0xD2) = r->f0D; /* PS1-layout */
    /* the narrow (s8) cast is kept: the plain form (no cast) drops the sll/sra 24 sign extension of f0E and changes 10 lines, shrinking the function from 296 to 288 bytes */
    *(s16 *)((u8 *)r + 0xD4) = (s8)r->f0E; /* PS1-layout */
    /* the narrow (s8) cast is kept: the plain form (no cast) drops the sll/sra 24 sign extension of f0F and changes 12 lines, shrinking the function from 296 to 288 bytes */
    *(s16 *)((u8 *)r + 0xD6) = (s8)r->f0F; /* PS1-layout */
    *(u16 *)((u8 *)r + 0xDA) = r->f56; /* PS1-layout: halfword at 0xDA */
    RotMatrix((SVECTOR *)((u8 *)r + 0x54), mat); /* PS1-layout: the rotation, 3 halfwords from 0x54 */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    func_80115A0C(r);
}

extern u32 D_8011E310[];
extern s32 D_8011E9B8[3]; /* the scale vector: x here, y = D_8011E9BC, z = D_8011E9C0 (each also stored through its own symbol) */
extern s32 D_8011E9BC;
extern s32 D_8011E9C0;
/* Per-frame step. pos, fix and rot are copied to pos2, fix2 and rot2; fB4 = 0x808080; the halfword at +0xCE = rand(); when the word at +0xBC has mask 0x39000000, sound 0xA3 at pos. The handler D_8011E310[f09] (a table of code addresses) is called with the record. Then the 8 bytes at +0xAC = pos; RotMatrix of rot into the matrix at +0x8C, scaled by 0x200 on each axis through the vector at D_8011E9B8; with mask 2 in f00, func_8002C8CC(rec, 0x50, 0x200, 0); with mask 1 in f00, func_800341BC(pos, 0x50, 0, 0xE000, f01, the block at +0xBC, ((f03 & 0x7F) * 2) | 0x29000000, 0, 0x80).
 * FUNCTIONAL: this C was MATCHING with a hand-written cast halfword store of rand() at +0xCE over the upper half of the s32 field fCC (no halfword field exists).
 * Kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 6011cbf0b is the equivalence proof. */
#ifdef NON_MATCHING
void func_80115A0C(StgRec *r) {
    /* device: cast halfword store over the upper half of fCC, refused */
    StgMove *m = (StgMove *)r;
    StgPos *pos = &m->pos;
    MATRIX *mat;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    r->fB4 = 0x808080;
    *(s16 *)((u8 *)r + 0xCE) = (s16)rand(); /* PS1-layout: halfword over the upper half of fCC */
    if (*(u32 *)((u8 *)r + 0xBC) & 0x39000000) { /* PS1-layout: word over fBC and fBE */
        func_8001A050(0xA3, pos);
    }
    PS1_FN(StgFn, D_8011E310[r->f09])(r);
    *(Bytes8 *)((u8 *)r + 0xAC) = *(Bytes8 *)&m->pos; /* PS1-layout: the 8 bytes at 0xAC */
    mat = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout: the matrix, translation included, from 0x8C */
    RotMatrix((SVECTOR *)&m->rot, mat);
    D_8011E9B8[0] = 0x200;
    D_8011E9BC = 0x200;
    D_8011E9C0 = 0x200;
    ScaleMatrix(mat, (VECTOR *)D_8011E9B8);
    if (r->f00 & 2) {
        func_8002C8CC((u8 *)r, 0x50, 0x200, 0);
    }
    if (r->f00 & 1) {
        func_800341BC((u8 *)pos, 0x50, 0, 0xE000, r->f01, (u8 *)r + 0xBC, /* PS1-layout */ ((r->f03 & 0x7F) * 2) | 0x29000000, 0, 0x80);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_80115A0C);
#endif

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80115BD0(StgRec *rec) {
    func_800318D8((u8 *)rec);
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

/* Runs the state handler of a stage record: calls the function that the table D_8011E314 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80115D78(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011E314[obj->f08])(obj);
}

void func_80036478(u8 *, u8, u32);
extern u8 D_8011E320[];
void func_8011600C(StgRec *);
/* Init: f54, f58, f48, f46, f44, f50, f4E, f4C = 0; mask 6 ORed into f00; func_8002F9C4 with NULL; func_80036478(+0xD8, 9, -0x60); f78 = the address of D_8011E320; f74 = 0; the byte at +0xCC, fE8, the words at +0xEC and +0xFC, fF8, the halfword at +0x108 = 0; f08 = 1; f09, state, f0B = 0; ends with func_8011600C. */
void func_80115DB4(StgRec *r) {
    r->f54 = 0;
    r->f58 = 0;
    r->f48 = 0;
    r->f46 = 0;
    r->f44 = 0;
    r->f50 = 0;
    r->f4E = 0;
    r->f4C = 0;
    r->f00 |= 6;
    func_8002F9C4((u8 *)r, NULL);
    /* PS1-layout: +0xD8 */
    func_80036478((u8 *)r + 0xD8, 9, -0x60);
    r->f78 = (s32)PS1_A(&D_8011E320);
    r->f74 = 0;
    *(u8 *)((u8 *)r + 0xCC) = 0; /* PS1-layout */
    r->fE8 = 0;
    *(u32 *)((u8 *)r + 0xEC) = 0; /* PS1-layout */
    r->fF8 = 0;
    *(u32 *)((u8 *)r + 0xFC) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x108) = 0; /* PS1-layout */
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f0B = 0;
    func_8011600C(r);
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

/* When rand() & 0xF is below 0xE: the byte at +0xCD = rand() & 1, f44 = 0x64, f46 = 0, f4E = 0, f09 = 0, the halfword at +0xCE = D_8011E388[rand() & 7]. Otherwise f09 = 2 and the halfword at fD0 = D_8011E388[rand() & 7]. Then, in either case, state = 0 and func_80115E60 is called. */
void func_8011600C(StgRec *r) {
    u32 pick_a;
    u32 pick_b;

    if ((rand() & 0xF) < 0xE) {
        *(u8 *)((u8 *)r + 0xCD) = rand() & 1; /* PS1-layout: the byte at 0xCD inside fCC */
        r->f44 = 0x64;
        r->f46 = 0;
        r->f4E = 0;
        pick_a = D_8011E388[rand() & 7];
        r->f09 = 0;
        *(u16 *)((u8 *)r + 0xCE) = pick_a; /* PS1-layout: the halfword at 0xCE inside fCC */
    } else {
        pick_b = D_8011E388[rand() & 7];
        r->f09 = 2;
        *(u16 *)&r->fD0 = pick_b;
    }
    r->state = 0;
    func_80115E60(r);
}

/* When the word at +0xE8 is nonzero: f54 = 0x40, f44 = 0xC8, the halfword at +0x10A = 0x20, the halfword at +0xD2 = 0x5A, f46 = 0, f4E = 0, f09 = 4, state = 0. */
void func_801160BC(StgRec *r) {
    if (*(u32 *)((u8 *)r + 0xE8) != 0) { /* PS1-layout */
        r->f54 = 0x40;
        r->f44 = 0xC8;
        *(s16 *)((u8 *)r + 0x10A) = 0x20; /* PS1-layout */
        *(s16 *)((u8 *)r + 0xD2) = 0x5A; /* PS1-layout */
        r->f46 = 0;
        r->f4E = 0;
        r->f09 = 4;
        r->state = 0;
    }
}

s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
/* The same function as st0e's func_80106380 (identical asm: tools/families.py). */
/* Hit reaction: when f09 is not 6 and the hit bits (fF8 & 0x38000000) are set: clears the halfword at 0x108, sets f56 from func_80031F84 (a result
 * with high bits set is adjusted by +0x800 and masked to 0xFFF), sets f44 = 0x80, f46 = -0x300, f4E = 0x80, the halfword at 0xD4 = 8 and f74 = 1,
 * calls func_8002FEA4 with f44/f46/f48, then sets f09 = 6, the state to 0 and adds f4E to f46. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80116104(StgRec *rec) {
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
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_80116104);
#endif

/* Ground check: clears f54 (restored on exit) and the flag word at +0xEC, setting its bit 0 when func_8004B414 returns a bit in 0xF00. If f74 is 0,
 * compares the ground height from func_80048E6C with the halfword at +0x2E: equal snaps pos.y and the word at +0x38 to it; unequal with the byte at
 * +0x75 == 0 restores pos/fix from pos2/fix2 and sets bit 2 of the flag word. In the f74 == 0 case it also sets bit 1 of the flag word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801161E0(StgRec *rec) {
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
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_801161E0);
#endif

/* fF8 = 0; the StgPos at +0xF0 = pos, its halfword at +0xF2 -= 0x28; func_800341BC (+0xF0, 0x28, 0, 0x8000, f01, +0xF8,
 * the halfword at +0x108 | 0x04080000, 0x800000, 0). */
void func_801162EC(StgRec *r) {
    r->fF8 = 0;
    *(StgPos *)((u8 *)r + 0xF0) = ((StgMove *)r)->pos; /* PS1-layout */
    *(u16 *)((u8 *)r + 0xF2) -= 0x28; /* PS1-layout */
    /* PS1-layout: +0xF0, +0xF8, +0x108 */
    func_800341BC((u8 *)r + 0xF0, 0x28, 0, 0x8000, r->f01, (u8 *)r + 0xF8, *(u16 *)((u8 *)r + 0x108) | 0x04080000, 0x800000, 0); /* PS1-layout */
}

void func_801163B4(StgRec *arg0);
void func_801163F0(StgRec *arg0);

/* Calls func_801163B4 when state is 0, func_801163F0 otherwise. */
void func_80116374(StgRec *r) {
    if (r->state == 0) {
        func_801163B4(r);
    } else {
        func_801163F0(r);
    }
}

/* When f54 is 0xC0, state is incremented; otherwise f54 += 0x20. */
void func_801163B4(StgRec *r) {
    s16 cur;

    cur = r->f54;
    if (cur == 0xC0) {
        r->state += 1;
        return;
    }
    r->f54 = cur + 0x20;
}

s32 func_801164BC(StgRec *);
/* When func_801164BC returns 0: the halfword at +0xCE is decremented, at 0 func_8011600C is called and the function returns. When rand() & 0xF is 0xA or more, f56 += 0x40 if the byte at +0xCD is nonzero and -= 0x40 otherwise, then f56 &= 0xFFF. Then func_8002FEA4(rec, f44, f46, f48) and func_801160BC. */
void func_801163F0(StgRec *r) {
    /* u16 kept: widening `cnt` to s32/u32 gives 6 differing lines (204 -> 196 B) (formlint) */
    u16 cnt;

    if (func_801164BC(r) == 0) {
        cnt = *(u16 *)((u8 *)r + 0xCE) /* PS1-layout */;
        cnt = cnt - 1;
        *(u16 *)((u8 *)r + 0xCE) /* PS1-layout */ = cnt;
        if (cnt == 0) {
            func_8011600C(r);
            return;
        }
        if ((rand() & 0xF) >= 0xA) {
            if (*(s8 *)((u8 *)r + 0xCD) /* PS1-layout */ != 0) {
                r->f56 = r->f56 + 0x40;
            } else {
                r->f56 = r->f56 - 0x40;
            }
            r->f56 = r->f56 & 0xFFF;
        }
        func_8002FEA4((u8 *)r, (s32)r->f44, (s32)r->f46, (s32)r->f48);
        func_801160BC(r);
    }
}

void func_8011650C(StgRec *arg0);
void func_8011656C(StgRec *arg0);
/* The same function as st0e's func_80106738 (identical asm: tools/families.py). */
s32 func_801164BC(StgRec *r) {
    if (r->fEC & 1) {
        func_8011650C(r);
        return 1;
    }
    if (r->fEC & 4) {
        func_8011656C(r);
        return -1;
    }
    return 0;
}

/* Four words (0x34..0x43 of the record, 0x1C..0x2B). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
/* pos = pos2; the 16 bytes at +0x1C = the 16 bytes at +0x34; f09 = 1; state = 0; the halfword at +0xD6 = (f56 + 0x800) & 0xFFF. */
void func_8011650C(StgRec *r) {
    r->pos = ((StgMove *)r)->pos2;
    *(StgQuad *)((u8 *)r + 0x1C) = *(StgQuad *)((u8 *)r + 0x34); /* PS1-layout */
    r->f09 = 1;
    r->state = 0;
    *(s16 *)((u8 *)r + 0xD6) = (s16)(((u16)r->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

extern u32 D_80098928;
/* f44 = 0x180, f46 = -0x200, f4E = 0x50, f54 = 0xE80; sound 0x15C at +0x14; f74 = 1; func_8002FEA4(rec, f44, f46, f48); f46 += f4E; the halfword at +0x108 = the state byte of the record whose address is entry f02 of the table that D_80098928 holds; f09 = 5; state = 0. */
void func_8011656C(StgRec *r) {
    u8 st;

    r->f44 = 0x180;
    r->f46 = -0x200;
    r->f4E = 0x50;
    r->f54 = 0xE80;
    func_8001A050(0x15C, (StgPos *)((u8 *)r + 0x14)); /* PS1-layout */
    r->f74 = 1;
    func_8002FEA4((u8 *)r, (s32)r->f44, (s32)r->f46, (s32)r->f48);
    r->f46 = (u16)r->f46 + (u16)r->f4E;
    st = PS1_P(StgRec, PS1_P(u32, D_80098928)[r->f02])->state;
    r->f09 = 5;
    r->state = 0;
    *(u16 *)((u8 *)r + 0x108) = st; /* PS1-layout */
}

/* When f56 equals the halfword at +0xD6 it calls func_8011600C and returns. Otherwise a nonzero f54 steps by 0x20 (up from
 * 0x800, else down), mask 0xFFF, and f56 steps by 0x40 toward the halfword at +0xD6 (down when that is below f56, else up),
 * mask 0xFFF. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8011661C(StgRec *r) {
    u8 *sub = (u8 *)r + 0xCC; /* PS1-layout; the original keeps arg0 + 0xCC in a register and reads +0xA (= 0xD6) through it; two reads from arg0 + 0xD6 do not match */

    if (r->f56 == *(s16 *)((u8 *)r + 0xD6) /* PS1-layout */) {
        func_8011600C(r);
        return;
    }
    if (r->f54 != 0) {
        if (r->f54 >= 0x800) {
            r->f54 += 0x20;
        } else {
            r->f54 -= 0x20;
        }
        r->f54 &= 0xFFF;
    }
    if (*(s16 *)(sub + 0xA) /* PS1-layout: record +0xD6 */ < r->f56) {
        r->f56 -= 0x40;
    } else {
        r->f56 += 0x40;
    }
    r->f56 &= 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80115014", func_8011661C);
#endif

/* A nonzero f54 steps by 0x20 (up from 0x800, else down), masked 0xFFF. When the low halfword of the word at +0xD0 is
 * 0, func_8011600C and return; else it is decremented, and with f09 == 2 func_801160BC runs. */
void func_801166C4(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */

    if (r->f54 != 0) {
        if (r->f54 >= 0x800) {
            r->f54 += 0x20;
        } else {
            r->f54 -= 0x20;
        }
        r->f54 &= 0xFFF;
    }
    if (*(u16 *)&sub->f04 == 0) { /* PS1-layout: the low halfword of the word at +0xD0 is the counter */
        func_8011600C(r);
        return;
    }
    *(u16 *)&sub->f04 = *(u16 *)&sub->f04 - 1;
    if (r->f09 == 2) {
        func_801160BC(r);
    }
}

void func_8011678C(StgRec *arg0);
void func_80116800(StgRec *arg0);

/* Calls func_8011678C when state is 0, func_80116800 otherwise. */
void func_8011674C(StgRec *r) {
    if (r->state == 0) {
        func_8011678C(r);
    } else {
        func_80116800(r);
    }
}

/* func_80031BEC turns f56 towards the position at D_800B51C4 (step 0x80); when its low halfword is nonzero, f56 = (f56 + the turn) & 0xFFF; when it is 0, state is incremented. */
void func_8011678C(StgRec *r) {
    s32 turn;

    turn = func_80031BEC((SVECTOR *) &r->pos, (SVECTOR *) D_800B51C4, r->f56, 0x80);
    if (((u32)turn << 0x10) != 0) {
        r->f56 = ((u16) r->f56 + turn) & 0xFFF;
        return;
    }
    r->state += 1;
}

extern u8 D_800B51B0[];
extern s16 D_800B5206[];
/* When func_801164BC returns 0: the halfword at +0x10A is added to f54; at f54 == 0x40 the halfword becomes 0x20, at f54 == 0x180 it becomes -0x20. The halfword at +0xD2 is a counter: when nonzero it is decremented and func_8002FEA4(rec, f44, f46, f48) is called; then func_80031DCC (the point at +0x1C, f56, 0x400, the fix of D_800B51B0, D_800B5206[0], 0x800) returning nonzero calls func_8011656C when f80 (as unsigned) is 0x9C40 or less; returning 0 with f80 (as unsigned) above 0x3D08F takes the same path as a counter of 0: the halfword at +0xD0 = 0x1E, f09 = 3, state = 0. */
void func_80116800(StgRec *r) {
    /* s16 kept: widening `new_f54` to s32 gives 6 differing lines (296 -> 288 B) (formlint) */
    s16 new_f54;
    u32 counter;
    u8 *pl = D_800B51B0; /* PS1-layout: Player_work base, kept across the calls */

    if (func_801164BC(r) == 0) {
        new_f54 = (u16) r->f54 + *(u16 *)((u8 *)r + 0x10A); /* PS1-layout */
        r->f54 = new_f54;
        if (new_f54 == 0x40) {
            *(u16 *)((u8 *)r + 0x10A) = 0x20; /* PS1-layout */
        }
        if (r->f54 == 0x180) {
            *(s16 *)((u8 *)r + 0x10A) = -0x20; /* PS1-layout */
        }
        counter = *(u16 *)((u8 *)r + 0xD2); /* PS1-layout */
        if (counter != 0) {
            counter = counter - 1;
            *(u16 *)((u8 *)r + 0xD2) = counter; /* PS1-layout */
            func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
            if (func_80031DCC((VECTOR *)((u8 *)r + 0x1C /* PS1-layout */), r->f56, 0x400, (VECTOR *)&((PL_WORK *)pl)->fix, (s32) D_800B5206[0], 0x800) != 0) {
                if ((u32) r->f80 <= 0x9C40U) {
                    func_8011656C(r);
                }
            } else if ((u32) r->f80 > 0x3D08FU) {
                goto block_10;
            }
        } else {
block_10:
            *(u16 *)((u8 *)r + 0xD0) = 0x1E; /* PS1-layout */
            r->f09 = 3;
            r->state = 0;
        }
    }
}

void func_80116968(StgRec *arg0);
void func_80116A30(StgRec *arg0);

/* Calls func_80116968 when state is 0, func_80116A30 otherwise. */
void func_80116928(StgRec *r) {
    if (r->state == 0) {
        func_80116968(r);
    } else {
        func_80116A30(r);
    }
}

/* The word at +0xEC with mask 1 -> f44 = 0. When (s8)f74 is 0: the halfword at +0xD0 = 0x1E, the halfword at +0x108 = 0, f09 = 3, state = 0, return. When fF8 has mask 0x02000000: the halfword at +0x108 = 0, f56 = (f56 + 0x800) & 0xFFF, state is incremented, return. Otherwise func_8002FEA4(rec, f44, f46, f48) and f46 += f4E. */
void func_80116968(StgRec *r) {
    if (*(u32 *)((u8 *)r + 0xEC) & 1) { /* PS1-layout */
        r->f44 = 0;
    }
    if ((s8) r->f74 == 0) {
        *(s16 *)((u8 *)r + 0xD0) = 0x1E; /* PS1-layout */
        *(u16 *)((u8 *)r + 0x108) = 0; /* PS1-layout */
        r->f09 = 3;
        r->state = 0;
        return;
    }
    if (r->fF8 & 0x02000000) {
        u8 st = r->state + 1;
        *(u16 *)((u8 *)r + 0x108) = 0; /* PS1-layout */
        r->f56 = ((u16) r->f56 + 0x800) & 0xFFF;
        r->state = st;
        return;
    }
    func_8002FEA4((u8 *)r, (s32) r->f44, (s32) r->f46, (s32) r->f48);
    r->f46 = (u16) r->f46 + (u16) r->f4E;
}

/* The word at +0xEC with mask 1 -> f44 = 0. When (s8)f74 is 0: the halfword at +0xD0 = 0x1E, f09 = 3, state = 0, return. Otherwise func_8002FEA4(rec, f44, f46, f48) and f46 += f4E. */
void func_80116A30(StgRec *r) {
    if (*(u32 *)((u8 *)r + 0xEC) & 1) { /* PS1-layout */
        r->f44 = 0;
    }
    if ((s8) r->f74 == 0) {
        *(s16 *)((u8 *)r + 0xD0) = 0x1E; /* PS1-layout */
        r->f09 = 3;
        r->state = 0;
        return;
    }
    func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
    r->f46 = (u16) r->f46 + (u16) r->f4E;
}

void func_80047148(void *, void *);
/* The halfword at fD4 is decremented (done when it reaches 0), f54 = (f54 + 0x200) & 0xFFF; done is also set when fEC has mask 1 or (s8)f74 is 0. When done: a record from func_80031618 (if any) gets kind 5, f2 = 0x80, f3 = 0 and f38 = pos; func_80047148(rec, pos); f08 = 2, f09 = 0, state = 0. Otherwise func_8002FEA4(rec, f44, f46, f48) and f46 += f4E. */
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

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80116BB8(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_8011E398[];

/* Runs the state handler of a stage record: calls the function that the table D_8011E398 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80116BD8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011E398[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_80115014", D_8010029C);

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_80115014", D_801002A0);
