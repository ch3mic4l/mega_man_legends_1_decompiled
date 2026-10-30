#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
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
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032304(u8 *, s32, s32);
extern u16 D_8011AF58[104];

/* Copies pos, fix and rot to pos2, fix2 and rot2 and fAD = fAC, then switches on f08. Case 0: f03 = 1, f00 |= 2,
 * func_8002F9C4(rec, rec + 3), f158 = 0x02000200, the word at +0x15C = 0x200 and f15E = 0x4210, fAD = 0xFF, f78 = 0,
 * fAC = 0, f0C = 0, f0D = 1, f0E = 0x38, f0F = 0, f08 += 1, falls into case 1. Case 1: f58 = D_8011AF58[(s8)f0E] - 0x222,
 * f0E += 1; with (s8)f0F < 2, f0E reaching 0x44 resets it to 0 and adds 1 to f0F; otherwise f0E reaching 0x67 adds 1 to
 * f08. Case 2: fAC = 8, f0C = 0, f0D = 0, f08 += 1. Case 3: when fA4 == 8: f03 = 0, func_8002F9C4 and the f158/f15C/f15E
 * stores as in case 0, f78 = 0, fAC = 8, fAD = 0xFF, f0C = 8, f08 += 1. Case 4 does nothing. Then with mode = fAC: if
 * mode != fAD, f0D == 0 calls func_800322A8(rec, mode, f0C), else func_80032304(rec, mode, f0C) and func_800334C4(rec);
 * if mode == fAD, f0D == 0 calls func_80032488(rec), else func_80032538(rec) and func_800334C4(rec). */
void func_80102D3C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 mode;
    s8 step; /* a signed byte: the compares with 0x44 and 0x67 sign-extend it */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    switch (arg0->f08) {
    case 4:
        break;
    case 0:
        arg0->f03 = 1;
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
        arg0->f158 = 0x02000200;
        /* a word over f15C and f15E, then the halfword f15E over its upper half; kept as two stores for matching */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAD = 0xFF;
        arg0->f78 = 0;
        arg0->fAC = 0;
        arg0->f0C = 0;
        arg0->f0D = 1;
        arg0->f0E = 0x38;
        arg0->f0F = 0;
        arg0->f08++;
        /* fallthrough */
    case 1:
        /* f0E runs 0..0x67 (an index into the 104-entry table); the table lookup is written before the increment, which the asm reloads separately */
        arg0->f58 = D_8011AF58[(s8)arg0->f0E] - 0x222;
        step = arg0->f0E + 1;
        arg0->f0E = step;
        if ((s8)arg0->f0F < 2) {
            if (step == 0x44) {
                arg0->f0E = 0;
                arg0->f0F++;
            }
        } else if (step == 0x67) {
            arg0->f08++;
        }
        break;
    case 2:
        arg0->fAC = 8;
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->f08++;
        break;
    case 3:
        if (arg0->fA4 == 8) {
            arg0->f03 = 0;
            func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
            arg0->f158 = 0x02000200;
            /* same word-then-halfword pair as in case 0 */
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
            arg0->f15E = 0x4210;
            arg0->f78 = 0;
            arg0->fAC = 8;
            arg0->fAD = 0xFF;
            arg0->f0C = 8;
            arg0->f08++;
        }
        break;
    }
    mode = arg0->fAC;
    if (mode != arg0->fAD) {
        if (arg0->f0D == 0) {
            func_800322A8((u8 *)arg0, mode, arg0->f0C);
            return;
        }
        func_80032304((u8 *)arg0, mode, arg0->f0C);
        func_800334C4((u8 *)arg0);
        return;
    }
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}

extern u32 D_8011B028[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B028 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80102FD8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011B028[obj->f09])(obj);
}

/* f158 = 0x02000200, the word at f15C = 0x42100200, f00 |= 2, func_8002F9C4(rec, 0), func_800322A8(rec, 1, 0), f09 += 1. */
void func_80103014(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f00 = arg0->f00 | 2;
    func_8002F9C4((u8 *)arg0, 0);
    func_800322A8((u8 *)arg0, 1, 0);
    arg0->f09 = arg0->f09 + 1;
}

extern s32 D_800C4C58;

/* When D_800C4C58 is 0x14 or 0x50: func_800322A8(rec, 2, 0); when it is 0x64: func_800322A8(rec, 3, 0). Then, in every
 * case, func_80032488(rec). */
void func_80103084(StgRec *arg0) {
    switch (D_800C4C58) {
    case 0x14:
    case 0x50:
        func_800322A8((u8 *)arg0, 2, 0);
        break;
    case 0x64:
        func_800322A8((u8 *)arg0, 3, 0);
        break;
    }
    func_80032488(arg0);
}

extern u32 D_8011B030[];
extern u16 D_8011B060[36];

/* Copies pos, fix and rot to pos2, fix2 and rot2, fAD = fAC, f15E = 0x4210, f30E = rand(), then calls D_8011B030[f08](rec,
 * sub) with sub = rec + 0x308. When (u8)fAC == 0: with f44 == 0 and the halfword f314 == -1, f58 is moved 8 toward 0
 * (when nonzero) and, if it is then 0 (or was), the halfword sub+0xC is set to ((sub halfword +6 >> 4) & 3) when mask 0x01
 * of f0D is clear, else ((sub halfword +6 >> 6) & 3) + 0x12; with f314 other than -1, f58 = D_8011B060[f314 % 36] and f314
 * = (f314 + 1) & 0x7FFF. With f44 nonzero, f58 steps by -8 (f44 < 0, while f58 >= -0x5F) or +8 (f44 > 0, while
 * f58 < 0x60) and the halfword sub+0xC = -1. Then func_80032304(rec, fAC, 0) if fAD != fAC, else func_80032538(rec), and
 * func_800334C4(rec). When fAC is nonzero: func_800322A8(rec, fAC, 0) if fAD != fAC, else func_80032488(rec). At the end,
 * always, func_800341BC(rec + 0x180, 0xDC, 0, 0x8000, f01, sub + 0x28, (sub halfword +8) | 0x05880000, 0x800000,
 * ((sub halfword +4) * 8) & 0x80) and the word at sub + 0x28 = 0. */
void func_80103108(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 *sub;
    s32 flags;
    s16 idx;
    s32 v;
    s16 mode;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f30E = rand();
    sub = (s32 *)((u8 *)arg0 + 0x308); /* PS1-layout */
    PS1_FN(StgFn2, D_8011B030[arg0->f08])(arg0, sub);
    if ((u8)arg0->fAC == 0) {
        if (arg0->f44 == 0) {
            idx = *(u16 *)&arg0->f314;
            if (idx == -1) {
                v = arg0->f58;
                if (v != 0) {
                    /* the arithmetic re-reads f58 (v only picks the arm): with v in the arithmetic cc1 loads f58 twice and drops the reload after the store */
                    arg0->f58 = v > 0 ? arg0->f58 - 8 : arg0->f58 + 8;
                    if (arg0->f58 != 0) {
                        goto anim_done;
                    }
                }
                if (!(arg0->f0D & 1)) {
                    mode = (*(u16 *)((u8 *)sub + 0x6) >> 4) & 3; /* PS1-layout */
                } else {
                    mode = ((*(u16 *)((u8 *)sub + 0x6) >> 6) & 3) + 0x12; /* PS1-layout */
                }
                *(s16 *)((u8 *)sub + 0xC) = mode; /* PS1-layout */
            } else {
                arg0->f58 = D_8011B060[idx % 36];
                *(u16 *)&arg0->f314 = (*(u16 *)&arg0->f314 + 1) & 0x7FFF;
            }
        } else {
            /* f58 is read from memory each time, no local: a local copy costs an extra move in each arm */
            if (arg0->f44 < 0) {
                if (arg0->f58 >= -0x5F) {
                    arg0->f58 = arg0->f58 - 8;
                }
            } else {
                if (arg0->f58 < 0x60) {
                    arg0->f58 = arg0->f58 + 8;
                }
            }
            *(s16 *)((u8 *)sub + 0xC) = -1; /* PS1-layout */
        }
anim_done:
        if (arg0->fAD != (u8)arg0->fAC) {
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        } else {
            func_80032538(arg0);
        }
        func_800334C4((u8 *)arg0);
    } else if (arg0->fAD != (u8)arg0->fAC) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    /* flags loaded into a local first: inline, the load of the flags halfword comes after the other arguments */
    flags = *(u16 *)((u8 *)sub + 0x4); /* PS1-layout */
    func_800341BC((u8 *)arg0 + 0x180 /* PS1-layout */, 0xDC, 0, 0x8000, arg0->f01, (u8 *)sub + 0x28 /* PS1-layout */,
                  *(u16 *)((u8 *)sub + 0x8) | 0x05880000, 0x800000, (flags * 8) & 0x80); /* PS1-layout */
    sub[0xA] = 0;
}

void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 D_8011B054[];

/* The sub-record at 0x308 of the stage record (PS1-layout), as func_801033E4 clears it. */
typedef struct {
    u8 pad00[0x4];
    s16 f04;
    u8 pad06[0x2];
    s16 f08;
    s16 f0A;
    s16 f0C;
    s16 f0E;
    s16 f10;
    s16 f12;
    s16 f14;
    s16 f16;
    s16 f18;
    s16 f1A;
    s16 f1C;
    s16 f1E;
    s16 f20;
    s16 f22;
    s16 f24;
    u8 pad26[0x2];
    s32 f28;
    s32 f2C;
    u8 f30[0x4];
} Stg17Sub308;
PS1_LAYOUT(Stg17Sub308, 0x34);

/* Resets a freshly created st17 record and its Stg17Sub308 block: the block's counters go to 0 (f0C to -1), f08 takes
 * byte 0xA and the record's f6E/fB0/fB2 take byte 0xC << 4 from the D_80098844[rec->f02] entry; flag bit 2 is set and the
 * word fields get their start values. Runs when the record is set up (caller unknown). */
void func_801033E4(StgRec *rec, s32 *blk) {
    Stg17Sub308 *sub = (Stg17Sub308 *)blk;
    s32 scaled;

    sub->f04 = 0;
    sub->f0E = 0;
    sub->f10 = 0;
    sub->f0A = 0;
    sub->f0C = -1;
    sub->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
    sub->f18 = 0;
    sub->f16 = 0;
    sub->f14 = 0;
    sub->f12 = 0;
    sub->f1A = 0;
    sub->f1C = 0;
    sub->f1E = 0;
    sub->f24 = 0;
    sub->f22 = 0;
    sub->f20 = 0;
    sub->f28 = 0;
    sub->f2C = 0;
    func_80036478(sub->f30, 0, 0);
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    rec->fAD = 0xFF;
    *(u32 *)((u8 *)rec + 0x64) = 0; /* PS1-layout */
    rec->fAC = 0;
    rec->f48 = 0;
    rec->f46 = 0;
    rec->f44 = 0;
    scaled = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC] << 4;
    rec->f78 = PS1_A(D_8011B054);
    rec->f08 = 1;
    rec->f09 = 0;
    *((u8 *)rec + 0xA) = 0; /* PS1-layout */
    rec->f0B = 0;
    rec->f6E = scaled;
    rec->fB0 = scaled;
    rec->fB2 = scaled;
}

void func_8010483C(StgRec *, u8 *);
extern u32 D_8011B03C[];

/* With sub a record of halfword flags at +4: mask 0x02 of them calls func_8010483C(rec, sub). Switch on (u8)fAC. Case 0:
 * mask 0x20 sets fAC = 2, else mask 0x04 sets fAC = 1. Case 1: mask 0x10 clears mask 0x04 of the flags and sets fAC = 0;
 * else mask 0x20 sets fAC = 2; else when fA7 == -1: mask 0x04 gives fAC = 1 and fAD = 0xFF, otherwise fAC = 0. Case 2: when
 * fA7 == -1, fAC = 3. Then D_8011B03C[f09](rec, sub); when mask 0x01 of the flags is set: f09 0 sets f09 = 1, f09 1 sets
 * f08 = 2 and f09 = 0, and every case zeroes the halfword at +0xA; mask 0x01 is then cleared. */
void func_80103520(StgRec *arg0, s32 *arg1) {
    u32 flags;
    u32 flags0; /* a separate local for case 0: one shared local takes v1 instead of a0 in case 1 */

    if (*(u16 *)((u8 *)arg1 + 0x4) & 2) { /* PS1-layout */
        func_8010483C(arg0, (u8 *)arg1);
    }
    switch ((u8)arg0->fAC) {
    case 0:
        flags0 = *(u16 *)((u8 *)arg1 + 0x4); /* PS1-layout */
        if (flags0 & 0x20) {
            arg0->fAC = 2;
        } else if (flags0 & 4) {
            arg0->fAC = 1;
        }
        break;
    case 1:
        flags = *(u16 *)((u8 *)arg1 + 0x4); /* PS1-layout */
        if (flags & 0x10) {
            *(u16 *)((u8 *)arg1 + 0x4) = flags & 0xFFFB; /* PS1-layout */
            arg0->fAC = 0;
        } else if (flags & 0x20) {
            arg0->fAC = 2;
        } else if (arg0->fA7 == -1) {
            if (flags & 4) {
                arg0->fAC = 1;
                arg0->fAD = 0xFF;
            } else {
                arg0->fAC = 0;
            }
        }
        break;
    case 2:
        if (arg0->fA7 == -1) {
            arg0->fAC = 3;
        }
        break;
    }
    PS1_FN(StgFn2, D_8011B03C[arg0->f09])(arg0, arg1);
    if (*(u16 *)((u8 *)arg1 + 0x4) & 1) { /* PS1-layout */
        /* f09 is read again by the switch: a cached local changes 31 lines (formlint) */
        switch (arg0->f09) {
        case 0:
            arg0->f09 = 1;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B as one halfword */
            break;
        case 1:
            arg0->f08 = 2;
            arg0->f09 = 0;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B as one halfword */
            break;
        default:
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B as one halfword */
            break;
        }
        *(u16 *)((u8 *)arg1 + 0x4) = *(u16 *)((u8 *)arg1 + 0x4) & 0xFFFE; /* PS1-layout */
    }
}

void func_80031824(u8 *arg0);

/* Sets bit (1 << f0C) of f0C of the record whose address is the word *sub, then func_80031824(rec). */
void func_801036B4(StgRec *arg0, s32 *arg1) {
    StgRec *temp_a2;
    s32 temp_a1;

    temp_a2 = PS1_P(StgRec, (u32)*arg1);
    temp_a1 = arg0->f0C;
    temp_a2->f0C = (s8) (temp_a2->f0C | ((u32)1 << temp_a1));
    func_80031824((u8 *) arg0);
}

s32 func_8003648C(void *arg0, u8 *arg1);
void func_80104900(void *, void *);
extern u32 D_8011B044[];

/* func_8003648C(sub + 0x30, rec), then D_8011B044[state](rec, sub). When (u8)fAC == 1 mask 0x08 of the halfword flags at
 * sub+4 is cleared. When mask 0x08 is set: func_80104900(rec, sub) if the halfword at sub+0xA has mask 0x03 clear, then
 * that halfword is incremented; otherwise it is set to 0. */
void func_801036EC(StgRec *arg0, s32 *arg1) {
    func_8003648C((u8 *)arg1 + 0x30 /* PS1-layout */, (u8 *)arg0);
    PS1_FN(StgFn2, D_8011B044[arg0->state])(arg0, arg1);
    if ((u8)arg0->fAC == 1) {
        *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) & 0xFFF7); /* PS1-layout */
    }
    if (*(u16 *)((u8 *)arg1 + 0x4) & 8) { /* PS1-layout */
        if (!(*(u16 *)((u8 *)arg1 + 0xA) & 3)) { /* PS1-layout */
            func_80104900(arg0, arg1);
        }
        *(u16 *)((u8 *)arg1 + 0xA) = (u16)(*(u16 *)((u8 *)arg1 + 0xA) + 1); /* PS1-layout */
        return;
    }
    *(u16 *)((u8 *)arg1 + 0xA) = 0; /* PS1-layout */
}

void func_8002FEA4(u8 *, s32, s32, s32);
u8 *func_80031618(void);

/* Switch on state. Case 0: a record from func_80031618, if any, gets kind = 5, f2 = 0x80, f3 = 0x41, f38 = pos;
 * the halfword sub+0xE = 0; when pos.z < 0x400: f44 = -0x100 (pos.x < 0) or 0x100, f46 = 0, f48 = -0x80, state =
 * 1; otherwise sets mask 0x20 of the halfword at sub+4, f46 = 0x80, f48 = -0x200, f44 = 0, state = 2. Case 1:
 * func_8002FEA4(rec, f48, 0, f44); when |pos.x| >= 0x601 or pos.z >= 0x400: the same spawned record as in case 0,
 * then the mask 0x20 / f46 / f48 / f44 / state = 2 stores. Case 2: f46 += 4; f48 = -0x400 when the halfword
 * sub+0xE is 0x3C (tested before it is incremented); func_8002FEA4(rec, f48, f46, 0); when pos.y >= -0x7F sets
 * mask 0x01 of the halfword at sub+4. */
void func_801037B4(StgRec *arg0, s32 *arg1) {
    StgFx *fx;
    s32 dx; /* s32: an s16 local adds a sign extension and a larger frame */

    switch (arg0->state) {
    case 0:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f38 = arg0->pos;
        }
        *(s16 *)((u8 *)arg1 + 0xE) = 0; /* PS1-layout */
        if (arg0->pos.z < 0x400) {
            arg0->f46 = 0;
            /* the store is written in each arm: a shared local keeps the value in another register and delays the store */
            if (arg0->pos.x < 0) {
                arg0->f44 = -0x100;
            } else {
                arg0->f44 = 0x100;
            }
            arg0->f48 = -0x80;
            arg0->f46 = 0;
            arg0->state = 1;
            return;
        }
        *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) | 0x20); /* PS1-layout */
        arg0->f46 = 0x80;
        arg0->f48 = -0x200;
        arg0->f44 = 0;
        arg0->state = 2;
        return;
    case 1:
        func_8002FEA4((u8 *)arg0, arg0->f48, 0, arg0->f44);
        dx = arg0->pos.x;
        if (dx < 0) {
            dx = -dx;
        }
        if (dx >= 0x601 || arg0->pos.z >= 0x400) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = arg0->pos;
            }
            /* the same tail as the end of case 0, written again (the asm shares it by a jump; cc1 merges them) */
            *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) | 0x20); /* PS1-layout */
            arg0->f46 = 0x80;
            arg0->f48 = -0x200;
            arg0->f44 = 0;
            arg0->state = 2;
        }
        return;
    case 2:
        arg0->f46 = (s16)(arg0->f46 + 4);
        if (*(s16 *)((u8 *)arg1 + 0xE) == 0x3C) { /* PS1-layout */
            arg0->f48 = -0x400;
        }
        *(s16 *)((u8 *)arg1 + 0xE) = (s16)(*(u16 *)((u8 *)arg1 + 0xE) + 1); /* PS1-layout */
        func_8002FEA4((u8 *)arg0, arg0->f48, arg0->f46, 0);
        if (arg0->pos.y >= -0x7F) {
            *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) | 1); /* PS1-layout */
        }
        break;
    }
}
