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
#include "actorhelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "psyq/libgpu.h"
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

extern u32 D_80098844;

/* The group at 0x328 of the record as this file's boss-like actors see it (PS1-layout, offsets from 0x328): flags, a countdown at +4, the table row index at +6,
 * a halfword at +8, a flags word at +0x14, a halfword at +0x34, the turn step at +0x44 and the probe result at +0x48. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[2];
    s16 timer;      /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    u8 pad0A[0xA];
    u32 f14;        /* 0x14 */
    u8 pad18[0x1C];
    s16 f34;        /* 0x34 */
    u8 pad36[0xE];
    s16 f44;        /* 0x44 */
    u8 pad46[2];
    s32 f48;        /* 0x48 */
} Stg09Grp48;
PS1_LAYOUT(Stg09Grp48, 0x4C);

void func_8010525C(StgRec *arg0);

/* Per-frame state switch with fallthrough from state 0 through 5. Before it, f330 = 0 when mask
 * 0x02000000 of the word at +0x33C is set. State 0 sets state 1, fAC = 2, f64 = 0, the counter at
 * +0x32C = 5 and the halfword at +0x330 = byte 0xA of row (+0x32E)*16 of entry f02 of D_80098844.
 * State 1 decrements the counter and returns while it is >= 0, then sets state 2 and counter 5.
 * State 2 decrements it and returns while it is > 0, then sets state 3, calls func_8001A050(0xB4,
 * pos) and sets the counter to f0D (clearing mask 0x20 of the flags halfword at +0x328) when that
 * mask is set, else to 0x2D, and returns. State 3 goes to state 4 with f64 = 0x100 when the
 * counter is below 4. State 4 decrements the counter; while it stays >= 0 it either (mask
 * 0x02000000 of +0x33C) sets f09 = 6 and zeroes the halfword at +0xA, or turns f56 toward the
 * player by func_80031BEC(f64), moves with func_8002FEA4(0x300, 0, 0), stores the func_8004B414
 * result at +0x370, sets pos.y from func_80048E6C and, when it is more than 0x20 away from pos2.y,
 * sets f09 = 8, zeroes the halfword at +0xA, sets mask 0x40 of f03, restores pos and fix from pos2
 * and fix2 and sets the counter to -1 (also -1 when mask 0xF00 of the result is set). Once the
 * counter is below 0 it sets state 5, fAC += 1, counter 0xA, +0x330 = 0 and runs state 5, which
 * calls func_80031824 when mask 0x20 of f03 is set, decrements the counter and, below 0, sets the
 * halfword at +0x35C = 0x1E and mask 0x01 of the flags. */
void func_80103E80(StgRec *r) {
    Stg09Grp48 *g = (Stg09Grp48 *)((u8 *)r + 0x328); /* PS1-layout */
    PL_WORK *pl;
    s32 step;
    s16 y;
    s16 y2;
    s32 d;

    if (r->f33C & 0x02000000) {
        r->f330 = 0;
    }
    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 2;
        r->f64 = 0;
        g->timer = 5;
        g->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[g->f06 * 16 + 0xA]; /* PS1-layout: descriptor row (16 bytes), byte +0xA */
        /* fallthrough */
    case 1:
        g->timer--;
        if (g->timer >= 0) {
            return;
        }
        r->state = 2;
        g->timer = 5;
        /* fallthrough */
    case 2:
        g->timer--;
        if (g->timer > 0) {
            return;
        }
        r->state = 3;
        func_8001A050(0xB4, &r->pos);
        if (g->flags & 0x20) {
            g->timer = r->f0D;
            g->flags &= 0xFFDF;
            return;
        }
        g->timer = 0x2D;
        return;
    case 3:
        if (g->timer < 4) {
            r->state = 4;
            r->f64 = 0x100;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if (g->timer < 0) {
            r->state = 5;
            r->fAC++;
            g->timer = 0xA;
            g->f08 = 0;
        } else {
            if (g->f14 & 0x02000000) {
                r->f09 = 6;
                *(u16 *)((u8 *)r + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                return;
            }
            pl = (PL_WORK *)D_800B51B0;
            step = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
            g->f44 = step;
            r->f56 = (r->f56 + step) & 0xFFF;
            func_8002FEA4((u8 *)r, 0x300, 0, 0);
            g->f48 = func_8004B414((u8 *)r);
            r->pos.y = func_80048E6C((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                r->f09 = 8;
                *(u16 *)((u8 *)r + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                r->f03 |= 0x40;
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                g->timer = -1;
            }
            if (g->f48 & 0xF00) {
                g->timer = -1;
            }
            return;
        }
        /* fallthrough */
    case 5:
        if (r->f03 & 0x20) {
            func_80031824((u8 *)r);
        }
        g->timer--;
        if (g->timer < 0) {
            g->f34 = 0x1E;
            g->flags |= 1;
        }
        break;
    }
}

/* Per-frame state switch with fallthrough from state 0 through 4; the group is at +0x328. State 0
 * sets state 1, fAC = 0x15, counter (+0x32C) = 0xD, +0x330 = 0 and calls func_8001A050(0xB1, pos).
 * States 1, 3 and 4 decrement the counter and, while it stays >= 0, move with func_8002FEA4 (-0x70
 * in state 1, -counter*0x20 in state 3, 0xE0 in state 4), call func_8004B414, set pos.y from
 * func_80048E6C, f20 = pos.y << 16 and, when pos.y is more than 0x20 from pos2.y, restore pos and
 * fix from pos2 and fix2, then return. State 1 below 0 sets state 2 and the counter to 0 when the
 * halfword at +0x32E is nonzero, else 0x10, and falls into state 2. State 2 returns while the
 * counter (decremented) is above 0, then sets state 3, fAC += 1, counter 0xB and calls
 * func_8010525C. State 3 below 0 sets state 4 and counter 6. State 4 below 0 sets mask 0x01 of the
 * flags halfword and the halfword at +0x35C = byte 0xC of row (+0x32E)*16 of entry f02 of
 * D_80098844. */
void func_801041A4(StgRec *r) {
    Stg09Grp48 *g = (Stg09Grp48 *)((u8 *)r + 0x328); /* PS1-layout */
    u8 b;
    s16 y;
    s16 y2;
    s32 d;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 0x15;
        g->timer = 0xD;
        g->f08 = 0;
        func_8001A050(0xB1, &r->pos);
        /* fallthrough */
    case 1:
        g->timer--;
        if (g->timer < 0) {
            r->state = 2;
            if (g->f06 != 0) {
                g->timer = 0;
            } else {
                g->timer = 0x10;
            }
        } else {
            func_8002FEA4((u8 *)r, -0x70, 0, 0);
            func_8004B414((u8 *)r);
            r->pos.y = func_80048E6C((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if (g->timer > 0) {
            return;
        }
        r->state = 3;
        r->fAC++;
        g->timer = 0xB;
        func_8010525C(r);
        return;
    case 3:
        g->timer--;
        if (g->timer < 0) {
            r->state = 4;
            g->timer = 6;
        } else {
            func_8002FEA4((u8 *)r, -g->timer * 0x20, 0, 0);
            func_8004B414((u8 *)r);
            r->pos.y = func_80048E6C((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            }
            return;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if (g->timer < 0) {
            b = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[g->f06 * 16 + 0xC]; /* PS1-layout: descriptor row (16 bytes), byte +0xC */
            g->flags |= 1;
            g->f34 = b;
            return;
        }
        func_8002FEA4((u8 *)r, 0xE0, 0, 0);
        func_8004B414((u8 *)r);
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        y = r->pos.y;
        y2 = ((StgMove *)r)->pos2.y;
        d = y - y2;
        if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        return;
    }
}

/* A bouncing stage object (group at +0x328): phase 0 aims the speeds +0x44 / +0x48 along the turn +0x56 and
 * arms a 0x73-frame counter; phase 1 moves it under gravity once the counter is below 0x64 and bounces the
 * speeds off func_8004B414's wall hits (0x100/0x200 x, 0x400/0x800 z, sound 0xDE); when the counter runs
 * out, or on group flag bit 25, phase 2 waits two frames and retires it (flags 0x41). Same body as st00's func_8010324C
 * (tested by src/pc/functest/st00_func_8010324C.c). */
void func_80104430(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 hit;
    s32 hit_x;
    s32 hit_z;
    s32 count;
    s32 y_before;

    if (grp->f14 & 0x02000000) {
        grp->f08 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        rec->f44 = (u32)-rsin(rec->f56) >> 7;
        rec->f46 = 0x20;
        rec->f4E = 0x10;
        rec->f48 = (u32)-rcos(rec->f56) >> 7;
        grp->f04 = 0x73;
        grp->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[grp->f06 * 16 + 0xA];
        grp->f00 &= 0xFFF7;
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB5, &rec->pos);
        }
        grp->f04 -= 1;
        count = grp->f04;
        if (count < 0 || (grp->f14 & 0x02000000)) {
            grp->f08 = 0;
            rec->state = 2;
            grp->f04 = 2;
            goto phase2;
        }
        if (rec->f6E <= 0) {
            grp->f00 |= 1;
            break;
        }
        if (count < 0x64) {
            y_before = rec->pos.y;
            rec->f1C = (s32)((u32)rec->f1C + ((u32)rec->f44 << 16)); /* unsigned word arithmetic: the speeds are signed and the position may wrap */
            if (y_before != func_80048E6C((u8 *)rec)) {
                rec->f20 = rec->f20 + ((u32)rec->f46 << 16);
                rec->f46 = (u16)rec->f46 + rec->f4E;
            } else {
                rec->f46 = 0x20;
            }
            rec->f24 = rec->f24 + ((u32)rec->f48 << 16);
            func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* the callee reads fix[0..2] and writes pos[0..2] */
        }
        hit = func_8004B414((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            func_8001A050(0xDE, &rec->pos);
        }
        hit_x = grp->f48; /* one lw for the 0x100/0x200 tests, reread for 0x400/0x800 */
        if (hit_x & 0x100) {
            rec->f44 = -(rec->f44 < 0 ? -rec->f44 : rec->f44);
        } else if (hit_x & 0x200) {
            rec->f44 = rec->f44 < 0 ? -rec->f44 : rec->f44;
        }
        hit_z = grp->f48;
        if (hit_z & 0x400) {
            rec->f48 = -(rec->f48 < 0 ? -rec->f48 : rec->f48);
        } else if (hit_z & 0x800) {
            rec->f48 = rec->f48 < 0 ? -rec->f48 : rec->f48;
        }
        break;
    case 2:
    phase2:
        grp->f04 -= 1;
        if (grp->f04 < 0) {
            rec->f6E = 0;
            grp->f38 = 0;
            grp->f00 |= 0x41;
        }
        break;
    }
}

/* Per-frame state switch. State 0 sets state 1, fAC = 6, the halfword at +0x32C = 0xA, +0x330 = 0
 * and falls into state 1, which decrements the halfword at +0x32C and sets state 2 when it is
 * negative (as an s16), else f46 = 0xA minus the new value. State 2 calls func_8002FEA4(rec, 0,
 * f46 << 7, 0) and sets mask 0x01 of the halfword at +0x328 when func_8004B414 returns mask 0x1000
 * and the halfword at +0x32C is negative. */
void func_80104738(StgRec *r) {
    u8 *s = (u8 *)r + 0x328; /* PS1-layout */
    u16 temp;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 6;
        r->f32C = 0xA;
        r->f330 = 0;
        /* fallthrough */
    case 1:
        temp = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = temp; /* PS1-layout */
        if ((s16)temp < 0) {
            r->state = 2;
        } else {
            r->f46 = 0xA - temp;
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)r, 0, (u32)r->f46 << 7, 0);
        if ((func_8004B414((u8 *)r) & 0x1000) && (s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            *(u16 *)s |= 1; /* PS1-layout */
        }
        return;
    }
}

extern u8 D_8011DE80[];

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104A70 with the step table D_8011DE80): phase 0 sets the animation 7, +0x44 = -0x10,
 * the counter +0x32C from the table and clears group flag 8 (and 4 when +0x6E is not positive) and falls into phase 1, which goes to 2 when the counter is negative. Phase 2
 * counts the counter down and moves the record by the table byte +0xB+1 less the counter (func_8002FEA4), takes func_8004B414's result into +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter and group flag 8, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11,
 * counter 0x12). Phase 3 counts the counter down (flags 9 when it goes negative), else turns +0x56 by func_80031BEC's angle toward the player (kept in +0x36C). */
void func_80104838(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 v;
    s32 t;
    s32 r;
    s32 turn;
    u32 flags;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 7;
        rec->f44 = -0x10;
        flags = rec->f328; /* read once and masked twice (the two stores use the same loaded word) */
        rec->f32C = D_8011DE80[0]; /* stored before f330: the other order moves the f330 store above the loads (3 differing lines) */
        rec->f330 = 0;
        rec->f328 = flags & 0xFFF7;
        if (rec->f6E <= 0) {
            rec->f328 = flags & 0xFFF3;
        }
    case 1:
        if (s->f04 < 0) {
            rec->state = 2;
        }
    case 2:
        t = *(u16 *)&s->f04 - 1; /* a local: re-reading s->f04 below instead changes 21 lines and grows the function from 568 to 576 B (tools/formlint.py) */
        s->f04 = t;
        v = D_8011DE80[rec->f0B + 1] - t;
        rec->f46 = v * 8;
        func_8002FEA4((u8 *)rec, rec->f44 * 16, rec->f46 * 16, 0);
        r = func_8004B414((u8 *)rec);
        s->f48 = r;
        if (r == 0) {
            return;
        }
        if (r & 0xF00) {
            rec->f44 = 0;
        }
        if (s->f48 & 0x1000) {
            func_8001A050(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->f44 = -0x10;
                rec->fAC += 1;
                s->f04 = D_8011DE80[rec->f0B];
                s->f00 |= 8;
            } else if (rec->f6E <= 0) {
                s->f00 |= 1;
            } else {
                rec->state = 3;
                rec->fAC = 0x11;
                s->f04 = 0x12;
            }
        }
        break;
    case 3:
        rec->f32C -= 1;
        if ((s16)rec->f32C < 0) {
            rec->f328 |= 9;
            return;
        }
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, rec->f56, 0x80);
        rec->f36C = turn;
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        break;
    }
}

extern u8 D_8011DE98[];
extern u8 D_8011DE8C[];
s32 func_8004B414(u8 *);
/* Per-frame state switch. State 0 sets state 1, fAC = 0xC, +0x330 = 0, clears mask 0x08 of the
 * flags halfword at +0x328 and, with mask 0x40 of f03, sets f44 = 8, the table pointer at +0x364 =
 * D_8011DE98, the counter at +0x32C = its first byte, +0x32A = 7 and +0x330 = byte 0xB of row
 * (+0x32E)*16 of entry f02 of D_80098844; without it f44 = 0x10, pointer D_8011DE8C and counter
 * its first byte. It then clears mask 0x04 of the flags when the halfword at +0x6E is <= 0, and
 * falls through. State 1 sets state 2 when the counter is negative (s16). State 2 decrements the
 * counter, sets f46 = (table byte [f0B + 1] - counter) * 8, calls func_8002FEA4(f44 * 16, f46 *
 * 16, 0) and stores func_8004B414's result at +0x370; it stops there when that is 0, clears f44 on
 * mask 0xF00 and, on mask 0x1000, calls func_8001A050(0xDE, pos), f0B += 2 and then either (f0B <
 * 0xA) state 1, fAC += 1, f44 = 8 or 0x10 by mask 0x40 of f03, counter = table byte [f0B] and
 * flags |= 0x08, or (+0x6E <= 0) flags |= 0x01, or state 3, fAC = 0x11, counter 0x12. State 3
 * decrements the counter; below 0 sets mask 0x09 of the flags and returns, else stores
 * func_80031BEC(pos, D_800B51C4, f56, 0x80) at +0x36C and adds it to f56 (& 0xFFF). */
#ifdef NON_MATCHING
void func_80104A70(StgRec *rec) {
    /* PS1-layout: +0x328 */
    u8 *s = (u8 *)rec + 0x328;
    s32 v;
    s32 r;
    s32 t;
    u8 *tab;
    u8 b;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xC;
        *(s16 *)(s + 8) = 0;
        *(u16 *)s &= 0xFFF7;
        if (rec->f03 & 0x40) {
            rec->f44 = 8;
            tab = D_8011DE98;
            *(u32 *)(s + 0x3C) = PS1_A(tab);
            /* device: carry temp across a store, refused 2026-11-02 */
            b = *tab;
            *(s16 *)(s + 2) = 7;
            *(u16 *)(s + 4) = b;
            /* PS1-layout: s +0x8, s +0x6 */
            *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) * 16 + 0xB];
        } else {
            rec->f44 = 0x10;
            *(u32 *)(s + 0x3C) = PS1_A(D_8011DE8C);
            *(u16 *)(s + 4) = D_8011DE8C[0];
        }
        /* PS1-layout: +0x6E */
        if (*(s16 *)((u8 *)rec + 0x6E) <= 0) {
            *(u16 *)s &= 0xFFFB;
        }
    case 1:
        if (*(s16 *)(s + 4) < 0) {
            rec->state = 2;
        }
    case 2:
        t = *(u16 *)(s + 4) - 1;
        *(s16 *)(s + 4) = t;
        /* PS1-layout: s +0x3C */
        v = PS1_P(u8, *(u32 *)(s + 0x3C))[rec->f0B + 1] - t;
        rec->f46 = v * 8;
        func_8002FEA4((u8 *)rec, rec->f44 * 16, rec->f46 * 16, 0);
        r = func_8004B414((u8 *)rec);
        *(s32 *)(s + 0x48) = r;
        if (r == 0) {
            return;
        }
        if (r & 0xF00) {
            rec->f44 = 0;
        }
        if (*(s32 *)(s + 0x48) & 0x1000) {
            func_8001A050(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->fAC += 1;
                if (rec->f03 & 0x40) {
                    rec->f44 = 8;
                } else {
                    rec->f44 = 0x10;
                }
                /* PS1-layout: +0x6E */
                *(s16 *)(s + 4) = PS1_P(u8, *(u32 *)(s + 0x3C))[rec->f0B];
                *(u16 *)s |= 8;
            } else if (*(s16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
                *(u16 *)s |= 1;
            } else {
                rec->state = 3;
                rec->fAC = 0x11;
                *(s16 *)(s + 4) = 0x12;
            }
        }
        break;
    case 3:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 9;
            return;
        }
        /* PS1-layout: s +0x44 */
        *(s16 *)(s + 0x44) = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x80);
        rec->f56 = (rec->f56 + *(s16 *)(s + 0x44)) & 0xFFF;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104A70);
#endif

s32 func_80031198(SVECTOR *, SVECTOR *);
extern s16 D_800B5206[];
s32 func_8004B414(u8 *);
s32 func_80048E6C(u8 *);
/* Every call first sets the halfword at +0x36E = func_80031198(D_800B51C4, pos) minus the halfword
 * at D_800B5206. State 0 sets state 1, fAC = 1, +0x32C = 0x5A, +0x330 = 0 and falls into state 1.
 * State 1 returns with f09 = 3 and the state halfword zeroed when the word at +0x80 is above
 * 0x480000 and mask 0x10 of the flags halfword (+0x328) is set. Otherwise it turns f56 toward
 * D_800B51C4 by func_80031BEC(0x20) (step stored at +0x36C), calls func_8002FEA4(0x34, 0, 0),
 * stores func_8004B414's result at +0x370, calls func_8001A050(0xB0, pos) when fA6 == 1, sets
 * pos.y from func_80048E6C with fix.y = pos.y << 16, and, when pos.y is more than 0x20 from pos2.y
 * (restoring pos and fix from pos2 and fix2) or when mask 0xF00 of the result is set, sets f09 =
 * 1, zeroes the state halfword, f0E = 4 and returns. Next it sets f09 = 0xA, zeroes the state
 * halfword, clears mask 0x01 of the flags and returns when the halfword at +0x35E is 0 and +0x80
 * is <= 0x11FFF; or f09 = 4, zeroes the state halfword and returns when the halfword at +0x35C is
 * 0, +0x80 is <= 0x11FFFF, the step is under 0x10 in magnitude and ((+0x36E + 0x400) & 0xFFF) <
 * 0x800. If none returned and mask 0x10 of the flags is clear, it sets mask 0x01. */
void func_80104D3C(StgRec *r) {
    /* PS1-layout: +0x328 */
    u8 *s = (u8 *)r + 0x328;
    s16 step;
    s32 h;
    u16 f;

    /* PS1-layout: +0x36E */
    *(s16 *)((u8 *)r + 0x36E) = func_80031198((SVECTOR *)D_800B51C4, (SVECTOR *)&r->pos) - *(u16 *)D_800B5206;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 1;
        /* PS1-layout: +0x32C, +0x330, +0x80 */
        *(s16 *)((u8 *)r + 0x32C) = 0x5A;
        *(s16 *)((u8 *)r + 0x330) = 0; /* PS1-layout */
    case 1:
        if (*(u32 *)((u8 *)r + 0x80) > 0x480000 && (*(u16 *)s & 0x10)) { /* PS1-layout */
            r->f09 = 3;
            *(u16 *)&r->state = 0;
            return;
        }
        step = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        r->f56 = (r->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)r, 0x34, 0, 0);
        /* PS1-layout: s +0x48 */
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)r);
        if (r->fA6 == 1) {
            func_8001A050(0xB0, &r->pos);
        }
        h = func_80048E6C((u8 *)r);
        r->pos.y = h;
        ((StgMove *)r)->fix.y = (u32)h << 16;
        if (r->pos.y - ((StgMove *)r)->pos2.y >= 0 ? r->pos.y - ((StgMove *)r)->pos2.y >= 0x21 : ((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            goto restart;
        }
        if (*(s32 *)(s + 0x48) & 0xF00) {
restart:
            r->f09 = 1;
            *(u16 *)&r->state = 0;
            r->f0E = 4;
            return;
        }
        /* PS1-layout: +0x80 */
        if (*(s16 *)(s + 0x36) == 0 && *(u32 *)((u8 *)r + 0x80) <= 0x11FFF) {
            r->f09 = 0xA;
            *(u16 *)&r->state = 0;
            *(u16 *)s = *(u16 *)s & 0xFFFE;
            return;
        }
        /* PS1-layout: +0x80 */
        if (*(s16 *)(s + 0x34) == 0 && *(u32 *)((u8 *)r + 0x80) <= 0x11FFFF) {
            s16 t = *(s16 *)(s + 0x44);

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((*(s16 *)(s + 0x46) + 0x400) & 0xFFF) < 0x800) {
                    r->f09 = 4;
                    *(u16 *)&r->state = 0;
                    return;
                }
            }
        }
        f = *(u16 *)s;
        if (!(f & 0x10)) {
            *(u16 *)s = f | 1;
        }
        break;
    }
}

/* Per-frame state switch. State 0 sets state 1, fAC = 4, +0x32C = 0x2D and +0x330 = byte 0xA of
 * row (+0x32E)*16 of entry f02 of D_80098844, and falls into state 1. State 1 calls
 * func_8001A050(0xB5, pos) when fA6 == 1, decrements the halfword at +0x32C and, when it is <= 0
 * (s16), sets +0x35E = 0x2D and mask 0x01 of the flags halfword at +0x328 (no return). It then
 * turns f56 toward D_800B51C4 by func_80031BEC(0x20) (step stored at +0x36C), calls
 * func_8002FEA4(0x34, 0, 0), stores func_8004B414's result at +0x370, sets pos.y from
 * func_80048E6C with fix.y = pos.y << 16 and restores pos and fix from pos2 and fix2 when pos.y is
 * more than 0x20 from pos2.y. */
void func_80104FE0(StgRec *r) {
    /* PS1-layout: +0x328 */
    u8 *s = (u8 *)r + 0x328;
    s16 step;
    s32 h;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 4;
        /* PS1-layout: +0x32C, +0x330, +0x32E */
        *(s16 *)((u8 *)r + 0x32C) = 0x2D;
        *(s16 *)((u8 *)r + 0x330) = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[*(s16 *)((u8 *)r + 0x32E) * 16 + 0xA]; /* PS1-layout */
    case 1:
        if (r->fA6 == 1) {
            func_8001A050(0xB5, &r->pos);
        }
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) <= 0) {
            *(s16 *)(s + 0x36) = 0x2D;
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        r->f56 = (r->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)r, 0x34, 0, 0);
        /* PS1-layout: s +0x48 */
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)r);
        h = func_80048E6C((u8 *)r);
        r->pos.y = h;
        ((StgMove *)r)->fix.y = (u32)h << 16;
        if (r->pos.y - ((StgMove *)r)->pos2.y >= 0 ? r->pos.y - ((StgMove *)r)->pos2.y >= 0x21 : ((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        break;
    }
}

extern u8 D_8011DEA4[];

/*
 * Picks one of four outcomes from a weighted table and puts the object into phase 2 with a turn step.
 * obj: the stage object; the low nibble of its byte +0x32A is the roll. D_8011DEA4 holds four weights: the pick is the first
 * index whose running total is above the roll (4 when the roll is not below the total of all four).
 * Picks 0, 1 and 2 set the step at +0x66 to 0, 0x10 and -0x10 and leave +9 at 2; any other pick sets +9 back to 0.
 * Clears the halfword at +0xA. Always returns 1. Called by func_801037E4 when a phase is done and flag 0x10 is clear.
 * The object kind and the meaning of +0x32A are not read here, so the name stays.
 */
s32 func_80105190(StgRec *obj) {
    s16 total;
    s16 pick; /* asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */

    total = 0;
    for (pick = 0; pick < 4; pick++) {
        total += D_8011DEA4[pick];
        if ((obj->f32A & 0xF) < total) {
            break;
        }
    }
    obj->f09 = 2;
    ((StgStateHw *)obj)->state_f0B = 0; /* PS1-layout: state and f0B */
    switch (pick) {
    case 0:
        obj->f66 = 0;
        break;
    case 1:
        obj->f66 = 0x10;
        break;
    case 2:
        obj->f66 = -0x10;
        break;
    default:
        obj->f09 = 0;
        break;
    }
    return 1;
}

u8 *func_80031518(void);
/* Stores the address func_80031518() returns at +0x374. When it is not NULL: byte 0 of that object
 * = 1; with the halfword at +0x32E == 0, bytes 2 and 3 = 6 and 0, its word +0x20 = f20 +
 * 0xFFC40000, +0x9C = 0x20, +0xA0 = 0x10 and func_8001A050(0xB2, pos); otherwise bytes 2 and 3 = 9
 * and 3 and +0x20 = f20 + 0xFFB00000. Then copies the words at +0x1C and +0x24 and f56 (to the
 * halfword at +0x64) into it and calls func_80030150(+0x1C, +0x14) and func_8002FFC4(+0x14, +0x1C,
 * halfword +0x64, 0x6E0, 0, 0) on it. */
void func_8010525C(StgRec *r) {
    /* PS1-layout: +0x328 */
    u8 *s = (u8 *)r + 0x328;
    u8 *o = func_80031518();

    /* PS1-layout: +0x374 */
    *(u32 *)((u8 *)r + 0x374) = PS1_A(o);
    if (o != 0) {
        /* PS1-layout: +0x374, +0x32E */
        PS1_P(u8, *(u32 *)((u8 *)r + 0x374))[0] = 1;
        if (*(s16 *)((u8 *)r + 0x32E) == 0) { /* PS1-layout */
            /* PS1-layout: +0x374, +0x20 */
            PS1_P(u8, *(u32 *)((u8 *)r + 0x374))[2] = 6;
            PS1_P(u8, *(u32 *)((u8 *)r + 0x374))[3] = 0; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)r + 0x374)) + 0x20) = *(s32 *)((u8 *)r + 0x20) + 0xFFC40000; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)r + 0x374)) + 0x9C) = 0x20; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)r + 0x374)) + 0xA0) = 0x10; /* PS1-layout */
            func_8001A050(0xB2, &r->pos);
        } else {
            /* PS1-layout: +0x374, +0x20 */
            PS1_P(u8, *(u32 *)((u8 *)r + 0x374))[2] = 9;
            PS1_P(u8, *(u32 *)((u8 *)r + 0x374))[3] = 3; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)r + 0x374)) + 0x20) = *(s32 *)((u8 *)r + 0x20) + 0xFFB00000; /* PS1-layout */
        }
        /* PS1-layout: +0x1C, +0x24 */
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C) = *(s32 *)((u8 *)r + 0x1C);
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x24) = *(s32 *)((u8 *)r + 0x24); /* PS1-layout */
        *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64) = r->f56;
        func_80030150(((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)s)->f4C))->fix.values, ((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)s)->f4C))->pos.values); /* PS1-layout */
        func_8002FFC4((s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14), (s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64), 0x6E0, 0, 0);
    }
}

extern StgPos D_8011DEA8;
/* Always returns 1. Only when the low 24 bits a of the word at +0x33C are nonzero. With any of
 * mask 0x38000000 set there, +0xB2 = +0x6E (halfwords), +0x6E -= a and, when +0x6E is <= 0 (s16),
 * the flags halfword at +0x328 gets mask 0x02 cleared and 0x48 set and a becomes byte 9 of row
 * (+0x32E)*16 of entry f02 of D_80098844. With mask 0x08 of the flags, +0x332 += a (u16) and then
 * func_8001A050(0xA0, pos) is called alone when mask 0x20000000 of +0x33C is clear and +0x332 is
 * below that table byte (also setting f09 = 6, and zeroing the state halfword if f09 was not 6,
 * when +0x32E is 0), or when f09 == 5; otherwise func_8001A050(0xA2, pos), then takes the angle
 * func_80031198 gives from pos (from D_8011DEA8 when mask 0x01 of the halfword at +0x34A is clear)
 * to the point at +0x344, stores it at +0x36C, sets f09 = 7 or 8 and f56 = that angle (angle +
 * 0x800, & 0xFFF, in the other direction case), and zeroes the state halfword and +0x332. With
 * mask 0x08 clear, func_8001A050(0xA2, pos) is called when mask 0x20000000 is set or +0x332 >= the
 * table byte, except 0xA0 when f09 == 5, else 0xA0. Then f15E = 0x7FFF and mask 0x40 of f03 is
 * cleared. Without any of mask 0x38000000: func_8001A050(0xA3, pos). */
s32 func_80105394(StgRec *r) {
    /* PS1-layout: +0x328 */
    u8 *s = (u8 *)r + 0x328;
    u32 w = *(u32 *)(s + 0x14);
    s32 a = w & PSX_TAG_ADDR_MASK;
    u16 sum;
    s16 id;

    if (a != 0) {
        if (w & 0x38000000) {
            /* PS1-layout: +0xB2, +0x6E */
            *(u16 *)((u8 *)r + 0xB2) = *(u16 *)((u8 *)r + 0x6E);
            *(u16 *)((u8 *)r + 0x6E) -= a; /* PS1-layout */
            if ((s16)*(u16 *)((u8 *)r + 0x6E) <= 0) { /* PS1-layout */
                *(u16 *)s = (*(u16 *)s & 0xFFFD) | 0x48;
                /* PS1-layout: s +0x6 */
                a = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[*(s16 *)(s + 6) * 16 + 9];
            }
            if (*(u16 *)s & 8) {
                sum = *(u16 *)(s + 0xA) + a;
                *(u16 *)(s + 0xA) = sum;
                if (!(*(u32 *)(s + 0x14) & 0x20000000)
                    /* PS1-layout: s +0x6 */
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[*(s16 *)(s + 6) * 16 + 9]) {
                    if (*(s16 *)(s + 6) == 0) {
                        if (r->f09 != 6) {
                            *(u16 *)&r->state = 0;
                        }
                        r->f09 = 6;
                    }
                    goto call_a0;
                }
                if (r->f09 == 5) {
                    goto call_a0;
                }
                func_8001A050(0xA2, &r->pos);
                if (*(u16 *)(s + 0x22) & 1) {
                    /* PS1-layout: s +0x44, s +0x1C */
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&r->pos, (SVECTOR *)(s + 0x1C));
                    if ((((r->f56 - *(s16 *)(s + 0x44)) + 0x400) & 0xFFF) < 0x800) {
                        r->f09 = 7;
                        /* PS1-layout: s +0x44 */
                        r->f56 = *(u16 *)(s + 0x44);
                    } else {
                        r->f09 = 8;
                        /* PS1-layout: s +0x44 */
                        r->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                } else {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_8011DEA8, (SVECTOR *)(s + 0x1C));
                    /* PS1-layout: s +0x44 */
                    if ((((*(s16 *)(s + 0x44) - r->f56) + 0x400) & 0xFFF) < 0x800) {
                        r->f09 = 8;
                        /* PS1-layout: s +0x44 */
                        r->f56 = *(u16 *)(s + 0x44);
                    } else {
                        r->f09 = 7;
                        /* PS1-layout: s +0x44 */
                        r->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                }
                *(u16 *)&r->state = 0;
                *(u16 *)(s + 0xA) = 0;
            } else {
                if ((*(u32 *)(s + 0x14) & 0x20000000)
                    /* PS1-layout: s +0xA, s +0x6 */
                    || (id = 0xA0, !(*(s16 *)(s + 0xA) < PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[*(s16 *)(s + 6) * 16 + 9]))) {
                    id = 0xA2;
                    if (r->f09 == 5) {
call_a0:
                        id = 0xA0;
                    }
                }
                func_8001A050(id, &r->pos);
            }
            r->f15E = 0x7FFF;
            r->f03 &= 0xBF;
        } else {
            func_8001A050(0xA3, &r->pos);
        }
    }
    return 1;
}

extern u32 D_8011DEB0[];

/* The tail of the record from +0x348 as func_80105658 sees it (PS1-layout): StgTail348, the pad up to +0x44 and the height offset halfword at +0x44 (record +0x38C). */
typedef struct {
    StgTail348 base;
    u8 pad3C[0x8];
    u16 f44;
} Stg09Tail;
PS1_LAYOUT(Stg09Tail, 0x48);

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, sets the colour halfword f15E to 0x4210 and a random halfword at +0x34A, runs the
 * state handler D_8011DEB0[f08], restarts the animation when fAC changed or steps it. With tail flag 0x20 it rescales the
 * three matrices at +0x208, +0x228 and +0x248 by the vector at tail+0x34; with f00 bit 1 it draws func_8002C8CC (0x30, 0x200)
 * with y raised by the tail's f44; with f00 bit 0 and tail flag 4 it fires func_800341BC (0x30) from the tail position. The
 * tail word +0x14 is cleared every frame. */
void func_80105658(ObjHdr *obj) {
    Stg09Tail *tail;

    ((StgRec *)obj)->fAD = ((StgRec *)obj)->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->f15E = 0x4210;
    *(u16 *)((u8 *)obj + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011DEB0[((StgRec *)obj)->f08])((StgRec *)obj);
    tail = (Stg09Tail *)((u8 *)obj + 0x348); /* PS1-layout */
    if (((StgRec *)obj)->fAD != *(u8 *)&((StgRec *)obj)->fAC) {
        func_800322A8((u8 *)obj, *(u8 *)&((StgRec *)obj)->fAC, 0);
    } else {
        func_80032488((StgRec *)obj);
    }
    if (tail->base.flags & 0x20) {
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x208) /* PS1-layout */, (VECTOR *)((u8 *)tail + 0x34) /* PS1-layout */);
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x228) /* PS1-layout */, (VECTOR *)((u8 *)tail + 0x34) /* PS1-layout */);
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x248) /* PS1-layout */, (VECTOR *)((u8 *)tail + 0x34) /* PS1-layout */);
    }
    if (((StgRec *)obj)->f00 & 2) {
        ((StgRec *)obj)->pos.y += tail->f44;
        ((StgRec *)obj)->f20 = (u32)((StgRec *)obj)->pos.y << 16;
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
        ((StgRec *)obj)->pos.y -= tail->f44;
        ((StgRec *)obj)->f20 = (u32)((StgRec *)obj)->pos.y << 16;
    }
    if ((((StgRec *)obj)->f00 & 1) && (tail->base.flags & 4)) {
        *(Bytes8 *)((u8 *)tail + 0xC) = *(Bytes8 *)((u8 *)obj + 0x180); /* PS1-layout */
        func_800341BC((u8 *)tail + 0xC /* PS1-layout */, 0x30, 0, 0x8000, ((StgRec *)obj)->f01, (u8 *)tail + 0x14 /* PS1-layout */, *(u16 *)((u8 *)tail + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    }
    *(u32 *)((u8 *)tail + 0x14) = 0; /* PS1-layout */
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_80036478(u8 *, u8, u32);
extern u8 D_8011E948[];
extern u8 D_8011E949[];
extern u8 D_8011DEE4[];


/* Initializes the actor's flags, collision tail and hit points from its kind
 * record, then places it 0x32 above the ground and starts animation 0x0C.
 * It also records the scratchpad byte in the per-slot stage table. */
#ifdef NON_MATCHING
void func_80105870(StgRec *actor) {
    s32 hit_points;

    actor->f54 = 0;
    actor->f58 = 0;
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    actor->f00 |= 2;
    D_8011E948[(s8)actor->f0D * 2] = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
    D_8011E949[(s8)actor->f0D * 2] = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
    func_8002F9C4((u8 *)actor, NULL);
    actor->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)actor + 0x15C) = 0x200; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x37C) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x380) = 1; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x384) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x34C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x350) = 0; /* PS1-layout */
    ((StgWords35C *)((u8 *)actor + 0x35C))->w0 = 0; /* PS1-layout; member stores: raw u32 stores at +0x35C/+0x360 give 6 differing lines (gcc 2 alias) */
    ((StgWords35C *)((u8 *)actor + 0x35C))->w4 = 0; /* PS1-layout */
    actor->sub.flags = 0xEE;
    func_80036478((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(D_8011DEE4);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    actor->pos.y = func_80048E6C((u8 *)actor) + 0x32; /* PS1-layout: the callee takes the record as bytes; the 0x32 is added to its result */
    *(s16 *)((u8 *)actor + 0x38C) = -0x32; /* PS1-layout */
    actor->f08 = 1;
    actor->f09 = 1;
    *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */
    actor->f20 = (u32)(s32)actor->pos.y << 16;
    func_800322A8((u8 *)actor, 0xC, 0);
    actor->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80105870);
#endif
