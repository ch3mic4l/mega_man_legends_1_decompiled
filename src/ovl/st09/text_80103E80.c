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
void func_80103E80(StgRec *arg0) {
    Stg09Grp48 *g = (Stg09Grp48 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    PL_WORK *pl;
    s32 step;
    s16 y;
    s16 y2;
    s32 d;

    if (arg0->f33C & 0x02000000) {
        arg0->f330 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f64 = 0;
        g->timer = 5;
        g->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[g->f06 * 16 + 0xA]; /* PS1-layout: descriptor row (16 bytes), byte +0xA */
        /* fallthrough */
    case 1:
        g->timer--;
        if (g->timer >= 0) {
            return;
        }
        arg0->state = 2;
        g->timer = 5;
        /* fallthrough */
    case 2:
        g->timer--;
        if (g->timer > 0) {
            return;
        }
        arg0->state = 3;
        func_8001A050(0xB4, &arg0->pos);
        if (g->flags & 0x20) {
            g->timer = arg0->f0D;
            g->flags &= 0xFFDF;
            return;
        }
        g->timer = 0x2D;
        return;
    case 3:
        if (g->timer < 4) {
            arg0->state = 4;
            arg0->f64 = 0x100;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if (g->timer < 0) {
            arg0->state = 5;
            arg0->fAC++;
            g->timer = 0xA;
            g->f08 = 0;
        } else {
            if (g->f14 & 0x02000000) {
                arg0->f09 = 6;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                return;
            }
            pl = (PL_WORK *)D_800B51B0;
            step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
            g->f44 = step;
            arg0->f56 = (arg0->f56 + step) & 0xFFF;
            func_8002FEA4((u8 *)arg0, 0x300, 0, 0);
            g->f48 = func_8004B414((u8 *)arg0);
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            y = arg0->pos.y;
            y2 = ((StgMove *)arg0)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                arg0->f09 = 8;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                arg0->f03 |= 0x40;
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                g->timer = -1;
            }
            if (g->f48 & 0xF00) {
                g->timer = -1;
            }
            return;
        }
        /* fallthrough */
    case 5:
        if (arg0->f03 & 0x20) {
            func_80031824((u8 *)arg0);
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
void func_801041A4(StgRec *arg0) {
    Stg09Grp48 *g = (Stg09Grp48 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    u8 b;
    s16 y;
    s16 y2;
    s32 d;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x15;
        g->timer = 0xD;
        g->f08 = 0;
        func_8001A050(0xB1, &arg0->pos);
        /* fallthrough */
    case 1:
        g->timer--;
        if (g->timer < 0) {
            arg0->state = 2;
            if (g->f06 != 0) {
                g->timer = 0;
            } else {
                g->timer = 0x10;
            }
        } else {
            func_8002FEA4((u8 *)arg0, -0x70, 0, 0);
            func_8004B414((u8 *)arg0);
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            y = arg0->pos.y;
            y2 = ((StgMove *)arg0)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if (g->timer > 0) {
            return;
        }
        arg0->state = 3;
        arg0->fAC++;
        g->timer = 0xB;
        func_8010525C(arg0);
        return;
    case 3:
        g->timer--;
        if (g->timer < 0) {
            arg0->state = 4;
            g->timer = 6;
        } else {
            func_8002FEA4((u8 *)arg0, -g->timer * 0x20, 0, 0);
            func_8004B414((u8 *)arg0);
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            y = arg0->pos.y;
            y2 = ((StgMove *)arg0)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            return;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if (g->timer < 0) {
            b = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[g->f06 * 16 + 0xC]; /* PS1-layout: descriptor row (16 bytes), byte +0xC */
            g->flags |= 1;
            g->f34 = b;
            return;
        }
        func_8002FEA4((u8 *)arg0, 0xE0, 0, 0);
        func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        y = arg0->pos.y;
        y2 = ((StgMove *)arg0)->pos2.y;
        d = y - y2;
        if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        return;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/st00_func_8010324C.c (pc_functest). A match attempt stays 17 differing lines short
 * (764 B against 776 B, score 565, the permuter found nothing better), docs/hard.md.
 *
 * A state handler of an actor slot of the first stage whose group sits at +0x328 (PS1-layout; group +0x4 is a counter, +0x8 a descriptor byte, +0x14 a flag word, +0x48 the last
 * hit mask): bit 25 of the word at +0x14 clears the +0x8. Phase 0 sets the animation +0xAC = 4, the speeds +0x44 / +0x48 from the turn +0x56 (-rsin, -rcos, >> 7), +0x46 = 0x20,
 * +0x4E = 0x10, the counter 0x73 and the descriptor byte (a table entry picked by +0x2 and group +0x6), and falls into phase 1: sound 0xB5 while +0xA6 is 1, the counter counts
 * down; below 0 or with bit 25 the state is 2 and the counter 2; with +0x6E <= 0 the group flags get 1 and it leaves; below 0x64 the record is moved by the speeds (+0x1C, +0x24,
 * and +0x20 with the fall speed +0x46 += +0x4E unless the height func_80048E6C equals +0x16) and func_8004B414's hit mask is kept in group +0x48: a hit of 0x100 / 0x200 (else-if)
 * bounces +0x44 and of 0x400 / 0x800 (else-if) bounces +0x48, with the sound 0xDE. Phase 2 counts the counter down; below 0 it clears +0x6E and group +0x38 and sets the flags 0x41. */
void func_80104430(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s32 hit;
    s32 hit_x;
    s32 hit_z;
    s32 count;
    s32 y_before;
    s32 abs_x;
    s32 new_x;
    s32 abs_z_dn;
    s32 abs_z_up;

    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        rec->f44 = (u32)-rsin(rec->f56) >> 7;
        rec->f46 = 0x20;
        rec->f4E = 0x10;
        rec->f48 = (u32)-rcos(rec->f56) >> 7;
        rec->f32C = 0x73;
        rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 0xA];
        rec->f328 &= 0xFFF7;
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB5, &rec->pos);
        }
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        count = (s16)*(u16 *)(grp + 4); /* PS1-layout */
        if (count < 0 || (*(u32 *)(grp + 0x14) & 0x02000000)) { /* PS1-layout */
            *(s16 *)(grp + 8) = 0; /* PS1-layout */
            rec->state = 2;
            *(s16 *)(grp + 4) = 2; /* PS1-layout */
            goto phase2;
        }
        if (rec->f6E <= 0) {
            *(u16 *)grp |= 1;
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
            func_80030150((s32 *)((u8 *)rec + 0x1C) /* PS1-layout */, (s16 *)((u8 *)rec + 0x14) /* PS1-layout: the callee reads three words from +0x1C and writes three halfwords from +0x14 */);
        }
        hit = func_8004B414((u8 *)rec);
        *(s32 *)(grp + 0x48) = hit; /* PS1-layout */
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            func_8001A050(0xDE, &rec->pos);
        }
        hit_x = *(s32 *)(grp + 0x48); /* PS1-layout */
        if (hit_x & 0x100) {
            abs_x = rec->f44;
            if (abs_x < 0) {
                abs_x = -abs_x;
            }
            new_x = -abs_x;
            goto store44;
        }
        hit_z = hit_x & 0x200;
        if (hit_z) {
            new_x = rec->f44;
            if (new_x < 0) {
                new_x = -new_x;
            }
        store44:
            rec->f44 = new_x;
        }
        hit_z = *(s32 *)(grp + 0x48); /* PS1-layout */
        if (hit_z & 0x400) {
            abs_z_dn = rec->f48;
            if (abs_z_dn < 0) {
                abs_z_dn = -abs_z_dn;
            }
            rec->f48 = -abs_z_dn;
        } else if (hit_z & 0x800) {
            abs_z_up = rec->f48;
            if (abs_z_up < 0) {
                abs_z_up = -abs_z_up;
            }
            rec->f48 = abs_z_up;
        }
        break;
    case 2:
    phase2:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            rec->f6E = 0;
            *(s16 *)(grp + 0x38) = 0; /* PS1-layout */
            *(u16 *)grp |= 0x41;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104430);
#endif

/* Per-frame state switch. State 0 sets state 1, fAC = 6, the halfword at +0x32C = 0xA, +0x330 = 0
 * and falls into state 1, which decrements the halfword at +0x32C and sets state 2 when it is
 * negative (as an s16), else f46 = 0xA minus the new value. State 2 calls func_8002FEA4(rec, 0,
 * f46 << 7, 0) and sets mask 0x01 of the halfword at +0x328 when func_8004B414 returns mask 0x1000
 * and the halfword at +0x32C is negative. */
void func_80104738(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    u16 temp;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 6;
        arg0->f32C = 0xA;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        temp = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = temp; /* PS1-layout */
        if ((s16)temp < 0) {
            arg0->state = 2;
        } else {
            arg0->f46 = 0xA - temp;
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)arg0, 0, (u32)arg0->f46 << 7, 0);
        if ((func_8004B414((u8 *)arg0) & 0x1000) && (s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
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
void func_80104838(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s32 v;
    s32 t;
    s32 r;
    s32 turn;
    u32 flags;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 7;
        arg0->f44 = -0x10;
        flags = arg0->f328; /* read once and masked twice (the two stores use the same loaded word) */
        arg0->f32C = D_8011DE80[0]; /* stored before f330: the other order moves the f330 store above the loads (3 differing lines) */
        arg0->f330 = 0;
        arg0->f328 = flags & 0xFFF7;
        if (arg0->f6E <= 0) {
            arg0->f328 = flags & 0xFFF3;
        }
    case 1:
        if (s->f04 < 0) {
            arg0->state = 2;
        }
    case 2:
        t = *(u16 *)&s->f04 - 1; /* a local: re-reading s->f04 below instead changes 21 lines and grows the function from 568 to 576 B (tools/formlint.py) */
        s->f04 = t;
        v = D_8011DE80[arg0->f0B + 1] - t;
        arg0->f46 = v * 8;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 16, arg0->f46 * 16, 0);
        r = func_8004B414((u8 *)arg0);
        s->f48 = r;
        if (r == 0) {
            return;
        }
        if (r & 0xF00) {
            arg0->f44 = 0;
        }
        if (s->f48 & 0x1000) {
            func_8001A050(0xDE, &arg0->pos);
            arg0->f0B += 2;
            if (arg0->f0B < 0xA) {
                arg0->state = 1;
                arg0->f44 = -0x10;
                arg0->fAC += 1;
                s->f04 = D_8011DE80[arg0->f0B];
                s->f00 |= 8;
            } else if (arg0->f6E <= 0) {
                s->f00 |= 1;
            } else {
                arg0->state = 3;
                arg0->fAC = 0x11;
                s->f04 = 0x12;
            }
        }
        break;
    case 3:
        arg0->f32C -= 1;
        if ((s16)arg0->f32C < 0) {
            arg0->f328 |= 9;
            return;
        }
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80);
        arg0->f36C = turn;
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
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
void func_80104A70(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s32 v;
    s32 r;
    s32 t;
    u8 *tab;
    u8 b;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0xC;
        *(s16 *)(s + 8) = 0;
        *(u16 *)s &= 0xFFF7;
        if (arg0->f03 & 0x40) {
            arg0->f44 = 8;
            tab = D_8011DE98;
            *(u32 *)(s + 0x3C) = PS1_A(tab);
            b = *tab;
            *(s16 *)(s + 2) = 7;
            *(u16 *)(s + 4) = b;
            *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xB];
        } else {
            arg0->f44 = 0x10;
            *(u32 *)(s + 0x3C) = PS1_A(D_8011DE8C);
            *(u16 *)(s + 4) = D_8011DE8C[0];
        }
        if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
            *(u16 *)s &= 0xFFFB;
        }
    case 1:
        if (*(s16 *)(s + 4) < 0) {
            arg0->state = 2;
        }
    case 2:
        t = *(u16 *)(s + 4) - 1;
        *(s16 *)(s + 4) = t;
        v = PS1_P(u8, *(u32 *)(s + 0x3C))[arg0->f0B + 1] - t;
        arg0->f46 = v * 8;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 16, arg0->f46 * 16, 0);
        r = func_8004B414((u8 *)arg0);
        *(s32 *)(s + 0x48) = r;
        if (r == 0) {
            return;
        }
        if (r & 0xF00) {
            arg0->f44 = 0;
        }
        if (*(s32 *)(s + 0x48) & 0x1000) {
            func_8001A050(0xDE, &arg0->pos);
            arg0->f0B += 2;
            if (arg0->f0B < 0xA) {
                arg0->state = 1;
                arg0->fAC += 1;
                if (arg0->f03 & 0x40) {
                    arg0->f44 = 8;
                } else {
                    arg0->f44 = 0x10;
                }
                *(s16 *)(s + 4) = PS1_P(u8, *(u32 *)(s + 0x3C))[arg0->f0B];
                *(u16 *)s |= 8;
            } else if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
                *(u16 *)s |= 1;
            } else {
                arg0->state = 3;
                arg0->fAC = 0x11;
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
        *(s16 *)(s + 0x44) = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80);
        arg0->f56 = (arg0->f56 + *(s16 *)(s + 0x44)) & 0xFFF;
        break;
    }
}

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
void func_80104D3C(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;
    s32 h;
    u16 f;

    *(s16 *)((u8 *)arg0 + 0x36E) = func_80031198((SVECTOR *)D_800B51C4, (SVECTOR *)&arg0->pos) - *(u16 *)D_800B5206;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        *(s16 *)((u8 *)arg0 + 0x32C) = 0x5A;
        *(s16 *)((u8 *)arg0 + 0x330) = 0;
    case 1:
        if (*(u32 *)((u8 *)arg0 + 0x80) > 0x480000 && (*(u16 *)s & 0x10)) {
            arg0->f09 = 3;
            *(u16 *)&arg0->state = 0;
            return;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0);
        if (arg0->fA6 == 1) {
            func_8001A050(0xB0, &arg0->pos);
        }
        h = func_80048E6C((u8 *)arg0);
        arg0->pos.y = h;
        ((StgMove *)arg0)->fix.y = (u32)h << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            goto restart;
        }
        if (*(s32 *)(s + 0x48) & 0xF00) {
restart:
            arg0->f09 = 1;
            *(u16 *)&arg0->state = 0;
            arg0->f0E = 4;
            return;
        }
        if (*(s16 *)(s + 0x36) == 0 && *(u32 *)((u8 *)arg0 + 0x80) <= 0x11FFF) {
            arg0->f09 = 0xA;
            *(u16 *)&arg0->state = 0;
            *(u16 *)s = *(u16 *)s & 0xFFFE;
            return;
        }
        if (*(s16 *)(s + 0x34) == 0 && *(u32 *)((u8 *)arg0 + 0x80) <= 0x11FFFF) {
            s16 t = *(s16 *)(s + 0x44);

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((*(s16 *)(s + 0x46) + 0x400) & 0xFFF) < 0x800) {
                    arg0->f09 = 4;
                    *(u16 *)&arg0->state = 0;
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
void func_80104FE0(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;
    s32 h;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        *(s16 *)((u8 *)arg0 + 0x32C) = 0x2D;
        *(s16 *)((u8 *)arg0 + 0x330) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)((u8 *)arg0 + 0x32E) * 16 + 0xA];
    case 1:
        if (arg0->fA6 == 1) {
            func_8001A050(0xB5, &arg0->pos);
        }
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) <= 0) {
            *(s16 *)(s + 0x36) = 0x2D;
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0);
        h = func_80048E6C((u8 *)arg0);
        arg0->pos.y = h;
        ((StgMove *)arg0)->fix.y = (u32)h << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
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
void func_8010525C(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u8 *o = func_80031518();

    *(u32 *)((u8 *)arg0 + 0x374) = PS1_A(o);
    if (o != 0) {
        PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[0] = 1;
        if (*(s16 *)((u8 *)arg0 + 0x32E) == 0) {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 6;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 0;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFC40000;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x9C) = 0x20;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0xA0) = 0x10;
            func_8001A050(0xB2, &arg0->pos);
        } else {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 9;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 3;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFB00000;
        }
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C) = *(s32 *)((u8 *)arg0 + 0x1C);
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x24) = *(s32 *)((u8 *)arg0 + 0x24);
        *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64) = arg0->f56;
        func_80030150((s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), (s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14)); /* PS1-layout */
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
s32 func_80105394(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u32 w = *(u32 *)(s + 0x14);
    s32 a = w & PSX_TAG_ADDR_MASK;
    u16 sum;
    s16 id;

    if (a != 0) {
        if (w & 0x38000000) {
            *(u16 *)((u8 *)arg0 + 0xB2) = *(u16 *)((u8 *)arg0 + 0x6E);
            *(u16 *)((u8 *)arg0 + 0x6E) -= a;
            if ((s16)*(u16 *)((u8 *)arg0 + 0x6E) <= 0) {
                *(u16 *)s = (*(u16 *)s & 0xFFFD) | 0x48;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9];
            }
            if (*(u16 *)s & 8) {
                sum = *(u16 *)(s + 0xA) + a;
                *(u16 *)(s + 0xA) = sum;
                if (!(*(u32 *)(s + 0x14) & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9]) {
                    if (*(s16 *)(s + 6) == 0) {
                        if (arg0->f09 != 6) {
                            *(u16 *)&arg0->state = 0;
                        }
                        arg0->f09 = 6;
                    }
                    goto call_a0;
                }
                if (arg0->f09 == 5) {
                    goto call_a0;
                }
                func_8001A050(0xA2, &arg0->pos);
                if (*(u16 *)(s + 0x22) & 1) {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)(s + 0x1C));
                    if ((((arg0->f56 - *(s16 *)(s + 0x44)) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 7;
                        arg0->f56 = *(u16 *)(s + 0x44);
                    } else {
                        arg0->f09 = 8;
                        arg0->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                } else {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_8011DEA8, (SVECTOR *)(s + 0x1C));
                    if ((((*(s16 *)(s + 0x44) - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 8;
                        arg0->f56 = *(u16 *)(s + 0x44);
                    } else {
                        arg0->f09 = 7;
                        arg0->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                }
                *(u16 *)&arg0->state = 0;
                *(u16 *)(s + 0xA) = 0;
            } else {
                if ((*(u32 *)(s + 0x14) & 0x20000000)
                    || (id = 0xA0, !(*(s16 *)(s + 0xA) < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9]))) {
                    id = 0xA2;
                    if (arg0->f09 == 5) {
call_a0:
                        id = 0xA0;
                    }
                }
                func_8001A050(id, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
            arg0->f03 &= 0xBF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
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

/* Sets up an actor of this stage (`actor` is its record; caller not traced): clears its motion words, marks it live (f00 bit 1), writes the pair of bytes
 * D_8011E948 / D_8011E949 at the index (byte +0xD) * 2 (the first from the scratchpad's first byte, the second 0), looks its entry up (func_8002F9C4), fills the
 * sub-record at +0x348 (the flags 0xEE, the words at +0x37C and +0x384 = 0x1000, the clears at +0x34C..+0x360, the +0x36C pair through func_80036478 from the per-kind
 * record D_80098844[byte +2], and the halfword +0x38C = -0x32). It takes the hit points f6E / fB0 / fB2 from byte +8 of that per-kind record, puts the height 0x32
 * above the ground (func_80048E6C), sets f08 = 1, f09 = 1, selects animation 0xC (func_800322A8) and the colour f15E = 0x4210. What the sub-record's fields stand
 * for is not decoded. Proposed name: Stg09_actor_init_a (docs/naming.md). */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st09_func_80105870.c); not matched, 9-11 differing lines (docs/hard-m7-stops9.md). */
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_80036478(u8 *, u8, u32);
extern u8 D_8011E948[];
extern u8 D_8011E949[];
extern u8 D_8011DEE4[];

void func_80105870(StgRec *actor) {
    s32 hit_points;

    actor->f54 = 0;
    actor->f58 = 0;
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    actor->f00 |= 2;
    D_8011E948[(s8)actor->f0D * 2] = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
    D_8011E949[(s8)actor->f0D * 2] = 0;
    func_8002F9C4((u8 *)actor, NULL);
    actor->f158 = 0x02000200;
    *(u32 *)((u8 *)actor + 0x15C) = 0x200; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x380) = 1; /* PS1-layout */
    actor->sub.flags = 0xEE;
    *(u32 *)((u8 *)actor + 0x37C) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x384) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x34C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x350) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x35C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x360) = 0; /* PS1-layout */
    func_80036478((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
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
