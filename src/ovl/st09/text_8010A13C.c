/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks, jump-case values and instruction immediates read from the asm; the 1,024-literal limit is passed here. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "plwork.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "playerpos.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "gte.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "gamehelpers.h"
#include "mojislot.h"
s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8010BCC8(StgRec *arg0);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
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
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_80109FA0(StgRec *);
s32 func_8010A9D0(StgRec *);
s32 func_8010AA1C(StgRec *);

/* Per-tick state machine of a stage object (f08 0..10): sets up its animation (func_80109FA0, func_800322A8), waits until the player's f184 holds
 * this record and func_8010AA1C accepts, then (func_80042238 true) sets the player's kind to 3 and f448 to 48; state 7 acts on f0D / f0E
 * (func_80063BC8, func_8005C150, func_8001DA8C(f0C + 0x400)); state 10 calls func_80042314 on the player, clears f184 and sets bit 1 of its f00.
 * Ends with func_80051B68 and one func_800341BC call. What the object is is not known. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010A13C(StgRec *rec, s32 unused) {
    PL_WORK *pl;
    u8 *s2;
    s32 st;
    s8 arg_e; /* narrow copy of f0E: the original compares one register and passes a copy of it */
    s8 kind; /* narrow copy of f0D, same reason (a plain s32 takes the argument register for the compare) */
    s32 m; /* the product kept in a local: written inline, cc1 folds * 10 / 10 away */

    /* the order of these three assignments fixes the prologue schedule */
    s2 = (u8 *)rec + 0x308 /* PS1-layout */;
    st = rec->f08;
    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        func_80109FA0(rec);
        rec->f08 += 1;
        /* fallthrough */
    case 1:
        if (func_8010A9D0(rec) & 0xFF) { /* matching form: the low-byte mask of the return value; a full-width nonzero test changes 32 lines for the two func_8010A9D0 sites together */
            func_800322A8((u8 *)rec, 0, 0);
        } else {
            func_800322A8((u8 *)rec, 2, 0x10);
            *(u16 *)s2 |= 2;
        }
        rec->f08 += 1;
        /* fallthrough */
    case 2:
        if (pl->f184 == PS1_A(rec)) {
            if (func_8010AA1C(rec) & 0xFF) { /* matching form: low-byte mask, as above (a full-width test changes 28 lines) */
                rec->f08 = rec->f08 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 3:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) /* PS1-layout */ = 0;
            func_8002EE90(0x3FE, 1);
            rec->f00 |= 1;
            rec->f06 |= 1;
            rec->f08++; /* ++ rather than += 1: it schedules the three loads together as the original does */
        }
        break;
    case 4:
        rec->f08 = rec->f08 + 1;
        break;
    case 5:
        if (!(*(u16 *)s2 & 2)) {
            func_800322A8((u8 *)rec, 1, 0);
            func_8001A050(0x103, &rec->pos);
        } else {
            rec->f08 += 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 7:
        if (func_8010A9D0(rec) & 0xFF) { /* matching form: low-byte mask, as at case 1 */
            kind = rec->f0D;
            if (kind == 0) {
                func_80063BC8((s32)PS1_A(&rec->pos), 2, 0, (s8)rec->f0E);
            } else if (kind == 1) {
                func_80063BC8((s32)PS1_A(&rec->pos), 2, 0, 0);
            } else if (kind & 0x80) {
                m = (s32)(((u32)(kind & 0x7F) << 8) | rec->f0E) * 0xA;
                func_8005C150(2, 1, m / 10, 0);
                func_8001DA8C(rec->f0C + 0x400);
            } else {
                arg_e = rec->f0E;
                if (arg_e != -1) {
                    if (rec->f0C == 0x40 || rec->f0C == 0x42) {
                        func_80063BC8((s32)PS1_A(&rec->pos), 2, 0, 0xC);
                    } else {
                        func_8005C150(2, 0, (u8)arg_e, 0);
                    }
                    func_8001DA8C(rec->f0C + 0x400);
                    pl->f448 = 0x35;
                } else {
                    func_8005C150(2, 2, 0, 0);
                }
            }
        } else {
            func_8005C150(2, 2, 0, 0);
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(*(u16 *)s2 & 2)) {
                func_800322A8((u8 *)rec, 2, 0);
                func_8001A050(0x104, &rec->pos);
            } else {
                rec->f08 += 1;
            }
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 6:
    case 9:
        if (rec->fA7 < 0) {
            rec->f08 += 1;
        }
        func_80032488(rec);
        break;
    case 10:
        func_8002EE90(0x3FE, 2);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        *(u16 *)s2 &= 0xFFFD;
        rec->f08 = 1;
        break;
    }
    func_80051B68((u8 *)rec, 1, 0, 0);
    func_800341BC((u8 *)&rec->pos, 0x28, 0, 0x8000, rec->f01, s2 + 0x18 /* PS1-layout */, 0x04000000, 0, 0x80);
    *(u32 *)(s2 + 0x18) /* PS1-layout */ = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010A13C);
#endif

s32 func_8003648C(void *arg0, u8 *arg1);
extern u32 D_8011DFC4[];

typedef void StgU8Fn(u8 *);

/* Per-frame update: fAD = fAC, f15E = 0x4210. When f08 is nonzero, func_8003648C (+0x328, the record) sets mask 1 of f308 if it returns nonzero and clears it otherwise. Calls the handler D_8011DFC4[f08] with the record. With f08 == 0, func_80051B68 (record, 1, -1, 0x01000000); otherwise func_800341BC at +0x310 with the halfword at +0x31E, 0, 0x8000, f01. When fAC is unchanged, func_80032488 on the record. The word at +0x320 is cleared. */
void func_8010A574(StgRec *arg0, s32 arg1) {
    u8 *temp_s1;
    s32 var_v0;

    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x308;
    arg0->f15E = 0x4210;
    if (arg0->f08 != 0) {
        if (func_8003648C((u8 *)arg0 + 0x328, (u8 *)arg0) != 0) {
            /* f308 is read in each arm: cached in a local the function differs (23 differing lines, 280 -> 272 B) */
            var_v0 = arg0->f308 | 1;
        } else {
            var_v0 = arg0->f308 & 0xFFFE;
        }
        arg0->f308 = var_v0;
    }
    PS1_FN(StgU8Fn, D_8011DFC4[arg0->f08])((u8 *)arg0);
    if (arg0->f08 == 0) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(temp_s1 + 8, *(s16 *)(temp_s1 + 0x16), 0, 0x8000, arg0->f01, temp_s1 + 0x18, *(s32 *)(temp_s1 + 4), 0, 0);
    }
    if (arg0->fAD == (u8)arg0->fAC) {
        func_80032488(arg0);
    }
    *(u32 *)(temp_s1 + 0x18) = 0;
}

extern u32 D_8008CE74;

/* The device `s2 = (...)arg0 + 0x308` (taken early for a saved register) is needed for the bytes: the plain form (address at its use, `arg0 + 0x30C`) is 21 differing lines and 344 B against 352 B, so this copy stays FUNCTIONAL (the devicelint ruling, keeping the device C). */
#ifdef NON_MATCHING
void func_8010A68C(u8 *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *s2 = (u8 *)rec + 0x308 /* PS1-layout */;

    switch (rec->f09) {
    case 0:
        func_80109FA0(rec);
        func_800322A8((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (func_8010AA1C(rec) & 0xFF) { /* matching form: low-byte mask (a full-width test changes 11 lines and shrinks the function from 352 to 348 bytes) */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)rec, 1, 0);
        func_8001A050(0x103, &rec->pos);
        rec->f09 += 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1; /* reread below, not cached in a local: a local changes 8 lines and shrinks the function from 352 to 348 bytes */
        if (!(rec->state & 0xFF)) {
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            *(u32 *)(s2 + 4) /* PS1-layout */ = 0x048C0002;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010A68C);
#endif

void func_8010AAB4(StgRec *);
s32 func_8010ABFC(StgRec *);
/* Handler (table D_8011DFC4): case 0 steps f09 and falls into case 1, where the byte at +0xA counts down; at 0 f08 = 3 and f09 = 0. Then func_8010AAB4. */
void func_8010A7EC(u8 *obj) {
    StgRec *arg0 = (StgRec *)obj; /* PS1-layout: the table is called with u8 * */
    /* u8 kept: widening `step` to s32/u32 gives 5 differing lines (112 -> 104 B) (formlint) */
    u8 step = arg0->f09;
    /* u8 kept: widening `left` to s32/u32 gives 5 differing lines (112 -> 108 B) (formlint) */
    u8 left;

    switch (step) {
    case 0:
        arg0->f09 = step + 1;
    case 1:
        left = *((u8 *)arg0 + 0xA) - 1; /* PS1-layout: the countdown byte past f09 */
        *((u8 *)arg0 + 0xA) = left; /* PS1-layout */
        if (left == 0) {
            arg0->f08 = 3;
            arg0->f09 = 0;
        }
        break;
    }
    func_8010AAB4(arg0);
}

/* Handler (table D_8011DFC4): f09 0 waits for mask 1 of f308, then steps f09. Cases 1, 3 and 5 call func_8010ABFC; when it returns nonzero (low byte), state = 4 and f09 steps. Cases 2, 4 and 6 count state down and step f09 at 0. Case 7: f08 = 1, f09 = 0, state = 0x1E. Then func_8010AAB4. */
void func_8010A85C(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* the table passes the record as u8 * */
    u16 *pad;

    pad = &arg0->f308; /* the original forms this address before the switch (addiu a0,s0,0x308); reading arg0->f308 in the case compiles lhu 0x308(s0) instead */
    switch (arg0->f09) {
    case 0:
        if (*pad & 1) {
            arg0->f09 += 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* the & 0xFF mask is the original's (andi v0,v0,0xff after the call); without it 10 lines differ and the function shrinks from 220 to 216 bytes */
        if (func_8010ABFC(arg0) & 0xFF) {
            arg0->state = 4;
            arg0->f09 += 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        arg0->state -= 1;
        if (arg0->state == 0) {
            arg0->f09 += 1;
        }
        break;
    case 7:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0x1E;
        break;
    }
    func_8010AAB4(arg0);
}

void func_80047148(void *, void *);

/* Creates an effect record with func_80031618; when it exists: kind = 5, f2 = 0x80, f3 = 0, f38 = the position at +0x310 of this record; func_80047148 (record, pos); func_80031824 on this record. */
void func_8010A938(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* the table passes the record as u8 * */
    StgFx *fx = (StgFx *)func_80031618();

    if (fx != 0) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0;
        fx->f38 = *(StgPos *)((u8 *)arg0 + 0x310); /* PS1-layout */
        func_80047148(arg0, &arg0->pos);
        func_80031824((u8 *)arg0);
    }
}

/* Handler: func_80031824 on the record. */
void func_8010A9B0(u8 *arg0) {
    func_80031824(arg0);
}

/* Returns 1 when Sce_flag_test of f0C + 0x400 is zero and f0E (as s8) is not -1; otherwise 0. */
s32 func_8010A9D0(StgRec *obj) {
    s32 f0c = obj->f0C;
    if (Sce_flag_test(f0c + 0x400) == 0 && (s8)obj->f0E != -1) {
        return 1;
    }
    if (f0c) { /* matching: the redundant test with identical zero-return arms stays (a single return 0 changes seven listing lines) */
        return 0;
    } else {
        return 0;
    }
}

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
/* Copies the position at +0x180 to +0xC4, and the player's pos to fC4. Calls func_80030418 (record, the player, {2, 9, 4}, out); returns 0 when the result has mask 0x10, else 1. */
s32 func_8010AA1C(StgRec *arg0) {
    s32 sp10[4];
    s16 sp20[3];

    *(StgPos *)((u8 *)arg0 + 0xC4) = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
    ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
    sp20[0] = 2;
    sp20[1] = 9;
    sp20[2] = 4;
    if (func_80030418((u8 *)arg0, D_800B51B0, sp20, sp10) & 0x10) {
        return 0;
    }
    return 1;
}

/* Damage intake: the word at +0x320 has the damage in its low 24 bits; when that is nonzero and the word has mask 0x38000000, fB2 = f6E, f6E -= the damage, f30A = 0xA, f15E = 0x7FFF; when f6E is then <= 0, f08 = 4 and f09 = 0. */
void func_8010AAB4(StgRec *arg0) {
    u32 temp_a2;
    u32 temp_v1;

    temp_v1 = *(u32 *)&arg0->f320; /* vx and vy as one word */
    temp_a2 = temp_v1 & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((temp_a2 != 0) && (temp_v1 & 0x38000000)) {
        arg0->fB2 = arg0->f6E;
        arg0->f6E -= temp_a2;
        arg0->f30A = 0xA;
        if (arg0->f6E <= 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
        }
        arg0->f15E = 0x7FFF;
    }
}

/* Writes to arg0 the point (arg4, arg3, -arg2) turned about Y by arg1 (RotMatrixY, ApplyMatrixSV); when arg2 is negative, arg2 and arg4 are negated and arg1 += 0x800 first. Returns arg0. */
void *func_8010AB1C(void *arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 var_s2;
    s16 var_s1;
    s32 var_a0;

    var_a0 = arg1;
    var_s2 = arg2;
    var_s1 = arg4;
    if (arg2 < 0) {
        var_s2 = -arg2;
        var_s1 = -arg4;
        var_a0 += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(var_a0, (MATRIX *)mtx);
    in.x = var_s1;
    in.y = arg3;
    in.z = -var_s2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)arg0 = out;
    return arg0;
}

/* Creates a record with func_80031518; when it exists: bytes 0, 2, 3 = 3, 6, 0; func_8002FEA4 (this record, 0x6E, 0, 0); pos.y -= 0x3C; the new record's pos = this pos, its fix = pos << 16 per axis, its halfword at +0x64 = f56, its words at +0x9C = 0x20 and +0xA0 = 0x10; this record's pos and fix are restored from pos2 and fix2; sound 0xB2 at pos. Returns whether the record was created. */
s32 func_8010ABFC(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *r;
    StgMove *m;
    /* u16 kept: widening `f56` to s32/u32 gives 1 differing line (formlint) */
    u16 f56;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        r = (StgMove *)arg0;
        temp_v0[0] = 3;
        temp_v0[2] = 6;
        temp_v0[3] = 0;
        func_8002FEA4((u8 *)arg0, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        f56 = arg0->f56;
        *(u32 *)(temp_v0 + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return temp_v0 != NULL;
}

extern u32 D_8011DFFC[];

/* Per-frame update: saves pos to +0x2C, f1C..f28 to +0x34..+0x40 and the position at +0x54 to +0x5C; f15E = 0x4210; f1DA = rand(). With f03 == 2 and f08 nonzero, f00 |= 2 before the dispatch. Calls the handler D_8011DFFC[f08]. With f03 == 2 and f08 nonzero afterwards: when the byte at +0x67 is nonzero and the byte at +0x64 is 0, sound 0x190 at pos and +0x67 = 0; when +0x67 is 0 and +0x64 is above 0, sound 0x191 and +0x67 = 1; when f15E is negative as a halfword and the byte at +0x66 is 0, f00 &= 0xFD. With f03 == 2, the word at +0x350 having the address mask sets f15E = 0x7FFF. The word at +0x350 is cleared. */
void func_8010AD14(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s2;
    u8 *s1;

    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x34) = arg0->f1C; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x40) = arg0->f28; /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x5C) = *(StgPos *)((u8 *)arg0 + 0x54); /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f1DA = rand();
    s2 = (u8 *)arg0 + 0x348 /* PS1-layout */;
    s1 = (u8 *)arg0 + 0x64 /* PS1-layout */;
    if (arg0->f03 == 2) {
        if (arg0->f08 != 0) { /* f08 is reread here and at the dispatch, not cached in a local: a local changes 27 lines and shrinks the function from 472 to 464 bytes */
            arg0->f00 |= 2;
        }
    }
    PS1_FN(StgU8Fn, D_8011DFFC[arg0->f08])((u8 *)arg0);
    if (arg0->f03 == 2) {
        if (arg0->f08 != 0) {
            if (*(s8 *)(s1 + 3) != 0) { /* PS1-layout */
                if (*(s8 *)s1 == 0) {
                    func_8001A050(0x190, &arg0->pos);
                    *(s8 *)(s1 + 3) = 0; /* PS1-layout */
                }
            }
            if (*(s8 *)(s1 + 3) == 0) { /* PS1-layout */
                if (*(s8 *)s1 > 0) {
                    func_8001A050(0x191, &arg0->pos);
                    *(s8 *)(s1 + 3) = 1; /* PS1-layout */
                }
            }
            if ((*(s16 *)&arg0->f15E & 0x8000) && (*(s8 *)(s1 + 2) == 0)) { /* signed halfword load, as the original */ /* PS1-layout */
                arg0->f00 &= 0xFD;
            }
        }
        if ((arg0->f03 == 2) && (*(u32 *)(s2 + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout */
            arg0->f15E = 0x7FFF;
        }
    }
    *(u32 *)(s2 + 8) = 0; /* PS1-layout */
}

extern u8 D_8011DFF0[];
void func_8010B084(u8 *);
void func_8003354C(u8 *);
/* Sets the actor type, life and variant fields from the descriptor table.
 * Initializes the motion block, starts its animation and enters its first tick. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0a336001a is the equivalence proof (no functest). */
void Stg_actor_variant_init(u8 *obj) {
    StgRec *actor = (StgRec *)obj;
    u8 *block;
    s32 type_life;
    u32 type_flags;

    func_8003354C((u8 *)actor);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, 0);
    actor->f158 = 0x01000100;
    *(u32 *)((u8 *)actor + 0x15C) = 0x100; /* PS1-layout */
    actor->f78 = (s32)PS1_A(D_8011DFF0);
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    *(u32 *)&actor->f70 = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x74) = 0; /* PS1-layout */
    *((u8 *)actor + 0x386) = 0; /* PS1-layout */
    *((u8 *)actor + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA]; /* PS1-layout */
    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB]; /* codegen: loaded ahead of the stores that follow, as the object does */
    actor->f1DC = 0;
    actor->f1D8 = 0;
    actor->f1DD = 0x1E;
    *((u8 *)actor + 0x67) = 0; /* PS1-layout */
    actor->fCA = 0;
    *(s16 *)((u8 *)actor + 0xC8) = type_flags; /* PS1-layout */
    func_80036478((u8 *)actor + 0x368, 5, -0x60); /* PS1-layout */
    type_life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    block = (u8 *)actor + 0x348; /* PS1-layout */
    actor->f6E = type_life;
    actor->fB0 = type_life;
    actor->fB2 = type_life;
    actor->f08 = 1;
    if (actor->f03 == 0) {
        actor->f44 = 0x50;
        actor->f09 = 0;
        *((u8 *)actor + 0xA) = 0; /* PS1-layout */
        actor->f0F = 0;
        actor->fAC = 1;
        actor->f385 = 0x78;
        *((u8 *)actor + 0x384) = 0; /* PS1-layout */
    } else {
        actor->f08 = 3;
        actor->f44 = 0x1E0;
        actor->fAC = 0;
        actor->f385 = 0x78;
        *((u8 *)actor + 0x384) = 0; /* PS1-layout */
    }
    actor->f15E = 0x4210;
    actor->f4E = 0x30;
    func_800322A8((u8 *)actor, (u8)actor->fAC, 0); /* (u8) kept: fAC is s8, the plain form loads it with lb where the original has lbu (1 differing line) */
    *(s32 *)(block + 8) = 0; /* PS1-layout */
    func_8010B084((u8 *)actor);
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", Stg_actor_variant_init);
#endif

void func_8010D4FC(StgRec *arg0);
extern u32 D_8011E00C[];

/* Per-tick handler of a record that takes hits (the kind is unknown; twin of st0e func_801028BC): counts f1DD and f1D8 down, applies the damage in
 * the word at +0x350 to f6E (f09 = 7 at 0 or less, else hit sound and f09 / animation), otherwise picks f09 and the state, then runs
 * D_8011E00C[f09], plays sound 0x159 / 0x15A for fA6 mask 0x04 / 0x08 and emits the packets (func_800341BC, func_8002C8CC). */
void func_8010B084(u8 *h) {
    StgRec *actor = (StgRec *)h;
    s16 local_off[4];
    VECTOR world_off;
    u8 *tail = (u8 *)actor + 0x348; /* PS1-layout */
    u8 *flags = (u8 *)actor + 0xC4; /* PS1-layout */
    u8 *cnt = (u8 *)actor + 0x1D8; /* PS1-layout */
    StgBytes64 *bytes64 = (StgBytes64 *)((u8 *)actor + 0x64); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 dmg;
    s32 r;
    u8 st; /* narrow: widening it to s32 or u32 changes 16 lines and shrinks the function from 2324 to 2316 bytes (formlint) */

    actor->fCA &= 0xF7;
    if (func_8003648C((u8 *)actor + 0x368 /* PS1-layout */, (u8 *)actor) != 0) {
        actor->fCA |= 8;
    }
    if (actor->f1DD != 0) {
        actor->f1DD--;
    }
    if ((u16)actor->f1D8 != 0) {
        actor->f1D8--;
    }
    dmg = *(u32 *)((u8 *)actor + 0x350) /* PS1-layout: a word over f350 and f352 */ & PSX_TAG_ADDR_MASK;
    if (dmg != 0) {
        if (actor->f09 == 1) {
            actor->f1DC++;
        }
        actor->fB2 = actor->f6E;
        actor->f6E -= dmg;
        actor->f1D8 += dmg;
        if (actor->f6E <= 0) {
            actor->f09 = 7;
            actor->fCA &= 0xFD;
        } else {
            actor->f15E = 0x7FFF;
            if ((!(actor->fCA & 0x10) && (u16)actor->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[9] /* PS1-layout: descriptor byte +9 */) || (*(u32 *)((u8 *)actor + 0x350) /* PS1-layout: a word over f350 and f352 */ & 0x20000000)) {
                if (actor->f09 != 5) {
                    func_8001A050(0xA2, &actor->pos);
                    flags[6] = (flags[6] | 0x10) & 0xDF; /* PS1-layout */
                    *(u16 *)cnt = 0;
                    cnt[4] = 0; /* PS1-layout */
                    cnt[5] = 0x1E; /* PS1-layout */
                    actor->f09 = 6;
                    r = func_80031F84(&actor->pos, tail + 0x10, actor->f56, 0); /* PS1-layout */
                    actor->f44 = 0xC0;
                    actor->f46 = -0xC0;
                    flags[6] &= 0xFD; /* PS1-layout */
                    actor->f56 = (r + 0x800) & 0xFFF;
                    if (!(r & 0xFFFF0000)) {
                        actor->state = 0;
                        actor->fAC = 8;
                        func_800322A8((u8 *)actor, 8, 0);
                    } else {
                        actor->state = 1;
                        actor->fAC = 0xA;
                        func_800322A8((u8 *)actor, 0xA, 0);
                    }
                }
            } else {
                func_8001A050(0xA0, &actor->pos);
                if (actor->f1DD != 0) {
                    if (actor->f1DC == 2 && actor->f09 != 5) {
                        actor->f09 = 5;
                        actor->state = 0;
                        actor->fAC = 6;
                        func_800322A8((u8 *)actor, 6, 0);
                        actor->fCA |= 0x40;
                    }
                } else {
                    actor->f1DD = 0x1E;
                    actor->f1DC = 0;
                    if (func_80031DCC((VECTOR *)((u8 *)actor + 0x1C /* PS1-layout */), actor->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && actor->f09 != 8) {
                        actor->f09 = 6;
                        actor->state = 4;
                        func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f382);
                        actor->fAC = 0xD;
                        func_800322A8((u8 *)actor, 0xD, 0);
                    }
                }
            }
        }
    } else {
        st = actor->f09;
        if (!(st >= 2 && st < 4) && !(st >= 4 && st < 6) && !(actor->fCA & 0x10) && st != 8) { /* Matching form: a u8 copy of f09 with range tests ((u32)(st - 2) < 2 adds a mask) */
            s8 cd = *(s8 *)((u8 *)actor + 0x386); /* PS1-layout; matching form: a signed byte copy, an s32 local changes 34 listing lines and shrinks the function from 2324 to 2320 bytes */
            if (cd != 0) {
                *(s8 *)((u8 *)actor + 0x386) = cd - 1; /* PS1-layout */
            }
            if (actor->fCA & 8) {
                if (actor->f09 != 1) {
                    if (func_80031DCC((VECTOR *)((u8 *)actor + 0x1C /* PS1-layout */), actor->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        u32 d = actor->f80;
                        if (d > 0x80000) {
                            actor->f09 = 1;
                            actor->state = 0;
                        } else {
                            if (d <= 0x1E847 && *(s8 *)((u8 *)actor + 0x386) == 0) { /* PS1-layout */
                                if (actor->f03 != 2) {
                                    actor->f09 = 3;
                                    actor->state = 0;
                                } else {
                                    actor->f09 = 3;
                                    actor->state = 5;
                                    bytes64->f2 = 0;
                                    bytes64->f1 = 0;
                                    bytes64->f0 = 0;
                                }
                                *(s16 *)(tail + 0x3A) = 0x80; /* PS1-layout: f382 */
                            } else {
                                actor->f09 = 0;
                                actor->state = 6;
                                if (!(flags[6] & 0x80)) { /* PS1-layout */
                                    flags[7] = 0; /* PS1-layout */
                                    flags[6] |= 0x80; /* PS1-layout */
                                }
                                *(s16 *)(tail + 0x3A) = 0x10; /* PS1-layout: f382 */
                                if (actor->f03 != 2 && !(flags[6] & 1)) { /* PS1-layout */
                                    actor->f09 = 4;
                                    actor->fAC = 5;
                                    flags[6] = (flags[6] | 3) & 0x7F; /* PS1-layout */
                                    func_800322A8((u8 *)actor, (u8)actor->fAC, 0); /* fAC read back after its store, as the original does: caching it in a local changes 21 lines and shrinks the function from 2324 to 2320 bytes (formlint) */
                                }
                            }
                        }
                    } else {
                        actor->f09 = 0;
                        actor->state = 6;
                        if (!(actor->fCA & 0x80)) {
                            actor->padCB[0] = 0;
                            actor->fCA |= 0x80;
                        }
                        actor->f382 = 0x10;
                        if ((u32)actor->f80 <= 0x1E847) {
                            if (*(s8 *)((u8 *)actor + 0x386) == 0) { /* PS1-layout */
                                if (actor->f03 != 2) {
                                    actor->f09 = 3;
                                    actor->state = 0;
                                } else {
                                    actor->f09 = 3;
                                    actor->state = 5;
                                    bytes64->f2 = 0;
                                    bytes64->f1 = 0;
                                    bytes64->f0 = 0;
                                }
                                flags[6] &= 0x7F; /* PS1-layout */
                                *(s16 *)(tail + 0x3A) = 0x80; /* PS1-layout: f382 */
                            }
                        }
                    }
                }
                if ((*(u32 *)((u8 *)actor + 8) /* PS1-layout: a word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)actor->fAC != 1) {
                    actor->fAC = 1;
                    func_800322A8((u8 *)actor, 1, 0);
                }
            } else if (actor->f09 == 0) {
                if (actor->state == 6) {
                    actor->f44 = 0x50;
                    actor->state = 0;
                    actor->f0F = 0;
                    actor->f385 = 0x78;
                    *((u8 *)actor + 0x384) = 0; /* PS1-layout */
                    actor->fCA &= 0x7E;
                }
            }
        }
    }
    PS1_FN(StgFn, D_8011E00C[actor->f09])(actor);
    if (*(u8 *)&actor->fA6 & 4) {
        func_8001A050(0x159, &actor->pos);
    } else if (*(u8 *)&actor->fA6 & 8) {
        func_8001A050(0x15A, &actor->pos);
    }
    st = actor->f09; /* Matching form: u8 copy and range test, as above */
    if (!(st >= 5 && st < 7) && st != 7) {
        func_8010D4FC(actor);
    }
    if (actor->f03 == 2) {
        if (((s16)actor->f15E & 0x8000) && bytes64->f2 == 0) { /* PS1-layout */
            actor->f00 &= 0xFD;
        }
        if (!(actor->f00 & 2)) { /* Matching form: the copy and the call are written in each arm (the arms differ in the last argument only) */
            *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
            func_800341BC(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, *(s8 *)((u8 *)actor + 0x73) | 0x04080000, 0x800000, 0x80); /* PS1-layout */
        } else {
            *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
            func_800341BC(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, *(s8 *)((u8 *)actor + 0x73) | 0x04080000, 0x800000, 0); /* PS1-layout */
        }
    } else {
        *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
        func_800341BC(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, *(s8 *)((u8 *)actor + 0x73) | 0x04080000, 0x800000, 0); /* PS1-layout */
    }
    if (flags[6] & 2) { /* PS1-layout */
        local_off[0] = 0;
        local_off[1] = 0x4D0;
        local_off[2] = -0x20;
        ApplyMatrix((MATRIX *)((u8 *)actor + 0x228) /* PS1-layout */, (SVECTOR *)local_off, &world_off);
        ((StgPos *)tail)->x = actor->f180[2].vx + world_off.vx;
        ((StgPos *)tail)->y = actor->f180[2].vy + world_off.vy;
        ((StgPos *)tail)->z = actor->f180[2].vz + world_off.vz;
        func_800341BC(tail, 0x28, 0, 0x8000, actor->f01, tail + 0x18 /* PS1-layout */, *(u16 *)(flags + 4) | 0x05080000, 0, 0x80); /* PS1-layout */
        ApplyMatrix((MATRIX *)((u8 *)actor + 0x268) /* PS1-layout */, (SVECTOR *)local_off, &world_off);
        ((StgPos *)tail)->x = actor->f180[4].vx + world_off.vx;
        ((StgPos *)tail)->y = actor->f180[4].vy + world_off.vy;
        ((StgPos *)tail)->z = actor->f180[4].vz + world_off.vz;
        func_800341BC(tail, 0x28, 0, 0x8000, actor->f01, tail + 0x18 /* PS1-layout */, *(u16 *)(flags + 4) | 0x05080000, 0, 0x80); /* PS1-layout */
    }
    if (actor->f03 != 2 && (actor->f00 & 2)) {
        func_8002C8CC((u8 *)actor, 0xA0, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010B998(u8 *rec) {
    func_80031824(rec);
}

extern s8 Game_stage;
/* When f80 (as unsigned) <= 0x80000 or Game_stage (halfword) is 0x21D: f08 = 1, f09 = 5, state = 0, fAC = 6, func_800322A8 (record, 6, 0), fCA |= 0x40; otherwise func_80032488 on the record. With f03 == 2: f15E = -0x8000 and the bytes at +0x64..+0x66 = 0. */
void func_8010B9B8(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *temp_s1;

    void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

    temp_s1 = (u8 *)arg0 + 0x64; /* PS1-layout */
    if (((u32)arg0->f80 <= 0x80000U) || (*(u16 *)&Game_stage == 0x21D)) {
        arg0->f08 = 1;
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->fCA |= 0x40;
    } else {
        func_80032488(arg0);
    }
    if (arg0->f03 == 2) {
        *(s16 *)&arg0->f15E = -0x8000;
        temp_s1[2] = 0;
        temp_s1[1] = 0;
        temp_s1[0] = 0;
    }
}

extern u32 D_8011E030[];

/* Colour-fade step of a stage object: runs the state handler D_8011E030[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void func_8010BA74(StgRec *obj) {
    u8 *chan = (u8 *)obj + 0x64; /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, D_8011E030[obj->state])(obj);
    if (obj->f03 == 2) {
        red = chan[0] & 0x1F; /* PS1-layout */
        green = chan[1] & 0x1F; /* PS1-layout */
        blue = chan[2] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan[0] -= 4; /* PS1-layout */
        chan[1] -= 4; /* PS1-layout */
        if ((s8)chan[0] < 0) { /* PS1-layout */
            chan[0] = 0; /* PS1-layout */
            chan[1] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan[2]--; /* PS1-layout */
            if ((s8)chan[2] < 0) { /* PS1-layout */
                chan[2] = 0; /* PS1-layout */
            }
        }
    }
}

void func_8010BE3C(StgRec *arg0);
/* When fC4 has mask 0xF00: f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE if f56 > f380 else 0xD, func_800322A8 (record, fAC, 0), func_8010BE3C, return. Otherwise func_8002FEA4 (record, f44, 0, 0). f385 nonzero just counts down. At 0, with fA6 == 1: when f1DA has mask 1 clear, the byte at +0x384 is incremented if f0F is 0, and when that byte is not 1, f385 = 0x78, f0F = 0 and return. Otherwise (and with f1DA mask 1 set): state = 3, f0D = -0x80, f0E = 0, f0F = 3, the position at +0x378 = pos, f385 = 0xA, +0x384 = 0, f380 = f56. */
void func_8010BB60(StgRec *arg0) {
    s8 timer;
    s32 grp;

    if (arg0->fC4 & 0xF00) {
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state = 5;
        if (arg0->f56 > arg0->f380) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_8010BE3C((StgRec *)arg0);
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    timer = arg0->f385;
    if (timer == 0) {
        grp = arg0->fA6;
        if (grp == 1) {
            if (!(arg0->f1DA & 1)) {
                if (*(s8 *)&arg0->f0F == 0) {
                    *(u8 *)((u8 *)arg0 + 0x384) += 1; /* PS1-layout */
                }
                if (*(u8 *)((u8 *)arg0 + 0x384) != grp) { /* PS1-layout */
                    arg0->f385 = 0x78;
                    arg0->f0F = 0;
                    return;
                }
            }
            arg0->state = 3;
            arg0->f0D = -0x80;
            arg0->f0E = 0;
            arg0->f0F = 3;
            *(StgPos *)((u8 *)arg0 + 0x378) = arg0->pos; /* PS1-layout */
            arg0->f385 = 0xA;
            *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
            arg0->f380 = arg0->f56;
        }
    } else {
        arg0->f385 = timer - 1;
    }
}

/* Turns f56 by 0x40 per call toward f380 - 0x400 (f0E == 0, down) or f380 + 0x400 (f0E nonzero, up), masked 0xFFF; on arriving, state = 2 and f385 = 5. f56 is masked 0xFFF. */
void func_8010BCC8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    StgRec *r;
    s16 next;

    r = (StgRec *)arg0;
    if ((s8) r->f0E == 0) {
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) {
            goto arrived;
        }
        next = r->f56 - 0x40;
        goto store;
    }
    if (r->f56 != ((r->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    r->state = 2;
    r->f385 = 5;
    goto masked;
store_up:
    next = r->f56 + 0x40;
store:
    r->f56 = next;
masked:
    r->f56 = (s16) ((u16) r->f56 & 0xFFF);
}

/* f385 counts down (byte); at 0: f44 = 0x50, f385 = 0x78, state = 0, fAC = 1, fCA &= 0xFE, func_800322A8 (record, 1, 0). */
void func_8010BD50(StgRec *arg0) {
    s32 timer;

    timer = *(u8 *)&arg0->f385 - 1;
    *(u8 *)&arg0->f385 = timer;
    /* low-byte zero test kept: a direct byte test emits andi 0xFF instead of the original sll 24, and a full-width test would lose the wraparound */
    if (((u32)timer << 0x18) == 0) {
        arg0->f44 = 0x50;
        *(u8 *)&arg0->f385 = 0x78;
        arg0->state = 0;
        arg0->fAC = 1;
        arg0->fCA = arg0->fCA & 0xFE;
        func_800322A8((u8 *)arg0, 1, 0);
    }
}

/* state = 1, f385 = 0xA; with f1DA mask 1 set f0E = 0 and fAC = 0xD, else f0E = 1 and fAC = 0xE; func_800322A8 (record, fAC, 0). */
void func_8010BDB4(StgRec *arg0) {
    arg0->state = 1;
    arg0->f385 = 0xA;
    if ((u16)arg0->f1DA & 1) {
        arg0->f0E = 0;
        arg0->fAC = 0xD;
    } else {
        arg0->f0E = 1;
        arg0->fAC = 0xE;
    }
    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
}

/* f385 == 0: state = 1; otherwise f385 counts down. */
void func_8010BE0C(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

/* Turns f56 by 0x80 toward f380 (up when f380 >= f56, else down); when they are equal: f44 = 0x50, state = 0, f0F = 0, the byte at +0x384 = 0, fAC = 1, fCA &= 0xFE, func_800322A8 (record, 1, 0). f56 is masked 0xFFF. */
void func_8010BE3C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    StgRec *r = (StgRec *)arg0;
    /* kept s16: widening changes the code (the function shrinks by 8 bytes) */
    s16 heading = r->f56;
    s32 target = r->f380;

    if (heading == target) {
        r->f44 = 0x50;
        r->state = 0;
        r->f0F = 0;
        *((u8 *)r + 0x384) = 0; /* PS1-layout */
        r->fAC = 1;
        r->fCA = r->fCA & 0xFE;
        func_800322A8(arg0, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010BED8(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout */

    if (arg0->f03 == 2 && (*(u32 *)((u8 *)arg0 + 0x08) /* PS1-layout */ & 0xFFFF00) == 0x60000) {
        if (arg0->padCB[0] < 0xB4U) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f382)) & 0xFFF);
            func_8002FEA4((u8 *)arg0, (s32)arg0->f44, 0, 0);
            arg0->padCB[0]++;
            return;
        }
        arg0->padCB[0] = 0;
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->fCA &= 0x7F;
        return;
    }
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, *(s16 *)(sub + 0x3A) /* PS1-layout */)) & 0xFFF);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010BED8);
#endif

extern u32 D_8011E04C[];
/* An object-loop step: runs the record's per-state handler D_8011E04C[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py). */
void func_8010BFE4(StgRec *obj) {
    u8 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, D_8011E04C[obj->state])(obj);
    /* PS1-layout: ramp is the three colour bytes at +0x64, +0x65, +0x66 of the record */
    ramp = (u8 *)obj + 0x64;
    if (obj->f03 == 2) {
        hold = *(s8 *)&obj->f387;
        if (hold == 0) {
            /* PS1-layout: the three 5-bit channels are read into narrow locals first (the original loads all three bytes before the masks);
             * as u32/s32: b0 12, b1 13, b2 4 differing lines; with the masks inline instead of locals: 13 to 16 lines. */
            u8 b0 = ramp[0] & 0x1F;
            u8 b1 = ramp[1] & 0x1F;
            u8 b2 = ramp[2] & 0x1F; /* u8: see above */
            obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
            /* PS1-layout: the +0x66 channel steps up */
            n = ramp[2] + 1;
            ramp[2] = n;
            tint = obj->f15E | (-0x8000);
            obj->f15E = tint;
            /* PS1-layout: the ramp bytes again */
            if ((s8)ramp[2] >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp[2] = 0x10; /* PS1-layout */
                /* PS1-layout: channels +0x64, +0x65 */
                if ((s8)ramp[0] != 0x10) {
                    ramp[0] = ramp[0] + 4; /* PS1-layout */
                    ramp[1] = ramp[1] + 4; /* PS1-layout */
                }
            }
        } else {
            obj->f387 = hold - 1;
            *(s16 *)&obj->f15E = -0x8000;
            /* PS1-layout: the three channels cleared */
            ramp[2] = 0;
            ramp[1] = 0;
            ramp[0] = 0;
        }
    }
}

/* fAC = 0, func_800322A8 (record, 0, 0), f385 = 0xA, f1DE = 0x5A, state = 1, f387 = 1. */
void func_8010C0F4(StgRec *arg0) {
    arg0->fAC = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f385 = 0xA;
    arg0->f1DE = 0x5A;
    arg0->state = 1;
    arg0->f387 = 1;
}

/* f387 = 1. While f385 is nonzero it counts down and f56 += func_80031BEC (pos, the player's pos, f56, 0x80), masked 0xFFF and the call returns. Otherwise fAC = 2, func_800322A8 (record, 2, 0); with f03 == 2, f387 = 7 and the bytes at +0x64..+0x66 = 0; f44 = 0x1E0, state = 2, f382 = 0x10. */
void func_8010C144(StgRec *arg0) {
    s8 t;

    arg0->f387 = 1;
    t = arg0->f385;
    if (t != 0) {
        arg0->f385 = --t;
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80)) & 0xFFF;
        return;
    }
    arg0->fAC = 2;
    func_800322A8((u8 *)arg0, 2, 0);
    if (arg0->f03 == 2) {
        arg0->f387 = 7;
        *((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x65) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x66) = 0; /* PS1-layout */
    }
    arg0->f44 = 0x1E0;
    arg0->state = 2;
    arg0->f382 = 0x10;
}

extern u8 D_800B51CC[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
void func_8010C37C(StgRec *arg0);
void func_8010C4A4(u8 *);
/* When func_80031DCC (+0x1C, f56, 0x400, the player's fix, the player's rot.y, 0x400) is 0 or f1DE is 0: with f03 == 2 and f1DE == 0, f09 = 5, state = 0, fAC = 6, func_800322A8 (record, 6, 0), fCA |= 0x40, return; otherwise state = 3, f385 = 0x14, the byte at +0xCB = 0, fCA |= 0x80, func_8010C37C. Otherwise f1DE counts down; when f80 (as unsigned) <= 0x1387F: fAC = 4, f09 = 2, fCA |= 2, func_800322A8 (record, fAC, 0), sound 0x15B at pos, the halfword at +0xC8 = byte +0xC of the record D_80098844[f02] translates to, func_8010C4A4; else func_8010BED8. */
void func_8010C20C(StgRec *arg0) {
    /* NEEDED: arg0->f1DE is read twice; cached in a local it is 26 differing lines */
    if ((func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)D_800B51CC, D_800B5206[0], 0x400) == 0) || (arg0->f1DE == 0)) {
        if ((arg0->f03 == 2) && (arg0->f1DE == 0)) {
            arg0->f09 = 5;
            arg0->state = 0;
            arg0->fAC = 6;
            func_800322A8((u8 *)arg0, 6, 0);
            arg0->fCA |= 0x40;
            return;
        }
        arg0->state = 3;
        arg0->f385 = 0x14;
        arg0->padCB[0] = 0;
        arg0->fCA |= 0x80;
        func_8010C37C(arg0);
        return;
    }
    arg0->f1DE--;
    if ((u32)arg0->f80 <= 0x1387F) {
        arg0->fAC = 4;
        arg0->f09 = 2;
        arg0->fCA |= 2;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_8001A050(0x15B, &arg0->pos);
        *(s16 *)((u8 *)arg0 + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xC]; /* PS1-layout */
        func_8010C4A4((u8 *)arg0);
        return;
    }
    func_8010BED8(arg0);
}

/* When fC4 has mask 0xF00: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) & 0xFFF, fAC = 0xE if f380 < f56 else 0xD, func_800322A8 (record, fAC, 0), func_8010BE3C, return. Otherwise, while f385 is nonzero: func_8002FEA4 (f44, 0, 0) and f385 counts down; at 0, with fA6 != 1 only func_8002FEA4 (f44, 0, 0); with fA6 == 1, f09 = 0 and f44 = 0x50. */
void func_8010C37C(StgRec *arg0) {
    if (arg0->fC4 & 0xF00) {
        arg0->f44 = 0x50;
        arg0->state = 5;
        arg0->f09 = 0;
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF; /* NEEDED: arg0->f56 is read twice; cached in a local it is 11 differing lines, 244 -> 248 B */
        if (arg0->f380 < arg0->f56) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_8010BE3C((void *)arg0); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
        return;
    }
    if (arg0->f385 != 0) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f385 = arg0->f385 - 1;
        return;
    }
    if (arg0->fA6 != 1) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

/* While f385 is nonzero it counts down; then f09 = 0 and f44 = 0x50. */
void func_8010C470(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

#ifdef NON_MATCHING
/* Per-frame update: calls func_8010BED8 while fA6 == 0; in state 2 packs the three 5-bit
 * fade bytes (+0x64..0x66) into f15E and steps them (+0x66 held at 0x10, +0x64/+0x65 by 4
 * once it is reached); when fA7 == -1 leaves: state 2 sets f09 = 8, else resets the walk.
 * Same body as st13 func_8010DEF4 (docs/hard-m7-stagefam8.md). */
void func_8010C4A4(u8 *arg0) {
    StgRec *rec = (StgRec *)arg0;
    u8 *fade = (u8 *)rec + 0x64;   /* PS1-layout */
    u8 *group = (u8 *)rec + 0x348; /* PS1-layout */
    u8 *flags = (u8 *)rec + 0xC4; /* PS1-layout */

    if (rec->fA6 == 0) {
        rec->f382 = 0x20;
        func_8010BED8(rec);
    }
    if (rec->f03 == 2) {
        rec->f15E = (fade[0] & 0x1F) | ((fade[1] & 0x1F) << 5) | ((fade[2] & 0x1F) << 10); /* PS1-layout */
        fade[2]++; /* PS1-layout */
        rec->f15E = (s16)rec->f15E | (s16)0x8000;
        if ((s8)fade[2] >= 0x10) { /* PS1-layout */
            rec->f15E &= 0x7FFF;
            fade[2] = 0x10; /* PS1-layout */
            if ((s8)fade[0] != 0x10) { /* PS1-layout */
                fade[0] = (s8)fade[0] + 4; /* PS1-layout */
                fade[1] += 4; /* PS1-layout */
            }
        }
    }
    if (rec->fA7 == -1) {
        if (rec->f03 != 2) {
            flags[6] &= 0xFD; /* PS1-layout */
            rec->f44 = 0x50;
            rec->f09 = 0;
            *(s16 *)(group + 0x3A) = 0x10; /* PS1-layout */
            group[0x3E] = 0x3C; /* PS1-layout */
            flags[6] |= 0x80; /* PS1-layout */
            flags[7] = 0; /* PS1-layout */
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010C4A4);
#endif

extern u32 D_8011E060[];

/* Runs the state handler of a stage record: calls the function that the table D_8011E060 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010C5F8(StgRec *obj) {
    PS1_FN(StgFn, D_8011E060[obj->state])(obj);
}

/* step = func_80031BEC (pos, the player's pos, f56, f382); f56 += step, masked 0xFFF; when step (as s16) is 0: fAC = 3, fCA |= 2, func_800322A8 (record, fAC, 0), state = 1, the halfword at +0xC8 = byte +0xB of the record D_80098844[f02] translates to. */
void func_8010C634(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 step;
    s32 model;

    step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f382);
    arg0->f56 = (arg0->f56 + step) & 0xFFF;
    if ((s16)step == 0) {
        arg0->fAC = 3;
        arg0->fCA = arg0->fCA | 2;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC /* unsigned reload (lbu) of the s8 field, kept for the match */, 0);
        /* the descriptor byte is read before the state store, kept for the match */
        model = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB]; /* PS1-layout: model byte at descriptor +0xB */
        arg0->state = 1;
        *(s16 *)((u8 *)arg0 + 0xC8) = model; /* PS1-layout */
    }
}

/* fA6 == 2 sets state = 2. */
void func_8010C6DC(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

/* f395 += 8; fA6 == 1 sets state = 3. */
void func_8010C6F8(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

/* f395 -= 8; when f395 < 0x21: state = 4, fCA &= 0xFD. */
void func_8010C720(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

/* When fA7 == -1: the byte at +0x386 = 0x3C; f03 != 2 gives f09 = 0, state = 6, else f09 = 8, state = 0; when the byte at +0xCA has mask 0x80, the byte at +0xCB = 0 (and mask 0x80 is ORed into +0xCA again); the halfword at +0x382 = 0x10, fAC = 1, func_800322A8 (record, 1, 0). */
void func_8010C758(StgRec *arg0) {
    u8 *grp = (u8 *)arg0 + 0x348; /* PS1-layout */
    u8 *flags = (u8 *)arg0 + 0xC4; /* PS1-layout */

    if (arg0->fA7 == -1) {
        *((u8 *)arg0 + 0x386) = 0x3C; /* PS1-layout */
        if (arg0->f03 != 2) {
            arg0->f09 = 0;
            arg0->state = 6;
        } else {
            arg0->f09 = 8;
            arg0->state = 0;
        }
        if (flags[6] & 0x80) { /* PS1-layout */
            flags[7] = 0; /* PS1-layout */
            flags[6] = flags[6] | 0x80; /* PS1-layout */
        }
        *(s16 *)(grp + 0x3A) = 0x10; /* PS1-layout */
        arg0->fAC = 1;
        func_800322A8((u8 *)arg0, 1, 0);
    }
}

/* Starts animation 5, sets state 6 and advances the packed tint
 * from the three bytes at +0x64. The actor identity is unknown.
 * Same body as st1d func_80109F78 (docs/hard-m7-stagefam8.md). */
#ifdef NON_MATCHING
void func_8010C7F4(StgRec *obj) {
    u8 *channels = (u8 *)obj + 0x64; /* PS1-layout */
    u32 red, green, blue, tint;

    obj->fAC = 5;
    func_800322A8((u8 *)obj, 5, 0);
    obj->state = 6;
    red = channels[0] & 0x1F; /* PS1-layout */
    green = channels[1] & 0x1F; /* PS1-layout */
    blue = channels[2] & 0x1F; /* PS1-layout */
    obj->f15E = red | (green << 5) | (blue << 10);
    channels[2]++; /* PS1-layout */
    tint = obj->f15E | (-0x8000);
    obj->f15E = tint;
    if ((s8)channels[2] >= 0x10) { /* PS1-layout */
        obj->f15E = tint & 0x7FFF;
        channels[2] = 0x10; /* PS1-layout */
        if ((s8)channels[0] != 0x10) { /* PS1-layout */
            channels[0] += 4; /* PS1-layout */
            channels[1] += 4; /* PS1-layout */
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010C7F4);
#endif

/* Turns toward the player with limit f382 and advances the packed
 * tint from the bytes at +0x64. The fA7 == -1 marker resets state;
 * the actor identity is unknown. Same body as st1d func_8010A040
 * (docs/hard-m7-stagefam8.md). */
#ifdef NON_MATCHING
void func_8010C8BC(StgRec *obj) {
    u8 *channels = (u8 *)obj + 0x64; /* PS1-layout */
    s32 turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, obj->f382);

    obj->f56 = (s16)(((u16)obj->f56 + turn) & 0xFFF); /* f56 is read after the call */
    if (obj->fA7 == -1) {
        obj->state = 0;
    }
    obj->f15E = ((channels[1] & 0x1F) << 5) | (channels[0] & 0x1F) | ((channels[2] & 0x1F) << 10); /* PS1-layout */
    channels[2]++; /* PS1-layout */
    obj->f15E = (s16)obj->f15E | (s16)0x8000;
    if ((s8)channels[2] >= 0x10) { /* PS1-layout */
        obj->f15E &= 0x7FFF;
        channels[2] = 0x10; /* PS1-layout */
        if ((s8)channels[0] != 0x10) { /* PS1-layout */
            channels[0] = (s8)channels[0] + 4; /* PS1-layout */
            channels[1] += 4; /* PS1-layout */
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010C8BC);
#endif

/* f56 += func_80031BEC (pos, D_800B51C4, f56, f382), masked 0xFFF. fA7 == -1 sets f09 = 1, state = 0. With f03 == 2: f15E = the bytes at +0x64, +0x65 and +0x66, each masked 0x1F, packed at shifts 0, 5 and 10; then the bytes at +0x64 and +0x65 -= 4; when the byte at +0x64 goes negative (as s8) both are 0 and f15E |= 0x8000; when f15E is then negative (as s16), the byte at +0x66 -= 1, clamped to 0. */
void func_8010C9A8(StgRec *r) {
    u8 *c0;
    u8 *c1;
    u8 *c2;
    u8 v;
    s32 a, b, c;

    r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, r->f382)) & 0xFFF;
    if (r->fA7 == -1) {
        r->f09 = 1;
        r->state = 0;
    }
    if (r->f03 == 2) {
        c0 = (u8 *)&r->f64;
        c1 = c0 + 1;
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | (b << 5) | (c << 10);
        *c0 -= 4;
        *c1 -= 4;
        if ((s8)*c0 < 0) {
            *c0 = 0;
            *c1 = 0;
            r->f15E |= 0x8000;
        }
        if ((s16)r->f15E & 0x8000) {
            v = *c2 - 1;
            *c2 = v;
            if ((s8)v < 0) {
                *c2 = 0;
            }
        }
    }
}

s32 func_80048E6C(u8 *rec);
s32 func_8004B414(u8 *rec);
extern u32 D_8011E07C[];

/* Runs the handler D_8011E07C[state]. With f03 == 2 the bytes at +0x64..+0x66 do the same packing and countdown as func_8010C9A8, except that the byte at +0x66 == 0 sets f15E = -0x8000 and clears the three bytes. Then func_80032488; the word at +0xC4 = func_8004B414; temp = func_80048E6C. When the byte at +0xCA has no mask 0x40: if temp minus the halfword at +0x2E is >= 0x10, f09 != 5 sets f09 = 5, state = 0, fAC = 6, func_800322A8 (record, 6, 0); else, when f09 == 5 and state != 2: state = 2, fAC = 7, func_800322A8 (record, 7, 0), f74 = 0; and in that else branch, whichever of those happened, pos.y = temp, f20 = temp << 0x10. */
void func_8010CAB4(StgRec *arg0) {
    s32 temp_s1;
    u8 *blk;
    s8 temp_v0; /* kept s8: s32 changes 23 lines (484 -> 480 bytes) */
    s32 temp_v0_2;

    blk = (u8 *)arg0 + 0xC4; /* PS1-layout: the block at 0xC4 (word, then flags at +6) */
    PS1_FN(StgFn, D_8011E07C[arg0->state])(arg0);
    if (arg0->f03 == 2) {
        temp_v0 = *(s8 *)((u8 *)arg0 + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (temp_v0 == 0) {
            *(s16 *)((u8 *)arg0 + 0x15E) = -0x8000; /* PS1-layout */
            *((u8 *)arg0 + 0x66) = 0;
            *((u8 *)arg0 + 0x65) = 0;
            *((u8 *)arg0 + 0x64) = 0;
        } else {
            arg0->f15E = (*((u8 *)arg0 + 0x64) & 0x1F) | ((*((u8 *)arg0 + 0x65) & 0x1F) << 5) | ((temp_v0 & 0x1F) << 0xA); /* PS1-layout */
            *((u8 *)arg0 + 0x64) = *((u8 *)arg0 + 0x64) - 4; /* PS1-layout */
            *((u8 *)arg0 + 0x65) = *((u8 *)arg0 + 0x65) - 4; /* PS1-layout */
            if (*(s8 *)((u8 *)arg0 + 0x64) < 0) {
                *((u8 *)arg0 + 0x64) = 0;
                *((u8 *)arg0 + 0x65) = 0;
                arg0->f15E = arg0->f15E | 0x8000;
            }
            if ((s16)arg0->f15E & 0x8000) { /* kept as a reread: a cached local changes 26 lines (484 -> 480 bytes) */
                temp_v0_2 = *((u8 *)arg0 + 0x66) - 1; /* PS1-layout */
                *((u8 *)arg0 + 0x66) = temp_v0_2;
                if ((s8)temp_v0_2 < 0) {
                    *((u8 *)arg0 + 0x66) = 0;
                }
            }
        }
    }
    func_80032488(arg0);
    *(s32 *)blk = func_8004B414((u8 *)arg0);
    temp_s1 = func_80048E6C((u8 *)arg0);
    if (!(blk[6] & 0x40)) {
        if ((temp_s1 - *(s16 *)((u8 *)arg0 + 0x2E)) >= 0x10) { /* PS1-layout: halfword at 0x2E */
            if (arg0->f09 != 5) {
                arg0->f09 = 5;
                arg0->state = 0;
                arg0->fAC = 6;
                func_800322A8((u8 *)arg0, 6, 0);
            }
        } else {
            if (arg0->f09 == 5) {
                if (arg0->state != 2) {
                    arg0->state = 2;
                    arg0->fAC = 7;
                    func_800322A8((u8 *)arg0, 7, 0);
                    arg0->f74 = 0;
                }
            }
            arg0->pos.y = temp_s1;
            arg0->f20 = (s32)((u32)temp_s1 << 0x10);
        }
    }
}

/* fA6 == 1: f46 = -0x200, state = 1, f74 = 1, sound 0x15F at pos. */
void func_8010CC98(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

/* func_8002FEA4 (record, f44, f46, 0); f46 += f4E; when f46 >= 0: with f1DC == 2, f56 += func_80031BEC (pos, D_800B51C4, f56, 0x10), masked 0xFFF; fCA &= 0xBF. */
void func_8010CCE0(StgRec *arg0) {
    s16 temp_v0;

    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    temp_v0 = arg0->f46 + arg0->f4E;
    arg0->f46 = temp_v0;
    if (temp_v0 >= 0) {
        if (arg0->f1DC == 2) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x10)) & 0xFFF);
        }
        arg0->fCA &= 0xBF;
    }
}

/* When fA7 == -1: fAC = 1, func_800322A8 (record, 1, 0), f44 = 0x50, f09 = 0, state = 0, f0F = 0, f385 = 0x78, the byte at +0x384 = 0, fCA &= 0xFC. */
void func_8010CD7C(StgRec *arg0) {
    if (arg0->fA7 == -1) {
        arg0->fAC = 1;
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f44 = 0x50;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0F = 0;
        arg0->f385 = 0x78;
        *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
        arg0->fCA &= 0xFC;
    }
}

/* Per-frame step of a stage record (same code as st0e func_80104624 and st1d func_8010A570). While f03 is 2 it pulses the three
 * colour bytes at +0x64 into f15E; switch on state moves it with func_8002FFC4 or plays animations when fA7 is -1, state 4 turns f56 toward
 * the player; then func_80032488, fC4 = func_8004B414 and, on the floor (func_80048E6C == pos.y), animation 9 or 0xB and state 2. */
void func_8010CDEC(StgRec *arg0) {
    StgTail348B *p348;
    StgHitC4 *p0C4;
    u8 *chan;
    s32 col;
    u8 r, g, b; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 v;

    p348 = (StgTail348B *)((u8 *)arg0 + 0x348); /* PS1-layout */
    p0C4 = (StgHitC4 *)((u8 *)arg0 + 0xC4); /* PS1-layout */
    if (arg0->f03 == 2) {
        chan = (u8 *)arg0 + 0x64; /* PS1-layout: three colour channel bytes */
        r = chan[0] & 0x1F; /* PS1-layout */
        g = chan[1] & 0x1F; /* PS1-layout */
        b = chan[2] & 0x1F; /* PS1-layout */
        arg0->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        chan[2]++; /* PS1-layout */
        col = arg0->f15E | ~0x7FFF;
        arg0->f15E = col;
        if ((s8)chan[2] >= 0x10) { /* PS1-layout */
            arg0->f15E = col & 0x7FFF;
            chan[2] = 0x10; /* PS1-layout */
            if ((s8)chan[0] != 0x10) { /* PS1-layout */
                chan[0] += 4; /* PS1-layout */
                chan[1] += 4; /* PS1-layout */
            }
        }
    }
    switch (arg0->state) {
    case 0:
        func_8002FFC4((s16 *)&((StgMove *)arg0)->pos, (s32 *)&((StgMove *)arg0)->fix, (arg0->f56 + 0x800) & 0xFFF, arg0->f44, arg0->f46, 0);
        arg0->f46 += arg0->f4E;
        break;
    case 1:
        func_8002FFC4((s16 *)&((StgMove *)arg0)->pos, (s32 *)&((StgMove *)arg0)->fix, arg0->f56 & 0xFFF, arg0->f44, arg0->f46, 0);
        arg0->f46 += arg0->f4E;
        break;
    case 2:
        if (arg0->fA7 == -1) {
            arg0->fAC = 0xC;
            func_800322A8((u8 *)arg0, 0xC, 0);
            arg0->state = 3;
        }
        break;
    case 3:
    case 4:
        if (arg0->fA7 == -1) {
            if (arg0->f03 == 2 && (p0C4->f4.b.flags & 0x10)) {
                arg0->f09 = 8;
                arg0->state = 0; /* stored in each arm: one store after the if/else is scheduled after li 0x50/sh f44 */
            } else {
                arg0->fAC = 1;
                func_800322A8((u8 *)arg0, 1, 0);
                arg0->f09 = 0;
                arg0->state = 0;
            }
            arg0->f44 = 0x50;
            arg0->f0F = 0;
            p348->f3D = 0x78;
            p348->f3C = 0;
            p0C4->f4.b.flags = 0;
            arg0->f395 = 0x20;
        }
        if (arg0->state == 4) {
            arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80);
            arg0->f56 &= 0xFFF;
        }
        break;
    }
    func_80032488((u8 *)arg0);
    p0C4->f0 = func_8004B414((u8 *)arg0); /* fC4 through the p0C4 pointer, as the original does */
    v = func_80048E6C((u8 *)arg0);
    if ((p0C4->f4.w & 0x300000) == 0x100000 && v == arg0->pos.y) {
        /* the animation call is written in each arm: a shared one compiles to a different register use */
        if (arg0->state == 0) {
            arg0->fAC = 9;
            func_800322A8((u8 *)arg0, 9, 0);
        } else {
            arg0->fAC = 0xB;
            func_800322A8((u8 *)arg0, 0xB, 0);
        }
        arg0->state = 2;
        p0C4->f4.b.flags |= 0x20;
    }
}

/* The same function as st0e's func_801048F8 (identical asm: tools/families.py). */
void func_8010D0C0(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 5;
        ((ObjHdr *)temp_v0)->kind = 0x80;
        temp_v0->f3 = 0x40;
        *(Bytes8 *)&temp_v0->f38 = *(Bytes8 *)&arg0->f180[0];
        func_80047148(arg0, &arg0->f180[0]);
    }
    arg0->f08 = 2;
    arg0->f00 &= 0xFD;
}

extern u32 D_8011E088[];

/* Runs the handler D_8011E088[state]. When f387 is 0 the bytes at +0x64..+0x66 do the same packing and countdown into f15E as func_8010C9A8 (without its f03 test); otherwise f387 counts down and f15E = 0x4210. */
void func_8010D148(StgRec *arg0) {
    u8 *c = (u8 *)arg0 + 0x64; /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 r, g, b;
    s8 timer; /* narrow s8: an s32 local changes 10 lines and shrinks the function from 256 to 252 bytes */

    PS1_FN(StgU8Fn, D_8011E088[arg0->state])((u8 *)arg0);
    timer = *(s8 *)&arg0->f387;
    if (timer == 0) {
        r = c[0] & 0x1F; /* PS1-layout */
        g = c[1] & 0x1F; /* PS1-layout */
        b = c[2] & 0x1F; /* PS1-layout */
        arg0->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        c[0] -= 4; /* PS1-layout */
        c[1] -= 4; /* PS1-layout */
        if ((s8)c[0] < 0) { /* PS1-layout */
            c[0] = 0; /* PS1-layout */
            c[1] = 0; /* PS1-layout */
            arg0->f15E |= 0x8000;
        }
        if ((s16)arg0->f15E & 0x8000) {
            c[2]--; /* PS1-layout */
            if ((s8)c[2] < 0) { /* PS1-layout */
                c[2] = 0; /* PS1-layout */
            }
        }
    } else {
        arg0->f387 = timer - 1;
        arg0->f15E = 0x4210;
    }
}

/* Chooses animation D/E from the hit flag, saves the heading and enters state 1.
 * Sets the reaction flag and starts all three tint channels at 0x10. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0a336001a is the equivalence proof (no functest). */
void Stg_actor_reaction_begin(u8 *obj) {
    StgRec *actor = (StgRec *)obj; /* the table passes the record as u8 * */
    u8 *tint;
    u8 *reaction;

    reaction = (u8 *)actor + 0x348; /* PS1-layout */
    tint = (u8 *)actor + 0x64; /* PS1-layout */
    if (*(u16 *)&actor->f1DA & 1) {
        actor->fAC = 0xD;
        func_800322A8((u8 *)actor, 0xD, 0);
        actor->f0E = 0;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    } else {
        actor->fAC = 0xE;
        func_800322A8((u8 *)actor, 0xE, 0);
        actor->f0E = 1;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    }
    actor->state = 1;
    reaction[0x3F] = 1; /* PS1-layout */
    tint[0] = 0x10; /* PS1-layout */
    tint[1] = 0x10; /* PS1-layout */
    tint[2] = 0x10; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", Stg_actor_reaction_begin);
#endif

/* func_8010BCC8(record), then stores the bytes 1 at +0x387 and 0x10 at +0x64, +0x65 and +0x66. */
void func_8010D2FC(u8 *arg0) {
    func_8010BCC8((StgRec *)arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

/* fAC = 2, func_800322A8 (record, 2, 0), state = 3, f44 = 0x1E0, f382 = 0x10, f387 = 0xF, the bytes at +0x64..+0x66 = 0x10. */
void func_8010D33C(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* the table passes the record as u8 * */
    arg0->fAC = 2;
    func_800322A8((u8 *)arg0, 2, 0);
    arg0->state = 3;
    arg0->f44 = 0x1E0;
    arg0->f382 = 0x10;
    arg0->f387 = 0xF;
    *(u8 *)((u8 *)arg0 + 0x64) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x65) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x66) = 0x10; /* PS1-layout */
}

/* The same function as st0e's func_80104BDC (identical asm: tools/families.py). */
void func_8010D3A4(u8 *hdr) {
    StgRec *arg0 = (StgRec *)hdr;
    StgTail348 *tail = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */

    if ((arg0->fC4 & 0xF00) || (u32)arg0->f80 > 0x200000U) {
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF;
        if (arg0->f380 < arg0->f56) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state = 4;
        tail->u38.h.f380 = (arg0->f56 + 0x800) & 0xFFF;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
}

/* Same as func_8010BE3C: turns f56 by 0x80 toward f380; when they are equal: f44 = 0x50, f09 = 0, state = 0, f0F = 0, the byte at +0x384 = 0, fAC = 1, fCA &= 0xFE, func_800322A8 (record, 1, 0). f56 is masked 0xFFF. */
void func_8010D45C(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* the table passes the record as u8 * */
    /* kept s16: an s32 local changes twelve instructions and shrinks the function by 8 bytes */
    s16 cur;

    cur = arg0->f56;

    if (cur == arg0->f380) {
        arg0->f44 = 0x50;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0F = 0;
        *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
        arg0->fAC = 1;
        arg0->fCA = arg0->fCA & 0xFE;
        func_800322A8((u8 *)arg0, 1, 0);
    } else {
        arg0->f56 = (arg0->f380 < cur) ? cur - 0x80 : cur + 0x80;
    }
    arg0->f56 = (u16)arg0->f56 & 0xFFF;
}

/* func_80032488; fC4 = func_8004B414; y = func_80048E6C. When y minus pos2.y is >= 0x10: f09 = 5, state = 0, fAC = 6, func_800322A8 (record, 6, 0); otherwise pos.y = y and f20 = y << 16. */
void func_8010D4FC(StgRec *arg0) {
    s32 y;

    func_80032488(arg0);
    arg0->fC4 = func_8004B414((u8 *)arg0);
    y = func_80048E6C((u8 *)arg0);
    if (y - ((StgMove *)arg0)->pos2.y >= 0x10) {
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        return;
    }
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 16;
}

extern u32 D_8011E09C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011E09C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010D584(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011E09C[obj->f08])(obj);
}

extern u8 D_8011E0A8[];

/* Sets shield and motion fields from the actor type descriptor, including life and flags.
 * Runs bank/model setup and the animation helper, then enters state 1. */
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st09_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard-m7-families3.md): the four word stores at
 * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st14's Stg_actor_init and st1a's Stg_actor_init (they differ in the address stored at +0x78).
 *
 * The set-up of an actor record (PS1-layout offsets): the shield halfwords 0x158..0x15C = 0x200 and 0x15E = 0x4210, the motion halfwords +0x44..+0x58 cleared, the first byte |= 2, the bank wrapper
 * func_8002F9C4, func_80036478 on the sub-block at +0x348 (4, -0x60), the table address D_8011E0A8 at +0x78, +0x74 = 0; the life 0x6E and the gauge 0xB0 are byte +8 of the object type record (looked up
 * through D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record |
 * 0x01000000 (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
#ifdef NON_MATCHING
void Stg_actor_init(StgRec *actor) {
    u32 type_flags;

    actor->f158 = 0x02000200;
    actor->f15C = 0x200;
    actor->f15E = 0x4210;
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f48 = 0;
    actor->f46 = 0;
    actor->f44 = 0;
    actor->f50 = 0;
    actor->f4E = 0;
    actor->f4C = 0;
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, 0);
    func_80036478((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
    actor->f78 = PS1_A(D_8011E0A8);
    actor->f74 = 0;
    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    actor->f6E = actor->fB0;
    actor->fB2 = 0;
    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
    actor->f37C = 0x100;
    actor->f37E = 0x40;
    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
    func_800322A8((u8 *)actor, 0, 0);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", Stg_actor_init);
#endif

extern u32 D_8011E0B4[];
void func_8010D838(StgRec *r);
void func_8010DB84(StgRec *r);
void func_8010DAFC(StgRec *r);

/* Per-frame step of a stage object (kind not shown): saves the previous position, fixed-point position and rotation, sets f15E
 * to 0x4210, copies fAC to fAD and f74 to the byte after it, runs func_8010D838; unless f08 is 2 it stores func_8003648C(sub,
 * obj)'s result at +0x358, runs the state handler D_8011E0B4[f09], restarts the animation when fAC changed or steps it, calls
 * func_8010DB84 and func_8010DAFC, and calls func_8002C8CC with 0x78 when f00 bit 1 is set. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010D6EC(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    StgSub *sub = &obj->sub;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    obj->f15E = 0x4210;
    obj->fAD = obj->fAC;
    *((u8 *)obj + 0x75) = obj->f74; /* PS1-layout */
    func_8010D838(obj);
    if (obj->f08 != 2) {
        *(s32 *)((u8 *)obj + 0x358) = func_8003648C(sub, (u8 *)obj); /* PS1-layout */
        PS1_FN(StgFn, D_8011E0B4[obj->f09])(obj);
        if ((u8)obj->fAC != obj->fAD) {
            func_800322A8((u8 *)obj, (u8)obj->fAC, 0);
        } else {
            func_80032488(obj);
        }
        func_8010DB84(obj);
        func_8010DAFC(obj);
        if (obj->f00 & 2) {
            func_8002C8CC((u8 *)obj, 0x78, 0x200, 0);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010D6EC);
#endif

void func_8010DA68(void *arg);

/* The record seen up to its halfword counter at 0x386 (PS1-layout: StgRec has only a pad byte there). A struct member access keeps the store order
 * of the original; a plain u16 cast at +0x386 hoists the store. */
typedef struct {
    u8 pad0[0x386];
    u16 f386;       /* 0x386 */
} StgRec386;
PS1_LAYOUT(StgRec386, 0x388);

/* Damage hit. fB2 counts down when nonzero. The damage is the low 24 bits of the word at +0x368; 0 returns. f09 == 6 or 8: sound 0xA3 at pos, return. lim = byte +9 of the record D_80098844[f02] translates to. f09 == 7: f6E -= damage, sound 0xA0, f15E = 0x7FFF; at f6E <= 0 an effect record from func_80031618 (when it gets one: kind 5, f2 0x80, f3 0, f38 = pos), func_80047148, f08 = 2, f09 = 0, state = 0; else f386 += damage, and with mask 0x20000000 in the word at +0x368 or f386 >= lim * 16: fAC = 5, func_8010DA68, f09 = 8, state = 0. Any other f09: fB2 += damage, and with that mask or fB2 >= lim * 16: fAC = 3, fB2 = 0, f386 = 0, the word at +0x378 = byte +0xB of that record | 0x01000000, func_8010DA68, f09 = 6, state = 0; else sound 0xA3 at pos. */
void func_8010D838(StgRec *r) {
    s32 dmg;
    u8 st;
    s32 hit;
    u8 lim;
    s16 t;
    StgFx *fx;

    if (r->fB2 != 0) {
        r->fB2 = r->fB2 - 1;
    }
    dmg = *(u32 *)((u8 *)r + 0x368) & 16777215; /* PS1-layout: the word over f368 and f36A */
    if (dmg == 0) {
        return;
    }
    st = r->f09;
    hit = st == 6; /* the flag form, not st == 6 || st == 8: that one compiles to two branches */
    if (st == 8) {
        hit = 1;
    }
    if (hit) {
        func_8001A050(0xA3, &r->pos);
        return;
    }
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9];
    if (st == 7) {
        r->f6E = (u16)r->f6E - dmg;
        func_8001A050(0xA0, &r->pos);
        r->f15E = 0x7FFF;
        if (r->f6E <= 0) {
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
        t = ((StgRec386 *)r)->f386 + dmg; /* PS1-layout */
        ((StgRec386 *)r)->f386 = t; /* PS1-layout */
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 5;
            func_8010DA68(r);
            r->f09 = 8;
            r->state = 0;
            return;
        }
    } else {
        t = (u16)r->fB2 + dmg;
        r->fB2 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 3;
            r->fB2 = 0;
            ((StgRec386 *)r)->f386 = 0; /* PS1-layout */
            *(u32 *)((u8 *)r + 0x378) = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000; /* PS1-layout: the word over f378 and f37A */
            func_8010DA68(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        func_8001A050(0xA3, &r->pos);
    }
}

void func_8010E360(StgRec *arg0);
/* Sound 0x197 at pos; temp = func_80031F84 (pos, +0x370, f56, 0); f56 = temp, or (temp + 0x800) & 0xFFF when temp has bits in its upper halfword; f44 = 0x80, f46 = -0x280, f4E = 0x40, func_8010E360. */
void func_8010DA68(void *arg) {
    StgRec *arg0 = (StgRec *)arg;
    StgPos *temp_s0;
    s32 temp_v0;

    temp_s0 = &arg0->pos;
    func_8001A050(0x197, temp_s0);
    temp_v0 = func_80031F84(temp_s0, (u8 *)arg0 + 0x370 /* PS1-layout */, arg0->f56, 0);
    if (temp_v0 & 0xFFFF0000) {
        arg0->f56 = (s16) ((temp_v0 + 0x800) & 0xFFF);
    } else {
        arg0->f56 = (s16) temp_v0;
    }
    arg0->f44 = 0x80;
    arg0->f46 = -0x280;
    arg0->f4E = 0x40;
    func_8010E360(arg0);
}

/* The word at f368 = 0; the position at +0x360 = pos; f362 -= 0x50; func_800341BC (+0x360, 0x50, 0, 0x8000, f01, +0x368, the word at f378 | 0x04080000, 0x800000, 0). */
void func_8010DAFC(StgRec *r) {
    *(u32 *)&r->f368 = 0;
    *(StgPos *)((u8 *)r + 0x360) /* PS1-layout */ = ((StgMove *)r)->pos;
    r->f362 = r->f362 - 0x50;
    func_800341BC((u8 *)r + 0x360 /* PS1-layout */, 0x50, 0, 0x8000, r->f01, (u8 *)r + 0x368 /* PS1-layout */, *(u32 *)&r->f378 | 0x04080000, 0x800000, 0);
}

/* Ground check: builds a flag word at +0x35C (bit 0 when func_8004B414 returns a bit in 0xF00). If f74 is 0, compares the
 * ground height from func_80048E6C with the halfword at +0x2E: equal snaps pos.y and fix.y to it; unequal with pad75[0] == 0
 * restores pos/fix from pos2/fix2 and sets bit 2. In the f74 == 0 case it also sets bit 1 of the flag word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010DB84(StgRec *r) {
    u8 *s1;
    s32 v;

    *(u32 *)((u8 *)r + 0x35C) = 0; /* PS1-layout */
    s1 = (u8 *)r + 0x348; /* PS1-layout */
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x35C) |= 1; /* PS1-layout */
    }
    if ((s8)r->f74 == 0) {
        v = func_80048E6C((u8 *)r);
        if (v != *(s16 *)((u8 *)r + 0x2E)) { /* PS1-layout */
            if ((s8)r->pad75[0] == 0) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2; /* PS1-layout */
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2; /* PS1-layout */
                *(u32 *)((u8 *)r + 0x35C) |= 4; /* PS1-layout */
            }
        } else {
            ((StgMove *)r)->pos.y = v; /* PS1-layout */
            ((StgMove *)r)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        }
        *(u32 *)(s1 + 0x14) |= 2; /* PS1-layout */
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010DB84);
#endif

/* When the word at +0x358 is nonzero: fAC = 1, f44 = 0x20, f46 = 0, f4E = 0, f09 = 3, state = 0. */
void func_8010DC7C(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x358) /* PS1-layout */ != 0) {
        arg0->fAC = 1;
        arg0->f44 = 0x20;
        arg0->f46 = 0;
        arg0->f4E = 0;
        arg0->f09 = 3;
        arg0->state = 0;
    }
}

void func_8010E3D0(StgRec *arg0);
/* f37C counts down; at 0 func_8010E3D0, otherwise func_8010DC7C. */
void func_8010DCB4(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f37C - 1;
    arg0->f37C = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        func_8010E3D0(arg0);
        return;
    }
    func_8010DC7C(arg0);
}

void func_8010E3FC(StgRec *);
void func_8010E3B8(StgRec *arg0);
/* When the word at +0x35C has mask 5: func_8010E3FC, return. Otherwise f37E counts down; at 0 func_8010E3B8, return; else func_8002FEA4 (record, f44, f46, f48) and func_8010DC7C. */
void func_8010DD00(StgRec *arg0) {
    u16 temp_v0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010E3FC(arg0);
        return;
    }
    temp_v0 = (u16) arg0->f37E - 1;
    arg0->f37E = temp_v0;
    if (temp_v0 == 0) {
        func_8010E3B8(arg0);
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
    func_8010DC7C(arg0);
}

/* goal = the halfword at +0x384. When f56 == goal: func_8010E3D0, return. Otherwise f56 moves by 0x10 toward goal (up when goal >= f56), masked 0xFFF, then func_8010DC7C. */
void func_8010DD90(StgRec *arg0) {
    /* kept s16: widening changes the code (the function shrinks by 4 bytes) */
    s16 cur;
    s32 goal;

    cur = arg0->f56;
    goal = *(s16 *)((u8 *)arg0 + 0x384); /* PS1-layout */
    if (cur == goal) {
        func_8010E3D0(arg0);
        return;
    }
    if (goal >= cur) {
        arg0->f56 = cur + 0x10;
    } else {
        arg0->f56 = cur - 0x10;
    }
    arg0->f56 = (u16)arg0->f56 & 0xFFF;
    func_8010DC7C(arg0);
}


/* When the word at +0x35C has mask 5: func_8010E3FC, return. Otherwise f56 += func_80031BEC (pos, the player's pos, f56, 0x40), masked 0xFFF; func_8002FEA4 (record, f44, f46, f48); when func_80031DCC (+0x1C, f56, 0x400, the player's fix, D_800B5206[0], 0x800) is nonzero and f80 (as unsigned) <= 0xF4240: f380 = 0x10, fAC = 2, f09 = 4, state = 0. */
void func_8010DDF4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010E3FC(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if ((func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)arg0->f80 <= 0xF4240U)) {
        arg0->f380 = 0x10;
        arg0->fAC = 2;
        arg0->f09 = 4;
        arg0->state = 0;
    }
}

extern u32 D_8011E0D8[];

/* Runs the state handler of a stage record: calls the function that the table D_8011E0D8 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010DED8(StgRec *obj) {
    PS1_FN(StgFn, D_8011E0D8[obj->state])(obj);
}


/* f56 += func_80031BEC (pos, D_800B51C4, f56, 0x40), masked 0xFFF; when the byte at +0xA4 is 0 or 4, sound 0x196 at pos. f380 counts down; at 0: f380 = 0x3C, f44 = 0x200, f46 = 0, f4E = 0, the byte at +0xA += 1, the word at +0x378 = byte +0xA of the record D_80098844[f02] translates to | 0x01000000. */
void func_8010DF14(StgRec *arg0) {
    s32 var_a1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF);
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    var_a1 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a1 = 1;
    }
    if (var_a1 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    temp_v0 = arg0->f380 - 1;
    arg0->f380 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        arg0->f380 = 0x3C;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v2 = *((u8 *)arg0 + 0xA); /* PS1-layout */
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
        *((u8 *)arg0 + 0xA) = (u8)(temp_v2 + 1); /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x378) = temp_v3 | 0x01000000; /* PS1-layout */
    }
}

#include "distbyte.h"

/* Sets a local flag when mask 0x01 of the word at +0x35C is set (plus func_800398F8(0x1E, 0x3E8,
 * 0x1388, record + 0x14) when mask 0x80 of f06 is set), when mask 0x04 of that word is set, or
 * when the halfword at +0x380, decremented every call, reaches 0. Calls func_8001A050(0x196, pos)
 * when the byte at +0xA4 is 0 or 4. With the flag: fAC = 0, +0x380 = 0x30, the word at +0x378 =
 * byte 0xB of entry f02 of the table at D_80098844 | 0x01000000, the byte at +0xA += 1. Without
 * it, func_8002FEA4(record, f44, f46, f48). */
void func_8010DFF4(StgRec *arg0) {
    s32 var_a0;
    s32 var_s1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;
    u8 *temp_s2;

    var_s1 = 0;
    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (*(u32 *)((u8 *)arg0 + 0x35C) & 1) { /* PS1-layout: a word over 0x35C and 0x35E */
        var_s1 = 1;
        if (arg0->f06 & 0x80) {
            func_800398F8(0x1E, 0x3E8, 0x1388, (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: position at +0x14 */
        }
    }
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    var_a0 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    if (*(u32 *)(temp_s2 + 0x14) & 4) { /* PS1-layout */
        var_s1 = 1;
    }
    temp_v0 = *(s16 *)(temp_s2 + 0x38) - 1;
    *(s16 *)(temp_s2 + 0x38) = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        var_s1 = 1;
    }
    if (var_s1 != 0) {
        arg0->fAC = 0;
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB];
        *(s16 *)(temp_s2 + 0x38) = 0x30;
        *(u32 *)(temp_s2 + 0x30) = temp_v3 | 0x01000000;
        temp_v2 = *((u8 *)arg0 + 0xA); /* PS1-layout */
        *((u8 *)arg0 + 0xA) = (u8)(temp_v2 + 1); /* PS1-layout */
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

void func_8010E430(StgRec *arg0);
/* f380 counts down; at 0 func_8010E430. */
void func_8010E12C(StgRec *arg0) {
    u16 temp;

    temp = arg0->f380 - 1;
    arg0->f380 = temp;
    if (!(temp & 0xFFFF)) {
        func_8010E430(arg0);
    }
}

/* When the word at +0x35C has mask 5, f44 = 0. f382 counts down; at 0 func_8010E3D0, return. Otherwise f56 += func_80031BEC (pos, the player's pos, f56, 0x80), masked 0xFFF, and func_8002FEA4 (record, f44, f46, f48). */
void func_8010E168(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 temp_v0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        arg0->f44 = 0;
    }
    temp_v0 = arg0->f382 - 1;
    arg0->f382 = temp_v0;
    if (temp_v0 == 0) {
        func_8010E3D0(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x80)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

void func_8010E248(StgRec *);
void func_8010E2C8(StgRec *arg0);

/* state == 0: func_8010E248; otherwise func_8010E2C8. */
void func_8010E208(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010E248(arg0);
    } else {
        func_8010E2C8(arg0);
    }
}

void func_8010E33C(StgRec *arg0);

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st09_func_8010E248.c). Every plain form is 124 B against 128 B and 7 differing lines (docs/hard-m7-stageasm13.md):
 * cc1 loads the state byte above the store of f4E, the target loads it after it.
 * After func_8010E33C, when the byte f74 is 0: the motion halfwords f44 = 0x40 and f46 = -0xE0 (f09 == 6) or -0xA0, f4E = 0x20, state += 1. Then func_8010E360. */
#ifdef NON_MATCHING
void func_8010E248(StgRec *arg0) {
    s16 y;

    func_8010E33C(arg0);
    if ((s8) arg0->f74 == 0) {
        if (arg0->f09 == 6) {
            arg0->f44 = 0x40;
            y = -0xE0;
        } else {
            arg0->f44 = 0x40;
            y = -0xA0;
        }
        arg0->f46 = y;
        arg0->f4E = 0x20;
        arg0->state += 1;
    }
    func_8010E360(arg0);
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010E248);
#endif

/* func_8010E33C; when the byte f74 is 0: f09 == 6 gives fAC = 4, f09 = 7, state = 0, otherwise func_8010E3FC; when f74 is nonzero, func_8010E360. */
void func_8010E2C8(StgRec *arg0) {
    func_8010E33C(arg0);
    if ((s8) arg0->f74 == 0) {
        if (arg0->f09 == 6) {
            arg0->fAC = 4;
            arg0->f09 = 7;
            arg0->state = 0;
            return;
        }
        func_8010E3FC(arg0);
        return;
    }
    func_8010E360(arg0);
}

/* When the word at +0x35C has mask 1: f44 = 0, f48 = 0. */
void func_8010E33C(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 1) {
        arg0->f44 = 0;
        arg0->f48 = 0;
    }
}

/* f74 = 1; func_8002FEA4 (record, f44, f46, f48); f46 += f4E. */
void func_8010E360(StgRec *arg0) {
    arg0->f74 = 1;
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

void func_8010E3B0(StgRec *arg0) {}

/* f37C = 0x100, fAC = 0, f09 = 0, state = 0. */
void func_8010E3B8(StgRec *arg0) {
    arg0->f37C = 0x100;
    arg0->fAC = 0;
    arg0->f09 = 0;
    arg0->state = 0;
}

/* fAC = 1, f44 = 0x18, f46 = 0, f4E = 0, f37E = 0x40, f09 = 1, state = 0. */
void func_8010E3D0(StgRec *arg0) {
    arg0->fAC = 1;
    arg0->f44 = 0x18;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f37E = 0x40;
    arg0->f09 = 1;
    arg0->state = 0;
}

/* fAC = 1 (when it is not 1 already), f09 = 2, state = 0; the halfword at +0x384 = (f56 + 0x800) & 0xFFF. */
void func_8010E3FC(StgRec *arg0) {
    if ((u8) arg0->fAC != 1) {
        arg0->fAC = 1;
    }
    arg0->f09 = 2;
    arg0->state = 0;
    *(s16 *)((u8 *)arg0 + 0x384) = (s16) (((u16) arg0->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

/* fAC = 2, f44 = -0x80, f382 = 0xC, f46 = 0, f4E = 0, f09 = 5, state = 0. */
void func_8010E430(StgRec *arg0) {
    arg0->fAC = 2;
    arg0->f44 = -0x80;
    arg0->f382 = 0xC;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 5;
    arg0->state = 0;
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010E460(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 D_8011E0F0[];

typedef struct { u32 w0, w4; } Stg09Obj; /* the 8 bytes func_800341BC reads and ORs at the object address it is handed */
PS1_LAYOUT(Stg09Obj, 8);

/* The effect group of the record from +0x348 as func_8010E480 sees it (PS1-layout, offsets from 0x348): the flags, a flag word (halfword) at +0x10 and a halfword
 * at +0x14 that the effects OR into their colour word, the 8-byte positions at +0x18 and the objects at +0x20 and +0x30 the effect func_800341BC is started on. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0xE];
    u16 f10;        /* 0x10 */
    u8 pad12[0x2];
    s16 f14;        /* 0x14 */
    u8 pad16[0x2];
    StgPos f18;     /* 0x18 */
    Stg09Obj f20;   /* 0x20 */
    u8 pad28[0x8];
    Stg09Obj f30;   /* 0x30 */
} Stg09Eff;
PS1_LAYOUT(Stg09Eff, 0x38);

/* Per-frame update. fAD = fAC; pos2, fix2 and rot2 = pos, fix and rot; f15E = 0x4210; pad75[0] = f74; the halfword at +0x34A = rand (); runs the handler D_8011E0F0[f08]; fix.x, fix.y and fix.z = pos << 16. func_8003648C (+0x388, record) nonzero sets mask 0x20 in sub.flags, else clears it. fAD != fAC gives func_800322A8 (record, fAC, 0), else func_80032488. func_8004B414; h = func_80048E6C. When the byte f74 is 0: f03 = 0 if pos.y and h differ by more than 0x100, then pos.y = h when pos.y >= h, else pos.y += 0x28 (pos.y = h if that passes h). func_8002C8CC (record, 0x80, 0x200, 0). When the flags word at +0x348 has mask 1: the 8-byte vector at +0x180 is copied to +0x360 and func_800341BC (..., 0x6E, ...) is called; with mask 2 too, x and z of that vector are moved by rsin and rcos (f56 + 0x800) * 0x64 >> 12 and func_800341BC (..., 0x50, ...) is called. Last, the first words at +0x368 and +0x378 = 0. */
void func_8010E480(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    Stg09Eff *s;
    s32 h;
    s32 d;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->pad75[0] = arg0->f74;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011E0F0[arg0->f08])(arg0);
    s = (Stg09Eff *)((u8 *)arg0 + 0x348); /* PS1-layout */
    ((StgMove *)arg0)->fix.x = (u32)(s32)arg0->pos.x << 16;
    ((StgMove *)arg0)->fix.y = (u32)(s32)arg0->pos.y << 16;
    ((StgMove *)arg0)->fix.z = (u32)(s32)arg0->pos.z << 16;
    if (func_8003648C((u8 *)arg0 + 0x388 /* PS1-layout */, (u8 *)arg0) != 0) {
        arg0->sub.flags |= 0x20; /* one store per arm: the jump pass merges them, a shared temporary takes another register */
    } else {
        arg0->sub.flags &= 0xFFDF;
    }
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    func_8004B414((u8 *)arg0);
    h = func_80048E6C((u8 *)arg0);
    if ((s8)arg0->f74 == 0) {
        d = arg0->pos.y - (s16)h;
        if (d >= 0) {
            if (d < 0x101) {
                /* near enough: the empty arm and the goto keep the original's two tests apart (the plain form compiles differently) */
            } else {
                goto drop_target;
            }
        } else if ((s16)h - arg0->pos.y >= 0x101) {
drop_target:
            arg0->f03 = 0;
        }
        if ((arg0->pos.y >= (s16)h) || (arg0->pos.y = arg0->pos.y + 0x28, ((s16)h < arg0->pos.y) != 0)) {
            arg0->pos.y = h;
        }
    }
    func_8002C8CC((u8 *)arg0, 0x80, 0x200, 0);
    if (s->flags & 1) {
        s->f18 = *(StgPos *)&arg0->f180[0]; /* PS1-layout: the 8-byte vector at 0x180 */
        func_800341BC((u8 *)s + 0x18 /* PS1-layout */, 0x6E, 0, 0x8000, arg0->f01, (u8 *)s + 0x20 /* PS1-layout */, s->f10 | 0x04880000, 0x800000, 0);
        if (s->flags & 2) {
            s->f18.x = (u16)s->f18.x + ((rsin(arg0->f56 + 0x800) * 0x64) >> 12);
            s->f18.z = (u16)s->f18.z + ((rcos(arg0->f56 + 0x800) * 0x64) >> 12);
            func_800341BC((u8 *)s + 0x18 /* PS1-layout */, 0x50, 0, 0x8000, arg0->f01, (u8 *)s + 0x30 /* PS1-layout */, s->f14 | 0x04880000, 0x800000, 0);
        }
    }
    s->f20.w0 = 0;
    s->f30.w0 = 0;
}

extern u8 D_8011E0E4[];
/* Spawn set-up of a ground object: clears f54, f58, f64, f66 and f74/f75, sets bit 1 of f00 and the heading f56 from f0C, runs
 * func_8002F9C4, and sets the halfwords f158, +0x15A, f15C to 0x200 and f15E to 0x4210. From the per-kind record D_80098844[f02] it takes
 * the byte 8 << 4 (into f6E, fB0, fB2) and the bytes 11 and 12 (into f354.z and f35C). Sets pos.y to the ground height (func_80048E6C),
 * starts animation 5 (func_800322A8), sets the sub-record f4 = 180 and its flag bit 0, clears f350, f354.w and the words at +0x368, +0x36C,
 * +0x378 and +0x37C and saves pos at +0x398. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010E7BC(StgRec *rec) {
    s32 m;
    s32 h;
    s32 t;
    u8 *tab;

    rec->f54 = 0;
    rec->f58 = 0;
    rec->f64 = 0;
    rec->f66 = 0;
    rec->f74 = 0;
    *(u8 *)((u8 *)rec + 0x75) = 0; /* PS1-layout */
    rec->f00 |= 2;
    rec->f56 = ((u32)(s32)rec->f0C << 9) & 0xE00;
    func_8002F9C4((u8 *)rec, 0);
    *(u16 *)&rec->f158 = 0x200;
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    func_80036478((u8 *)rec + 0x388 /* PS1-layout */, 3, -0xC8);
    tab = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02]);
    m = tab[8] << 4;
    rec->f78 = (s32)PS1_A(D_8011E0E4);
    rec->f6E = m;
    rec->fB0 = m;
    rec->fB2 = m;
    h = func_80048E6C((u8 *)rec);
    rec->pos.y = h;
    rec->f20 = (u32)h << 0x10;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f15E = 0x4210;
    func_800322A8((u8 *)rec, 5, 0);
    rec->sub.f4 = 0xB4;
    rec->sub.f6 = 0;
    rec->sub.flags |= 1;
    rec->f354.z = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
    t = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC]; /* read before the zero stores, as the original schedules it */
    rec->f354.w = 0;
    rec->f35E = 0;
    *(u32 *)((u8 *)rec + 0x368) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x36C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x378) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x37C) = 0; /* PS1-layout */
    rec->f350 = 0;
    rec->f35C = t;
    *(StgPos *)((u8 *)rec + 0x398) = rec->pos; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010E7BC);
#endif

s32 func_800302E4(u8 *, u8 *);
s32 func_8010F8E8(StgRec *);
/* State step of a record: if f03 is nonzero and func_800302E4(&pos, +0x398) returns 0xB or more, sets f08 = 6 and f09 = 0. Otherwise calls
 * func_8010F8E8: a negative result sets f08 = 5 and f09 = 0, a positive one f08 = 2, f09 = 0 and fAC = 0, and both return. With a result of
 * 0 and bit 5 of the sub-record's flags set, it adds the step from func_80031BEC(pos, player's pos, f56, 0x34) to the heading f56 and, when
 * fA7 is negative, sets fAC = 0 and advances f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010E94C(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s8 res; /* matching: res stays a signed byte, the conversion of the call result (an uncast s32 result changes six listing lines and shrinks the function by 8 bytes) */
    s32 next;

    if (rec->f03 != 0 && func_800302E4((u8 *)&rec->pos, (u8 *)rec + 0x398 /* PS1-layout */) >= 0xB) {
        next = 6;
        goto set_state;
    }
    res = func_8010F8E8(rec);
    if (res != 0) {
        if (res < 0) {
            next = 5;
set_state:
            rec->f08 = next;
            rec->f09 = 0;
        } else {
            rec->f08 = 2;
            rec->f09 = 0;
            rec->fAC = 0;
        }
        return;
    }
    if (sub->flags & 0x20) {
        PL_WORK *pl = (PL_WORK *)D_800B51B0;

        rec->f56 = (rec->f56 + (s16)func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x34)) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->fAC = 0;
            rec->f08 += 1;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010E94C);
#endif

extern u32 D_8011E110[];

/* When the signed byte func_8010F8E8 returns is negative: f08 = 5, f09 = 0, return. Otherwise runs the handler D_8011E110[f09]; sub.f4 and f350 each count down when nonzero. */
void func_8010EA34(StgRec *arg0) {
    /* s16 kept: widening `temp_v0` to s32 gives 10 differing lines (148 -> 144 B) (formlint) */
    s16 temp_v0;
    /* s16 kept: widening `temp_v0_2` to s32 gives 10 differing lines (148 -> 144 B) (formlint) */
    s16 temp_v0_2;

    /* (s8) kept: without it 5 differing lines (148 -> 144 B) (formlint) */
    if ((s8) func_8010F8E8(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_8011E110[arg0->f09])(arg0);
    temp_v0 = arg0->sub.f4;
    if (temp_v0 != 0) {
        arg0->sub.f4 = temp_v0 - 1;
    }
    temp_v0_2 = arg0->f350;
    if (temp_v0_2 != 0) {
        arg0->f350 = temp_v0_2 - 1;
    }
}

/* When fA7 is negative: fAC = 1, f350 = 0, sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E, f09 += 1. */
void func_8010EAC8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        s32 n = arg0->f09; /* read first and stored last, to match the load/store order */
        arg0->fAC = 1;
        arg0->f350 = 0;
        n++;
        arg0->sub.f4 = (*(u16 *)((u8 *)arg0 + 0x34A) /* PS1-layout */ & 0x1F) + 0x1E;
        arg0->f09 = n;
    }
}

/* When fA7 is negative: calls func_80031BEC (pos, D_800B51C4, f56, 0x400), which does not change f56 here; a result of 0x69 or more in magnitude (as s16) sets fAC = 0x10. Then f09 += 1. */
void func_8010EB04(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->fA7 < 0) {
        temp_v0 = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x400);
        if (temp_v0 >= 0) {
            if (temp_v0 >= 0x69) {
                goto block_5;
            }
        } else if (-temp_v0 >= 0x69) {
block_5:
            arg0->fAC = 0x10;
        }
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

/* Turns toward D_800B51C4 with func_80031BEC (pos, D_800B51C4, f56, 0x34) and adds the result to f56 (& 0xFFF). When the byte at +0xA4 is 5 or 0x14: func_8001A050 (0x1B6, pos). When the result is under 0x34 in magnitude: fAC = 3, f09 += 1. */
void func_8010EB94(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v0_2;
    u8 temp_v1;

    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x34);
    arg0->f56 = (s16) (((u16) arg0->f56 + temp_v0) & 0xFFF);
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    if ((temp_v1 == 5) || (temp_v1 == 0x14)) {
        func_8001A050(0x1B6, &arg0->pos);
    }
    temp_v0_2 = (s16) temp_v0;
    if (temp_v0_2 >= 0) {
        if (temp_v0_2 < 0x34) {
            goto block_7;
        }
    } else if (-temp_v0_2 < 0x34) {
block_7:
        arg0->fAC = 3;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

/* When fA7 is negative and f350 is 0: func_80031518 returns a record; when it is not NULL its bytes 0, 2 and 3 = 1, 9 and 3, its pos = the vector at +0x188 of this record, its fix = pos << 16, func_8002FFC4 (its pos, its fix, f56 & 0xFFF, 0x800, 0x140, 0) and its halfword at +0x64 = f56. Either way then f350 = 0xF, fAC = 4, f09 += 1. */
void func_8010EC64(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *m;

    if ((arg0->fA7 < 0) && (arg0->f350 == 0)) {
        temp_v0 = func_80031518();
        if (temp_v0 != NULL) {
            m = (StgMove *)temp_v0;
            temp_v0[0] = 1;
            temp_v0[2] = 9;
            temp_v0[3] = 3;
            m->pos = *(StgPos *)((u8 *)arg0 + 0x188); /* PS1-layout */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
            func_8002FFC4((s16 *)&m->pos, (s32 *)&m->fix, arg0->f56 & 0xFFF, 0x800, 0x140, 0);
            *(u16 *)(temp_v0 + 0x64) = (u16)arg0->f56; /* PS1-layout */
        }
        arg0->f350 = 0xF;
        arg0->fAC = 4;
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

/* When fA7 is negative: fAC = 2, f09 += 1. */
void func_8010ED68(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = 2;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

/* When fA7 is negative: fAC = 1, f09 = 1; when sub.f4 is 0 as well: f08 = 3 when f03 is nonzero, else 6, and f09 = 0. */
void func_8010ED90(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = 1;
        arg0->f09 = 1;
        if (arg0->sub.f4 == 0) {
            if (arg0->f03 != 0) {
                arg0->f08 = 3;
            } else {
                arg0->f08 = 6;
            }
            arg0->f09 = 0;
        }
    }
}

s8 func_8010FA68(StgRec *);
extern u32 D_8011E128[];

/* func_8010FA68 negative: f08 = 4, f09 = 0, fAC = 9, sub.f4 = 0, mask 2 cleared in sub.flags, return. Result 0 and the signed byte func_8010F8E8 returns negative: f08 = 5, f09 = 0, return. Any other case runs the handler D_8011E128[f09]. */
void func_8010EDD4(StgRec *arg0) {
    s32 temp_v0;

    temp_v0 = func_8010FA68(arg0);
    if (temp_v0 != 0) {
        if (temp_v0 < 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
            arg0->fAC = 9;
            arg0->sub.f4 = 0;
            arg0->sub.flags &= 0xFFFD;
            return;
        }
    /* (s8) kept: without it 7 differing lines (168 -> 164 B) (formlint) */
    } else if ((s8) func_8010F8E8(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_8011E128[arg0->f09])(arg0);
}

/* fAC = 5, mask 2 set in sub.flags, sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E, f09 += 1. */
void func_8010EE7C(StgRec *arg0) {
    u8 n = arg0->f09;
    u16 flags;
    u16 h;

    arg0->fAC = 5;
    flags = arg0->sub.flags;
    h = *(u16 *)((u8 *)arg0 + 0x34A); /* PS1-layout */
    n = (u8) (n + 1);
    arg0->sub.flags = (u16) (flags | 2);
    arg0->sub.f4 = (s16) ((h & 0x1F) + 0x1E);
    arg0->f09 = n;
}

/* When fA7 is negative: sub.f4 -= 1; when it reaches 0: fAC = 0, f09 += 1. */
void func_8010EEB0(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->fA7 < 0) {
        temp_v0 = arg0->sub.f4 - 1;
        arg0->sub.f4 = temp_v0;
        if (((u32)temp_v0 << 0x10) == 0) {
            arg0->fAC = 0;
            arg0->f09 = (u8) (arg0->f09 + 1);
        }
    }
}

/* When fA7 is negative: f08 = 1, f09 = 0, mask 2 cleared in sub.flags. */
void func_8010EEF4(StgRec *r) {
    if (r->fA7 < 0) {
        r->f08 = 1;
        r->f09 = 0;
        r->sub.flags &= 0xFFFD;
    }
}

/* Stepped forward drift: the scale follows the sub step count; the mode is chosen from the facing flag when the animation ends. */
void func_8010EF20(StgRec *r) {
    s16 sp; /* s16: as s32 22 lines differ */
    s16 n; /* s16: as s32 10 lines differ, 256 vs 248 B */

    if (!((s32)((u32)func_8010F8E8(r) << 0x18) < 0)) {
        n = r->sub.f4 + 1;
        sp = -(n < 0x1B) & 3;
        r->sub.f4 = n;
        if (n < 0x15) {
            sp = 6;
        }
        if (n < 0xF) {
            sp = 9;
        }
        if (n < 9) {
            sp = 7;
        }
        if (n < 4) {
            sp = 0;
        }
        r->pos.x = r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * sp) >> 0xC);
        r->pos.z = r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * sp) >> 0xC);
        if (r->fA7 < 0) {
            if (r->f03 == 0) {
                r->f08 = 2;
            } else {
                r->f08 = 6;
            }
            r->f09 = 0;
        }
    } else {
        r->f08 = 5;
        r->f09 = 0;
    }
}

extern u32 D_8011E134[];

/* Runs the state handler of a stage record: calls the function that the table D_8011E134 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010F020(StgRec *obj) {
    PS1_FN(StgFn, D_8011E134[obj->f09])(obj);
}

/* fAC = 0xD when sub.flags has mask 8, else 0xA; f74 = 1, sub.f4 = 0, sub.f6 = 0, f09 += 1. */
void func_8010F05C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;

    if (sub->flags & 8) {
        arg0->fAC = 0xD;
    } else {
        arg0->fAC = 0xA;
    }
    arg0->f74 = 1;
    sub->f4 = 0;
    sub->f6 = 0;
    arg0->f09++;
}

/* Stepped drift and rise: forward scale and height step follow the two sub counters; the mode comes from the flags. */
void func_8010F0A4(StgRec *r) {
    s16 sc; /* s16: as s32 26 lines differ */
    s32 dy;
    s16 a; /* s16: as s32 17 lines differ */
    s32 b;
    s32 lo;
    u16 n; /* u16: as u32 5 lines differ */

    a = r->sub.f4;
    dy = 0;
    sc = -(a < 9) & 0x18;
    if (a < 5) {
        sc = 0x38;
    }
    b = r->sub.f6; /* read once: rereading f6 at each use is 27 lines off, 280 vs 276 B */
    if (b < 9) {
        dy = 0x15;
    }
    if (b < 5) {
        dy = -0x15;
    }
    r->sub.f4 = a + 1;
    n = r->sub.f6 + 1;
    r->sub.f6 = n;
    r->pos.x = r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * sc) >> 0xC);
    lo = rcos(*(s32 *)&r->f354 + 0x800) * sc;
    r->pos.y = r->pos.y + dy;
    r->pos.z = r->pos.z + (lo >> 0xC);
    if (r->fA7 < 0) {
        if (!(r->sub.flags & 8)) {
            r->fAC = 0xB;
        } else {
            r->fAC = 0xE;
        }
        r->f74 = 0;
        r->f09++;
    }
}

/* Forward drift that spawns an effect or sets the mode when the animation ends. */
void func_8010F1B8(StgRec *r) {
    StgSub *sub;
    StgFx *fx;

    r->pos.x = (u16)r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    r->pos.z = (u16)r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    sub = &r->sub;
    if (r->fA7 < 0) {
        if (r->f6E == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = r->pos;
            }
            /* The two arms are identical on purpose: they reproduce the original's two return paths; one shared return changes the code. */
            if (sub) {
                r->f08 = 7;
                r->f09 = 0;
                return;
            } else {
                r->f08 = 7;
                r->f09 = 0;
                return;
            }
        }
        if (!(r->sub.flags & 8)) {
            r->fAC = 0xC;
        } else {
            r->fAC = 0xF;
        }
        sub->f4 = 0;
        r->f09++;
    }
}

/* Stg_push_step: per-frame step of a stage record (obj) that is pushed along its heading f354, a mode handler reached through the overlay's handler table.
 * The frame counter sub.f4 (step) gives the push distance: 0 below 5, 0x15 below 0xB, 0xA below 0xE, 0 from then on. The counter is incremented, and obj's position x and z
 * move by the push times the sine and cosine (4096 = 1.0) of the heading. When the animation ends (fA7 negative) the mode f08 becomes 2 if f03 is 0, else 6,
 * and f09 is cleared. What the mode values stand for is not known. */
void Stg_push_step(StgRec *obj) {
    s16 step;
    s16 push;

    step = obj->sub.f4;
    push = -(step < 0xE) & 0xA;
    if (step < 0xB) {
        push = 0x15;
    }
    if (step < 5) {
        push = 0;
    }
    obj->sub.f4 = step + 1;
    obj->pos.x = (u16)obj->pos.x + ((rsin(*(s32 *)&obj->f354) * push) >> 0xC);
    obj->pos.z = (u16)obj->pos.z + ((rcos(*(s32 *)&obj->f354) * push) >> 0xC);
    if (obj->fA7 < 0) {
        /* codegen: the mode is stored in each arm (step shared temporary takes another register) */
        if (obj->f03 == 0) {
            obj->f08 = 2;
        } else {
            obj->f08 = 6;
        }
        obj->f09 = 0;
    }
}

extern u32 D_8011E144[];

/* When f03 is nonzero: func_8001A050 (0xA3, pos) once for each of the words at +0x368 and +0x378 that has mask 0x38000000. When f03 is 0: func_8010FA68 negative gives f08 = 4, f09 = 0, fAC = 9, sub.f4 = 0, mask 2 cleared in sub.flags, return; result 0 and the signed byte func_8010F8E8 returns negative gives f08 = 5, f09 = 0, return. Any other case runs the handler D_8011E144[f09]. */
void func_8010F3A0(StgRec *arg0) {
    s32 res;

    if (arg0->f03 != 0) {
        if (*(u32 *)((u8 *)arg0 + 0x368) & 0x38000000) { /* PS1-layout: word over f368/f36A */
            func_8001A050(0xA3, &arg0->pos);
        }
        if (*(u32 *)((u8 *)arg0 + 0x378) & 0x38000000) { /* PS1-layout: word over f378/f37A */
            func_8001A050(0xA3, &arg0->pos);
        }
    } else {
        res = func_8010FA68(arg0);
        if (res != 0) {
            if (res < 0) {
                arg0->f08 = 4;
                arg0->f09 = 0;
                arg0->fAC = 9;
                arg0->sub.f4 = 0;
                arg0->sub.flags &= 0xFFFD;
                return;
            }
        } else {
            /* tests bit 7 of the result as a sign (sll 24, bgez); "& 0x80" compiles to andi/beqz instead */
            if ((s32)((u32)func_8010F8E8(arg0) << 24) < 0) {
                arg0->f08 = 5;
                arg0->f09 = 0;
                return;
            }
        }
    }
    PS1_FN(StgFn, D_8011E144[arg0->f09])(arg0);
}

/* When f03 is nonzero: f56 = (f56 + func_80031BEC (pos, the vector at +0x398, f56, 0x100)) & 0xFFF. Then fAC = 6, mask 2 set in sub.flags, f09 += 1. */
void func_8010F4A4(StgRec *arg0) {
    if (arg0->f03 != 0) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x398) /* PS1-layout */, arg0->f56, 0x100)) & 0xFFF;
    }
    arg0->fAC = 6;
    arg0->sub.flags |= 2;
    arg0->f09++;
}

/* The record's tail from the counters at 0x348 to the target position at 0x398/0x39C (PS1-layout: StgRec has only pad bytes there). */
typedef struct {
    StgSub counters;
    u8 pad8[0x48];
    s16 x;          /* 0x50 */
    s16 pad52;
    s16 z;          /* 0x54 */
} SeekTail;
PS1_LAYOUT(SeekTail, 0x56);

/* When f03 is nonzero: the same turn toward the vector at +0x398 as func_8010F4A4. When fA7 is negative: with f03 nonzero, vx = |pos.x - x at +0x348| / d and vz = |pos.z - z at +0x348| / d, d being |rsin (f56 + 0x800) * 6 >> 12| for vx and |rcos (...) * 6 >> 12| for vz (a zero d leaves the value 0); the larger of the two goes to the f4 field of the block at +0x348. With f03 0: sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E. Then fAC = 8, f09 += 1. */
void func_8010F51C(StgRec *arg0) {
    SeekTail *sub;
    s16 vx;
    s16 vz;
    s32 dx;
    s32 dz;
    s16 d;
    s16 a;
    s16 b;

    sub = (SeekTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (arg0->f03 != 0) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x398) /* PS1-layout */, arg0->f56, 0x100)) & 0xFFF;
    }
    if (arg0->fA7 < 0) {
        vz = 0;
        if (arg0->f03 != 0) {
            vx = 0;
            /* The rsin call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rsin(arg0->f56 + 0x800) * 6) < 0) {
                d = -((rsin(arg0->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rsin(arg0->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = arg0->pos.x;
                b = sub->x;
                dx = a - b;
                if (dx < 0) {
                    dx = b - a;
                }
                vx = dx / d;
            }
            /* The rcos call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rcos(arg0->f56 + 0x800) * 6) < 0) {
                d = -((rcos(arg0->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rcos(arg0->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = arg0->pos.z;
                b = sub->z;
                dz = a - b;
                if (dz < 0) {
                    dz = b - a;
                }
                vz = dz / d;
            }
            if (vx < vz) {
                sub->counters.f4 = vz;
            } else {
                sub->counters.f4 = vx;
            }
        } else {
            arg0->sub.f4 = (*(u16 *)((u8 *)arg0 + 0x34A) & 0x1F) + 0x1E; /* PS1-layout */
        }
        arg0->fAC = 8;
        arg0->f09 = arg0->f09 + 1;
    }
}

/* When f03 is 0 or sub.f4 is nonzero: pos.x += rsin (f56 + 0x800) * 6 >> 12, pos.z += rcos (f56 + 0x800) * 6 >> 12, and sub.f4 counts down when nonzero. When the byte fA4 is 5 or 0x14: func_8001A050 (0x1B6, pos). When fA7 is negative and sub.f4 is 0: fAC = 7, f09 += 1. */
void func_8010F780(StgRec *r) {
    StgSub *sub;
    s16 t;
    u8 k;

    /* The two arms are identical on purpose: the branch keeps the later sub->f4 reload from being folded into r->sub.f4. */
    if (r->pos.z) {
        sub = &r->sub;
    } else {
        sub = &r->sub;
    }
    if (r->f03 == 0 || (s16)r->sub.f4 != 0) {
        r->pos.x = (u16)r->pos.x + ((rsin(r->f56 + 0x800) * 6) >> 0xC);
        r->pos.z = (u16)r->pos.z + ((rcos(r->f56 + 0x800) * 6) >> 0xC);
        t = sub->f4;
        if (t != 0) {
            sub->f4 = t - 1;
        }
    }
    k = r->fA4;
    if (k == 5 || k == 0x14) {
        func_8001A050(0x1B6, &r->pos);
    }
    if (r->fA7 < 0 && sub->f4 == 0) {
        r->fAC = 7;
        r->f09++;
    }
}

/* When fA7 is negative: f08 = 2, f09 = 0, mask 2 cleared in sub.flags. */
void func_8010F888(StgRec *r) {
    if (r->fA7 < 0) {
        r->f08 = 2;
        r->f09 = 0;
        r->sub.flags &= 0xFFFD;
    }
}

/* func_80047148 (record, record + 0x180), then func_80031824 (record). */
void func_8010F8B4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80047148(arg0, arg0 + 0x180);
    func_80031824(arg0);
}

/* The same function as st13's func_8011043C (identical asm: tools/families.py). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
s32 func_8010F8E8(StgRec *rec) {
    u8 *ext;
    u32 flags;
    u32 step;
    s32 hit;
    s32 lim; /* int, not u8: the compare below is signed (slt) */
    /* kept s8: widening replaces the return-path byte sign extension and shrinks the function by 4 bytes */
    s8 ret;

    ret = 0;
    ext = (u8 *)rec + 0x348 /* PS1-layout */; /* kept in a register from the start, the tail reads +0x354 through it */
    flags = *(u32 *)((u8 *)rec + 0x368) /* PS1-layout */;
    step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
    if (step != 0 && (flags & 0x38000000)) {
        u32 left;
        /* store order kept for the match: the halfword copy fB2 = f6E has to be loaded separately from the one the subtraction reads */
        rec->f354.w = (u16)rec->f354.w + step;
        rec->fB2 = rec->f6E;
        left = (u16)rec->f6E - step;
        rec->f6E = left;
        if ((s16)left < 0) {
            rec->f6E = 0;
        }
        hit = func_80031F84(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
        *(u32 *)&rec->f354 = hit;
        rec->f15E = 0x7FFF;
        /* assignment inside the short-circuit condition kept: a plain ret = 1 before the if changes the scheduling */
        if (lim < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
            ret = -1;
            rec->f354.w = 0;
            func_8001A050(0xA2, &rec->pos);
            if (*(u32 *)&rec->f354 & 0xFFFF0000) {
                rec->sub.flags |= 0x10;
            } else {
                rec->sub.flags |= 8;
            }
        } else {
            func_8001A050(0xA0, &rec->pos);
        }
        hit = *(u32 *)(ext + 0xC) /* PS1-layout */;
        if (hit & 0xFFFF0000) {
            *(u32 *)(ext + 0xC) = hit + 0x800; /* PS1-layout */
        }
        /* word-wide high-half clear kept: a halfword store sh replaces the lhu/nop/sw and shrinks the function by 8 bytes */
        *(u32 *)(ext + 0xC) = *(u16 *)(ext + 0xC); /* PS1-layout */
    }
    return ret;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_8010A13C", func_8010F8E8);
#endif

/* The same function as st13's func_801105BC (identical asm: tools/families.py). */
s8 func_8010FA68(StgRec *arg0) {
    u32 flags;
    u32 step;
    s32 hit;
    s32 ang;
    s32 lim;
    s8 ret; /* matching: ret stays a signed byte (widening it replaces the return-path sll/sra with a move and shrinks the function from 336 to 332 bytes, even with an explicit return cast) */

    ret = 0;
    flags = *(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */;
    step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
    if (step != 0 && (flags & 0x38000000)) {
        arg0->f35E = arg0->f35E + step;
        hit = func_80031F84(&arg0->pos, (u8 *)arg0 + 0x380 /* PS1-layout */, arg0->f56, 0);
        *(u32 *)&arg0->f354 = hit; /* matching: word stores over the two halfwords at f354, including the later angle-only word store (named halfword stores change eleven listing lines and grow the function from 336 to 356 bytes; replacing just the final clear/store changes five lines and grows it by 4 bytes) */
        if (hit & 0xFFFF0000) {
            *(u32 *)&arg0->f354 = hit + 0x800;
        }
        /* (u16) kept: without it 1 differing line (formlint) */
        ang = (u16)arg0->f354.x;
        *(u32 *)&arg0->f354 = ang;
        if (lim < arg0->f35E || (*(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */ & 0x20000000)) {
            ret = -1;
            arg0->f35E = 0;
        } else {
            ret = 1;
            arg0->pos.x = arg0->pos.x + ((rsin(ang + 0x800) * 0x19) >> 12);
            arg0->pos.z = arg0->pos.z + ((rcos(*(u32 *)&arg0->f354 + 0x800) * 0x19) >> 12);
        }
        func_8001A050(0xA3, &arg0->pos);
    }
    return ret;
}

void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
extern u32 D_8011E154[];

/* The sub-record at 0x4E0 and the two words after it, as func_8010FBB8 keeps its address in a register (PS1-layout: the StgTabRec members, then the flags/link word
 * at 0x14 (0x4F4) and the word func_800341BC reads and writes after it). */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 posblk[8];   /* 0x0C, the position pair (StgTabRec f0C and f10) */
    u32 f14;        /* 0x14 */
    u32 f18;        /* 0x18 */
} StgTabLink;
PS1_LAYOUT(StgTabLink, 0x1C);

/* Per-frame update. fAD = fAC; pos2, fix2 and rot2 = pos, fix and rot; the halfword at +0x15E = 0x4210; the halfword at +0x4E2 = rand (); runs the handler D_8011E154[f08]. With mask 0x10 in the flags at +0x4E0: func_800322A8 (record, fAC, 0) when fAD != fAC, else func_80032488; without it: func_80033A28 and func_8003346C. With mask 2 in f00: func_8002C8CC (record, 0x100, 0x200, 0). With mask 1 in f00 and mask 8 in the flags at +0x4E0: the 8 bytes at +0x180 are copied to +0x4EC and func_800341BC (+0x4EC, 0xD0, 0, 0x8000, f01, +0x4F4, the halfword at +0x4E8 | 0x04880008, 0x800000, 0) is called. Last, the word at +0x4F4 = 0. */
void func_8010FBB8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;
    StgTabLink *t;
    u8 temp_a1; /* u8: widened to s32/u32 the function differs (2 differing lines) */

    arg0->fAD = arg0->fAC;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    *(u16 *)((u8 *)arg0 + 0x15E) = 0x4210; /* PS1-layout: halfword over the upper half of f15C */
    t = (StgTabLink *)((u8 *)arg0 + 0x4E0); /* PS1-layout: the sub-record and the words after it (0x4EC position, 0x4F4 flags/link) */
    t->f02 = rand();
    PS1_FN(StgFn, D_8011E154[arg0->f08])(arg0);
    if (t->f00 & 0x10) {
        temp_a1 = arg0->fAC;
        if (arg0->fAD != temp_a1) {
            func_800322A8((u8 *)arg0, temp_a1, 0);
        } else {
            func_80032488(arg0);
        }
    } else {
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (t->f00 & 8)) {
        *(Bytes8 *)((u8 *)t + 0xC) = *(Bytes8 *)((u8 *)arg0 + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        func_800341BC((u8 *)t + 0xC, 0xD0, 0, 0x8000, arg0->f01, (u8 *)t + 0x14, (u16)t->f08 | 0x04880008, 0x800000, 0);
    }
    *(u32 *)((u8 *)t + 0x14) = 0; /* PS1-layout: word at 0x4F4 */
}

typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s32 f4;         /* 0x04 */
    s32 f8;         /* 0x08 */
    u8 padC[8];
    s32 f14;        /* 0x14 */
    s32 f18;        /* 0x18 */
    u8 pad1C[0x18];
    u32 link34;     /* 0x34, address of a child object (a StgRec) */
    u32 link38;     /* 0x38, address of a child object (a StgRec) */
} Stg4E0Grp;
PS1_LAYOUT(Stg4E0Grp, 0x3C);

extern u32 D_8009884C;
extern u8 D_8011E1A4[];
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* The same function as st00's func_801078B8 (identical asm: tools/families.py). */
void func_8010FD88(StgRec *obj) {
    Stg4E0Grp *grp = (Stg4E0Grp *)((u8 *)obj + 0x4E0); /* PS1-layout */
    u8 *c;
    s32 life;
    s32 height;

    c = func_80031518();
    grp->link34 = PS1_A(c);
    if (c != 0) {
        PS1_P(StgRec, grp->link34)->f00 = 0x25;
        PS1_P(StgRec, grp->link34)->f02 = 0xA;
        PS1_P(StgRec, grp->link34)->f03 = 0;
        PS1_P(StgRec, grp->link34)->f0C = obj->f01;
        PS1_P(StgRec, grp->link34)->f0D = 2;
        PS1_P(StgRec, grp->link34)->f0E = 0x40;
        PS1_P(StgRec, grp->link34)->f0F = 1;
    } else {
        func_8003187C((u8 *)obj);
    }
    c = func_80031518();
    grp->link38 = PS1_A(c);
    if (c != 0) {
        /* NEEDED: the child is reached through the group's link word (PS1_P(..., grp->link38)) at each store; a local holding the pointer is 34 lines off and 28 B shorter (656 -> 628 B). */
        PS1_P(StgRec, grp->link38)->f00 = 0x25;
        PS1_P(StgRec, grp->link38)->f02 = 0xA;
        PS1_P(StgRec, grp->link38)->f03 = 1;
        PS1_P(StgRec, grp->link38)->f0C = obj->f01;
        PS1_P(StgRec, grp->link38)->f0D = 4;
        if (obj->f03 != 0) {
            PS1_P(StgRec, grp->link38)->f0E = 1;
        } else {
            PS1_P(StgRec, grp->link38)->f0E = 0;
        }
    } else {
        func_8003187C((u8 *)obj);
        func_800318D8(PS1_P(u8, grp->link34));
    }
    obj->f54 = 0;
    obj->f58 = 0;
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    grp->flags = 0x1E;
    grp->f4 = 0;
    grp->f8 = 0;
    grp->f14 = 0;
    grp->f18 = 0;
    /* NEEDED: the table row is read again through obj->f02 / obj->f03 for the descriptor bytes +0xF and +8; caching obj->f02 in a local is 75 lines off (656 -> 648 B). */
    func_80036478((u8 *)grp + 0x24, PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f03 * 0x10 + 0xF], -0x60); /* PS1-layout */
    life = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f03 * 0x10 + 8] << 5;
    obj->f78 = PS1_A(D_8011E1A4);
    obj->f10 = 0;
    *(u16 *)((u8 *)obj + 0x6E) = life; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0xB0) = life; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0xB2) = life; /* PS1-layout */
    height = func_80048E6C((u8 *)obj);
    ((StgMove *)obj)->pos.y = height;
    ((StgMove *)obj)->fix.y = (u32)(s32)height << 16;
    if (obj->f03 != 0) {
        *(s8 *)((u8 *)obj + 0x107) = -1; /* PS1-layout */
        obj->f08 = 1;
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
        func_800322A8((u8 *)obj, 0, 0);
        Hud_row_take((u8 *)obj, 0, 0, 0x51, 0x203050);
    } else {
        obj->f08 = 4;
        obj->f09 = 0xE;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
        func_800322A8((u8 *)obj, 1, 0);
    }
    obj->f15E = 0x4210;
}

void func_8005D6E8(u8 *);
s32 func_80112918(StgRec *);

void func_8001DA8C(u32 n);
extern u32 D_8011E168[];
extern s8 Game_stage;

/* Per-frame update. func_8003648C (+0x504, record) nonzero sets mask 0x20 in the flags halfword of the block at +0x4E0, else clears it. Mask 2 there calls func_80112918 (record). Runs the handler D_8011E168[f09]. With mask 1 in the flags: when f6E <= 0: f09 = 0, and when Game_stage is 0 and the flags lack mask 0x40, that mask is set, func_8001DA8C (0x606) and func_8005D6E8 (record) are called; otherwise f09 becomes 1 (from 2), f0D (from 3), 3 with f0D = 1 (from 0 or 4), or else 1 when the flags have mask 0x20 and 0 when they do not. Then the halfword at +0xA (state and f0B) = 0 and mask 1 is cleared. Last, f0A of the block counts down when nonzero. */
void func_80110018(StgRec *arg0) {
    u16 *fl = (u16 *)arg0->f4E0;
    s32 fv;

    if (func_8003648C((u8 *)arg0 + 0x504, (u8 *)arg0) != 0) {
        fl[0] |= 0x20;
    } else {
        fl[0] &= 0xFFDF;
    }
    if (fl[0] & 2) {
        func_80112918(arg0);
    }
    PS1_FN(StgFn, D_8011E168[arg0->f09])(arg0);
    if (fl[0] & 1) {
        if (arg0->f6E <= 0) {
            arg0->f09 = 0;
            if (Game_stage == 0) {
                fv = fl[0];
                if (!(fv & 0x40)) {
                    fl[0] = fv | 0x40;
                    func_8001DA8C(0x606);
                    func_8005D6E8((u8 *)arg0);
                }
            }
        } else {
            s32 m = arg0->f09;
            switch (m) {
            case 2:
                arg0->f09 = 1;
                break;
            case 3:
                arg0->f09 = arg0->f0D;
                break;
            case 0:
            case 4:
                arg0->f09 = 3;
                arg0->f0D = 1;
                break;
            default:
                if (fl[0] & 0x20) {
                    arg0->f09 = 1;
                } else {
                    arg0->f09 = 0;
                }
                break;
            }
        }
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        fl[0] &= 0xFFFE;
    }
    if (((StgTabRec *)fl)->f0A != 0) {
        ((StgTabRec *)fl)->f0A = ((StgTabRec *)fl)->f0A - 1;
    }
}

/* The sub-record at 0x4E0 as func_801101D4 steps it (PS1-layout, 0x40 bytes): a flag halfword, two countdowns (0x0A and 0x3C), the position pair at 0x0C and
 * the block at 0x14 whose first word func_800341BC reads and clears. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x6];
    u16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 posblk[8];   /* 0x0C */
    u8 blk14[0x28]; /* 0x14, the word func_800341BC reads and clears and the 4 bytes after it (it touches 8) */
    s16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
} StgFlagTab;
PS1_LAYOUT(StgFlagTab, 0x40);

/* Per-frame update. func_8003648C (+0x504, record) nonzero sets mask 0x20 in the flags at +0x4E0, else clears it. Mask 2 there calls func_80112918 (record). Runs the handler D_8011E168[f09]. With mask 1 in the flags: f09 becomes f0D (from 3 or 10), 5 when f6E <= 0 else 8 (from 4), or 8; then the halfword at +0xA = 0 and mask 1 is cleared. f0A and f3C of the block count down when nonzero. With mask 2 in f00: func_8002C8CC (record, 0x100, 0x200, 0). With mask 1 in f00 and mask 8 in the flags: the 8 bytes at +0x180 are copied to the position block and func_800341BC (position block, 0xD0, 0, 0x8000, f01, the block at +0x14, f08 of the block | 0x04880000, 0x800000, 0) is called. Last, the word of the block at +0x14 = 0. */
void func_801101D4(StgRec *arg0) {
    StgFlagTab *t = (StgFlagTab *)((u8 *)arg0 + 0x4E0); /* PS1-layout: sub-record behind the record */

    if (func_8003648C((u8 *)arg0 + 0x504, (u8 *)arg0) != 0) { /* PS1-layout */
        t->f00 |= 0x20;
    } else {
        t->f00 &= 0xFFDF;
    }
    if (t->f00 & 2) {
        func_80112918(arg0);
    }
    PS1_FN(StgFn, D_8011E168[arg0->f09])(arg0); /* f09 is reread here, not cached in a local: a local changes 36 lines */
    if (t->f00 & 1) {
        switch (arg0->f09) {
        case 3:
        case 10:
            arg0->f09 = arg0->f0D;
            break;
        case 4:
            if (arg0->f6E <= 0) {
                arg0->f09 = 5;
            } else {
                arg0->f09 = 8;
            }
            break;
        default:
            arg0->f09 = 8;
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        t->f00 &= 0xFFFE;
    }
    if (t->f0A != 0) {
        t->f0A = t->f0A - 1;
    }
    if (t->f3C != 0) {
        t->f3C = t->f3C - 1;
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (t->f00 & 8)) {
        *(Bytes8 *)t->posblk = *(Bytes8 *)((u8 *)arg0 + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        func_800341BC(t->posblk, 0xD0, 0, 0x8000, arg0->f01, t->blk14, t->f08 | 0x04880000, 0x800000, 0);
    }
    *(u32 *)t->blk14 = 0;
}


/* func_8003187C (record), then func_800318D8 on the pointers stored at +0x514 and +0x518. */
void func_801103D0(StgRec *arg0) {
    func_8003187C((u8 *)arg0);
    func_800318D8(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x514))); /* PS1-layout */
    func_800318D8(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x518))); /* PS1-layout */
}

/* State 0: state = 1, fAC = 0, f08 of the block at +0x4E0 = 0, then state 1. State 1: sets mask 1 in the flags at +0x4E0 when they have mask 0x20 or when the word at +0x4F4 has a nonzero address part (PSX_TAG_ADDR_MASK). */
void func_80110410(StgRec *arg0) {
    StgTabLink *t = (StgTabLink *)((u8 *)arg0 + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        t->f08 = 0;
        /* fall through */
    case 1:
        if ((t->f00 & 0x20) || (t->f14 & PSX_TAG_ADDR_MASK) != 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

typedef struct {
    u8 pad0[4];
    s16 cnt;
    s16 f6;
    s16 f8;
    u8 padA[0xA];
    u32 f14;
    u8 pad18[0x24];
    s16 f3C;
} Stg4E0;
PS1_LAYOUT(Stg4E0, 0x40);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h */
STATIC_ASSERT(STG_OFF(Stg4E0, f3C) == 0x3C, stg4e0_off_f3c);
#endif
/* The same function as st00's func_80107FAC (identical asm: tools/families.py). */
void func_8011047C(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 hit;
    s32 y;
    s32 h;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        t->cnt = 0x50;
        t->f8 = 0;
        /* fall through */
    case 1:
        if ((u32)obj->f80 <= 0xC7FFF) {
            obj->fAC = obj->fAD;
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 6;
            } else {
                obj->f09 = 3;
                obj->f0D = 6;
            }
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            return;
        }
        t->cnt--;
        if (t->cnt < 0) {
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 2;
            } else {
                obj->f09 = 3;
                obj->f0D = 2;
            }
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            t->f6 = 0x3C;
        }
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x100, 0, 0);
        hit = func_8004B414((u8 *)obj);
        if ((obj->fA4 & 3) == 0) {
            func_8001A050(0xC8, &obj->pos);
        }
        h = func_80048E6C((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 1;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->fAC = obj->fAD;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 1;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->fAC = obj->fAD;
        }
        return;
    }
}

extern s16 D_8011E1B4[4];
extern s16 D_8011E1C0[4];
extern s16 D_8011E22C[4];
/* Per-frame step of a stage record (owner not seen on screen): state 1 tests the player against three
 * rects (D_8011E1B4, D_8011E22C, D_8011E1C0) and picks the next f09/f0D, calls func_80031DCC for the
 * player's angle, else steps the record (func_8002FEA4, func_80048E6C) and resets it outside its rect. */
void func_801106F0(StgRec *obj) {
    Stg4E0 *tail = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 ground_y;
    u32 dist_x;
    u32 dist_z;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        tail->f8 = 0;
        /* fall through */
    case 1:
        dist_x = player->pos.x - D_8011E1B4[0];
        dist_z = player->pos.z - D_8011E1B4[1];
        if (dist_x < (u32)D_8011E1B4[2] && dist_z < (u32)D_8011E1B4[3]) {
            obj->f09 = 0xA;
            obj->f0D = 9;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            return;
        }
        dist_x = D_800B51C4[0] - D_8011E22C[0];
        dist_z = D_800B51C8[0] - D_8011E22C[1];
        if ((u32)D_8011E22C[2] < dist_x || (u32)D_8011E22C[3] < dist_z) {
            obj->f09 = 0;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            /* NEEDED: fAD is read again below; caching it in a local gives 688 B, 21 lines off against 692 B, 0 off */
            obj->fAC = obj->fAD;
            return;
        }
        if ((u32)obj->f80 <= 0xC7FFF) {
            obj->fAC = obj->fAD;
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                obj->f09 = 0xD;
            } else {
                obj->f09 = 3;
                obj->f0D = 0xD;
            }
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            return;
        }
        if (tail->f3C == 0 && (u32)obj->f80 > 0x200000) {
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                obj->f09 = 0xC;
            } else {
                obj->f09 = 3;
                obj->f0D = 0xC;
            }
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            return;
        }
        func_8002FEA4((u8 *)obj, 0x100, 0, 0);
        func_8004B414((u8 *)obj);
        if ((obj->fA4 & 3) == 0) {
            func_8001A050(0xC8, &obj->pos);
        }
        ground_y = func_80048E6C((u8 *)obj);
        obj->pos.y = ground_y;
        ((StgMove *)obj)->fix.y = (u32)(s32)ground_y << 16;
        dist_x = obj->pos.x - D_8011E1C0[0];
        dist_z = obj->pos.z - D_8011E1C0[1];
        if ((u32)D_8011E1C0[2] < dist_x || (u32)D_8011E1C0[3] < dist_z) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            obj->f09 = 0xB;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
        }
        return;
    }
}

s32 func_80031E60(VECTOR *, s32, s32, VECTOR *, s32, s32);
extern s16 D_8011E24C[3];

/* The same function as st00's func_801084D4 (identical asm: tools/families.py). */
void func_801109A4(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgFx *fx;
    s32 hit;
    s32 y;
    s32 h;
    s32 i;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 2;
        t->f8 = 0;
        t->cnt = t->f6;
        /* fall through */
    case 1:
        t->cnt--;
        if (t->cnt < 0 || (t->f14 & 0x02000000) || (u32)obj->f80 <= 0x47FFF) {
            *(u16 *)t |= 1;
            return;
        }
        func_8002FEA4((u8 *)obj, 0x200, 0, 0);
        hit = func_8004B414((u8 *)obj);
        h = func_80048E6C((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 2;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->fAC = obj->fAD;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            t->f6 = t->cnt;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 2;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->fAC = obj->fAD;
            t->f6 = t->cnt;
            return;
        }
        if (func_80031E60((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400) != 0) {
            obj->f09 = 3;
            obj->f0D = 1;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->fAC = obj->fAD;
            t->f6 = t->cnt;
            return;
        }
        if (obj->fA6 == 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    func_8002FEA4((u8 *)obj, D_8011E24C[i], 0, 0);
                    fx->f38 = ((StgMove *)obj)->pos;
                    fx->f38.y = func_80048E6C((u8 *)obj);
                    ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
                    ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)obj)->pos);
            func_8001A050(0xC2, &((StgMove *)obj)->pos);
        }
        return;
    }
}

extern u8 D_8011E1C8[];
extern u8 D_8011E1F8[];
extern s16 D_8011E254[3];

/* The sub-record at 0x4E0 as func_80110CA0 steps it (PS1-layout, 0x44 bytes): a flag halfword, a frame countdown, a spare halfword, the index of the
 * current table entry and the address of the entry table (StgSeqEnt). */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x34];
    s16 f3E;        /* 0x3E */
    u32 f40;        /* 0x40, address of a StgSeqEnt table (PS1_P) */
} StgSeqTab;
PS1_LAYOUT(StgSeqTab, 0x44);

/* One 12-byte entry of that table: a heading step and the box (origin and extent) the record must stay in. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
} StgSeqEnt;
PS1_LAYOUT(StgSeqEnt, 0xC);

/* Block at +0x4E0. State 0: state = 1, fAC = 2, f04 = 0x20, f08 = 0, f3E = 0, mask 4 cleared in f00; f40 = D_8011E1C8 when f56 >= 0x801, else D_8011E1F8; then state 1. State 1: entry e = f40 + f3E * 0xC; when pos.x - e.f04 is below e.f08 and pos.z - e.f06 is below e.f0A (unsigned): f04 counts down; when it goes negative, f04 = 0x20 and f3E += 1, and with f3E >= 4: state = 2, fAC = 2, then state 2; when f04 does not go negative, fAC = 3, f56 = (f56 + e.f00) & 0xFFF, return. Otherwise (outside that box): fAC = 2, func_8002FEA4 (record, 0x200, 0, 0), func_8004B414, pos.y = func_80048E6C, f20 = pos.y << 16. Then, on every state 1 path that did not return, when fA6 has mask 1: three times func_80031618 gives a record (kind 5, f2 = 0x80, f3 = 0x42, f0D = 2; func_8002FEA4 (record, D_8011E254[i], 0, 0); f38 = pos, with y from func_80048E6C in state 1; pos and fix restored from pos2 and fix2), then func_800398F8 (0x1E, 0x7D0, 0x1388, pos) and func_8001A050 (0xC2, pos). State 2: the same move and fA6 effects, then f04 counts down and mask 5 is set in f00 once it is negative. */
void func_80110CA0(StgRec *arg0) {
    StgSeqTab *t;
    StgSeqEnt *e;
    StgFx *fx;
    s32 i;
    s16 y; /* narrow: the result is stored to pos.y and shifted from the same register */
    u32 dx; /* both differences are taken before the test: the second subtraction then fills the branch delay slot */
    u32 dz;

    t = (StgSeqTab *)((u8 *)arg0 + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        t->f04 = 0x20;
        t->f08 = 0;
        t->f3E = 0;
        t->f00 &= 0xFFFB;
        if (arg0->f56 >= 0x801) {
            t->f40 = PS1_A(D_8011E1C8);
        } else {
            t->f40 = PS1_A(D_8011E1F8);
        }
        /* fall through */
    case 1:
        e = PS1_P(StgSeqEnt, t->f3E * 0xC + t->f40); /* index scaled first, then the base, as the original adds them */
        dx = ((StgMove *)arg0)->pos.x - e->f04;
        dz = ((StgMove *)arg0)->pos.z - e->f06;
        if (dx < (u32)e->f08 && dz < (u32)e->f0A) {
            t->f04 = t->f04 - 1;
            if ((s16)t->f04 < 0) {
                t->f04 = 0x20;
                t->f3E = t->f3E + 1;
                if (t->f3E >= 4) {
                    arg0->state = 2;
                    arg0->fAC = 2;
                    t->f04 = 0x20;
                    goto step_fall;
                }
            } else {
                arg0->fAC = 3;
                arg0->f56 = (arg0->f56 + PS1_P(StgSeqEnt, t->f3E * 0xC + t->f40)->f00) & 0xFFF;
                return;
            }
        } else {
            arg0->fAC = 2;
            func_8002FEA4((u8 *)arg0, 0x200, 0, 0);
            func_8004B414((u8 *)arg0);
            y = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = y;
            arg0->f20 = (u32)y << 16;
        }
        if (arg0->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    func_8002FEA4((u8 *)arg0, D_8011E254[i], 0, 0);
                    fx->f38 = ((StgMove *)arg0)->pos;
                    fx->f38.y = func_80048E6C((u8 *)arg0);
                    ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                    ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)arg0)->pos);
            func_8001A050(0xC2, &((StgMove *)arg0)->pos);
        }
        break;
    case 2:
step_fall:
        func_8002FEA4((u8 *)arg0, 0x200, 0, 0);
        func_8004B414((u8 *)arg0);
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        arg0->f20 = (u32)y << 16;
        if (arg0->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    func_8002FEA4((u8 *)arg0, D_8011E254[i], 0, 0);
                    fx->f38 = ((StgMove *)arg0)->pos;
                    ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                    ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)arg0)->pos);
            func_8001A050(0xC2, &((StgMove *)arg0)->pos);
        }
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            t->f00 |= 5;
        }
        break;
    }
}

/* Turn state at the actor's +0x4E0. */
typedef struct {
    u16 flags, f02, countdown, f06, f08;
} StgPlayerTurnState;
PS1_LAYOUT(StgPlayerTurnState, 10);
/* Turns toward the player over twelve steps and sets the turn flag at expiry.
 * Reads the player and frame parity; updates heading and the turn subrecord,
 * and plays sound 0xC8 on alternating frames. The actor's game identity is unknown. */
void func_801110E8(StgRec *rec) {
    StgPlayerTurnState *turnState = (StgPlayerTurnState *)rec->f4E0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn; /* NEEDED: s32 is 8 lines off, 296 vs 304 bytes; asm sign-extends the quotient with sll/sra. */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 3;
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) / 12;
        turnState->countdown = 12;
        turnState->f08 = 0;
        rec->f66 = turn < 0 ? -turn : turn;
        /* fall through */
    case 1:
        turnState->countdown--;
        /* NEEDED signed countdown: removing the cast changes 2 lines. */
        if ((s16)turnState->countdown <= 0)
            turnState->flags |= 1;
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f66);
        rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xFFF;
        if (rec->fA4 & 1)
            func_8001A050(0xC8, &rec->pos);
        break;
    }
}

extern u16 D_8011E1CC[4];
extern u16 D_8011E1F0[4];

/* State 0: state = 1, fAC = 3. A goal point (y 0, x = [0] + [2] / 2, z = [1] + [3] / 2 of a halfword box) is taken from D_8011E1F0 when (f56 > 0x800 and func_80031DCC (+0x1C, f56, 0x400, player fix, player rot.y, 0x800) is 0) or (f56 <= 0x800 and it is nonzero), else from D_8011E1CC. f66 = func_80031BEC (pos, goal, f56, 0x800) / 12; the halfwords at +0x4E4 = 0xC and +0x4E8 = 0; then state 1. State 1: f56 = (f56 + f66) & 0xFFF; with mask 1 in fA4: func_8001A050 (0xC8, pos); the halfword at +0x4E4 counts down and, at 0 or below, f56 = 0xC00 (when f56 > 0x800) or 0x400, and mask 1 is set in the flags at +0x4E0. */
void func_80111218(StgRec *arg0) {
    u16 *fl = (u16 *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the switch, as the original does */
    SVECTOR goal;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 3;
        if (arg0->f56 > 0x800) {
            if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                goal.vy = 0;
                goal.vx = D_8011E1F0[0] + ((s16)D_8011E1F0[2] >> 1);
                goal.vz = D_8011E1F0[1] + ((s16)D_8011E1F0[3] >> 1);
            } else {
                goto near_box; /* both branches reach one shared copy of the near-box code */
            }
        } else if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
            goal.vy = 0;
            goal.vx = D_8011E1F0[0] + ((s16)D_8011E1F0[2] >> 1);
            goal.vz = D_8011E1F0[1] + ((s16)D_8011E1F0[3] >> 1);
        } else {
near_box:
            goal.vy = 0;
            goal.vx = D_8011E1CC[0] + ((s16)D_8011E1CC[2] >> 1);
            goal.vz = D_8011E1CC[1] + ((s16)D_8011E1CC[3] >> 1);
        }
        arg0->f66 = func_80031BEC((SVECTOR *)&arg0->pos, &goal, arg0->f56, 0x800) / 12;
        fl[2] = 0xC;
        fl[4] = 0;
        /* fallthrough */
    case 1:
        arg0->f56 = (arg0->f56 + arg0->f66) & 0xFFF;
        if (arg0->fA4 & 1) {
            func_8001A050(0xC8, &arg0->pos);
        }
        fl[2]--;
        if ((s16)fl[2] <= 0) {
            if (arg0->f56 > 0x800) {
                arg0->f56 = 0xC00;
            } else {
                arg0->f56 = 0x400;
            }
            fl[0] |= 1;
        }
        return;
    }
}

/* The same function as st00's func_80108F80 (identical asm: tools/families.py). */
void func_80111450(StgRec *arg0) {
    StgTabLink *t = (StgTabLink *)((u8 *)arg0 + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 3;
        t->f04 = 0x10;
        t->f08 = 0;
        /* fall through */
    case 1:
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
        if (arg0->fA4 & 1) {
            func_8001A050(0xC8, &arg0->pos);
        }
        /* t->f04 is reread for the test: cached in a local it gives 4 differing lines, 184 -> 180 B (formlint) */
        t->f04 = t->f04 - 1;
        if (t->f04 <= 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

/* State 0: state = 1, fAC = 4, f44 = 0, the halfwords at +0x4E4 = 0x1C and +0x4E8 = 0, mask 4 cleared in the flags at +0x4E0; then state 1. State 1: the halfword at +0x4E4 counts down and, at 0 or below, mask 5 is set in the flags; func_8002FEA4 (record, f44 << 3, 0, 0), func_8004B414, then pos.y = func_80048E6C (and fix.y = pos.y << 16). When pos.y differs from pos2.y by 0x21 or more (either direction), pos and fix are restored from pos2 and fix2. */
void func_80111508(StgRec *arg0) {
    u16 *fl = (u16 *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    s32 v;
    s32 d;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        arg0->f44 = 0;
        fl[2] = 0x1C;
        fl[4] = 0;
        fl[0] &= 0xFFFB;
        /* fallthrough */
    case 1:
        fl[2]--;
        if ((s16)fl[2] <= 0) {
            fl[0] |= 5;
        }
        func_8002FEA4((u8 *)arg0, (s32)((u32)(s32)arg0->f44 << 3), 0, 0);
        func_8004B414((u8 *)arg0);
        v = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = v; /* PS1-layout */
        ((StgMove *)arg0)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        d = ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y; /* PS1-layout */
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            /* the copy is written in both arms (a shared tail or a goto does not match) */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2; /* PS1-layout */
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2; /* PS1-layout */
            return;
        }
        if (((StgMove *)arg0)->pos2.y - ((StgMove *)arg0)->pos.y >= 0x21) { /* PS1-layout */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2; /* PS1-layout */
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2; /* PS1-layout */
        }
        return;
    }
}
