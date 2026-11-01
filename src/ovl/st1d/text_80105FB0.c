/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (2,000+ lines of code). */
#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "gte.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "ovl/st1d_decls.h"
/* State machine on the group at +0x328 (s): s->f08 = 0 first when s->f14 & 0x02000000. Case 0:
 * state 1, fAC = 2, f64 = 0, s->f04 = 5, s->f08 = byte [s->f06 * 16 + 0xA] of the table
 * D_80098844[f02]; case 1 counts s->f04 down (s16 < 0: state 2, f04 = 5, else return); case 2
 * counts down and at <= 0 sets state 3, plays func_8001A050(0xB4, &pos) and sets f04 = f0D
 * (clearing group flag 0x20) or 0x2D, then returns. Case 3: when s->f04 < 4, state 4 and f64 =
 * 0x100; falls into 4. Case 4: counts down; negative goes to state 5 (fAC + 1, f04 = 0xA, f08 =
 * 0) and runs case 5; else with f14 & 0x02000000 sets f09 = 6 and returns; otherwise turns f56
 * by func_80031BEC toward the player, moves with func_8002FEA4(rec, 0x300, 0, 0), stores
 * func_8004B414 in s->f48, snaps y to func_80048E6C, and when y is more than 0x20 from pos2.y
 * sets f09 = 8, f03 |= 0x40, restores pos/fix from pos2/fix2 and s->f04 = -1; s->f04 = -1 also
 * when s->f48 & 0xF00. Case 5: func_80031824 when f03 & 0x20, counts down, and when negative
 * sets s->f34 = 0x1E and group flag 1. */
void func_80105FB0(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 a;
    s32 b;
    s32 h;
    s32 step;
    u16 t;

    if (s->f14 & 0x02000000) {
        s->f08 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f64 = 0;
        s->f04 = 5;
        s->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[s->f06 * 16 + 0xA];
    case 1:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 2;
            s->f04 = 5;
        } else {
            return;
        }
    case 2:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) <= 0) {
            arg0->state = 3;
            func_8001A050(0xB4, &arg0->pos);
            if (*(u16 *)(u8 *)s & 0x20) {
                s->f04 = arg0->f0D;
                *(u16 *)(u8 *)s &= 0xFFDF;
            } else {
                s->f04 = 0x2D;
            }
        }
        return;
    case 3:
        if (s->f04 < 4) {
            arg0->state = 4;
            arg0->f64 = 0x100;
        }
    case 4:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 5;
            arg0->fAC = arg0->fAC + 1;
            s->f04 = 0xA;
            s->f08 = 0;
        } else {
            if (s->f14 & 0x02000000) {
                arg0->f09 = 6;
                ((StgStateHw *)arg0)->state_f0B = 0;
                return;
            }
            step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, arg0->f64);
            s->f44 = step;
            arg0->f56 = (arg0->f56 + step) & 0xFFF;
            func_8002FEA4((u8 *)arg0, 0x300, 0, 0);
            s->f48 = func_8004B414((u8 *)arg0);
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (u32)h << 16;
            a = ((StgMove *)arg0)->pos.y;
            b = ((StgMove *)arg0)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
                arg0->f09 = 8;
                ((StgStateHw *)arg0)->state_f0B = 0;
                arg0->f03 |= 0x40;
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                s->f04 = -1;
            }
            if (s->f48 & 0xF00) {
                s->f04 = -1;
            }
            return;
        }
    case 5:
        if (arg0->f03 & 0x20) {
            func_80031824((u8 *)arg0);
        }
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            s->f34 = 0x1E;
            *(u16 *)(u8 *)s |= 1;
        }
        return;
    }
}

/* PS1-layout: the group at +0x328 counts the halfword at +4 down through phases 0-4 (walk up by -0x70 per step, wait, call func_8010738C, walk by the
 * tick times -0x20, then at the end set a flag and read the byte at +0xC of the row of D_80098844 (by the byte +2) selected by the halfword at +6); each walk step
 * moves the record, takes the ground height into y and resets the position from pos2/fix2 when it is more than 0x20 away from it. */
void func_801062D4(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 a;
    s32 b;
    s32 h;
    u16 t;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x15;
        s->f04 = 0xD;
        s->f08 = 0;
        func_8001A050(0xB1, &((StgMove *)arg0)->pos);
    case 1:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 2;
            if (s->f06 != 0) {
                s->f04 = 0;
            } else {
                s->f04 = 0x10;
            }
        } else {
            /* The step is written out in each arm (cc1 cross-jumps the shared part); one shared copy or a goto changes the layout. */
            func_8002FEA4((u8 *)arg0, -0x70, 0, 0);
            func_8004B414((u8 *)arg0);
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (u32)h << 16;
            a = ((StgMove *)arg0)->pos.y;
            b = ((StgMove *)arg0)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            return;
        }
    case 2:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) <= 0) {
            arg0->state = 3;
            arg0->fAC = arg0->fAC + 1;
            s->f04 = 0xB;
            func_8010738C(arg0);
        }
        return;
    case 3:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s16)t < 0) {
            arg0->state = 4;
            s->f04 = 6;
        } else {
            /* the step again, written out per arm (see phase 1) */
            func_8002FEA4((u8 *)arg0, -(s16)t * 0x20, 0, 0);
            func_8004B414((u8 *)arg0);
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (u32)h << 16;
            a = ((StgMove *)arg0)->pos.y;
            b = ((StgMove *)arg0)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            return;
        }
    case 4:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            b = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[s->f06 * 16 + 0xC]; /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
            *(u16 *)(u8 *)s |= 1;
            s->f34 = b;
            return;
        }
        /* the step again, written out per arm (see phase 1) */
        func_8002FEA4((u8 *)arg0, 0xE0, 0, 0);
        func_8004B414((u8 *)arg0);
        h = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = h;
        ((StgMove *)arg0)->fix.y = (u32)h << 16;
        a = ((StgMove *)arg0)->pos.y;
        b = ((StgMove *)arg0)->pos2.y;
        if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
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
void func_80106560(StgRec *rec) {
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
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80106560);
#endif

/* Case 0: state 1, fAC = 6, f32C (the group's f04 counter) = 0xA, f330 = 0, falls into 1: counts
 * the s16 counter down; when it goes negative state 2, else f46 = 0xA - counter; falls into 2:
 * func_8002FEA4(rec, 0, f46 << 7, 0), and when func_8004B414(rec) & 0x1000 and the counter is
 * negative sets group flag 1 (s->f00 |= 1). */
void func_80106868(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    u16 temp;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 6;
        arg0->f32C = 0xA;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        temp = (u16)s->f04 - 1;
        s->f04 = temp;
        if ((s16)temp < 0) {
            arg0->state = 2;
        } else {
            arg0->f46 = 0xA - temp;
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)arg0, 0, (u32)arg0->f46 << 7, 0);
        if ((func_8004B414((u8 *)arg0) & 0x1000) && (s16)(u16)s->f04 < 0) {
            s->f00 |= 1;
        }
        return;
    }
}

/* A state handler of an actor slot of the first stage whose group sits at +0x328 (PS1-layout; the state byte +0xA, the group's +0x0 flags, +0x4 counter), the twin of func_8010388C with
 * the step table D_80114C4C (byte 0 the first counter, byte +0xB + 1 the delta). Phase 0 sets +0xAC = 7, +0x44 = -0x10 and the counter to the table's first byte, clears group flag 8 (and 4
 * when +0x6E is not positive) and falls into phase 1, which goes to 2 when the counter is negative. Phase 2 counts it down, sets +0x46 = (table byte - counter) * 8 and moves the record by
 * (+0x44 * 16, +0x46 * 16, 0) (func_8002FEA4); func_8004B414's result goes to the group's +0x48: 0 ends the step, bits 0xF00 clear +0x44, bit 0x1000 plays sound 0xDE and steps +0xB by 2:
 * below 0xA the phase goes back to 1 (+0xAC + 1, +0x44 = -0x10, counter = the next table byte, group flag 8), else group flag 1 when +0x6E is not positive or phase 3 (+0xAC = 0x11,
 * counter 0x12). Phase 3 counts down (group flags 9 when it goes negative) and turns +0x56 by func_80031BEC's angle toward the player. Reached on the play path with TRIANGLE held after
 * UP (the st00-TRIANGLE variant). What the actor is stays unknown, so the name stays.
 * The same function as st00's func_80103654 (identical asm: tools/families.py). */
void func_80106968(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 hit;
    s32 count;
    s32 flags;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 7;
        rec->f44 = -0x10;
        *(s16 *)(grp + 4) = D_80114C4C[0]; /* PS1-layout */
        flags = *(u16 *)grp;
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
        *(u16 *)grp = flags & 0xFFF7;
        if (*(s16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
            *(u16 *)grp = flags & 0xFFF3;
        }
    case 1:
        if (*(s16 *)(grp + 4) < 0) { /* PS1-layout */
            rec->state = 2;
        }
    case 2:
        count = *(u16 *)(grp + 4) - 1; /* PS1-layout */
        *(s16 *)(grp + 4) = count; /* PS1-layout */
        step = D_80114C4D[rec->f0B] - count;
        rec->f46 = step * 8;
        func_8002FEA4((u8 *)rec, rec->f44 * 16, rec->f46 * 16, 0);
        hit = func_8004B414((u8 *)rec);
        *(s32 *)(grp + 0x48) = hit; /* PS1-layout */
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->f44 = 0;
        }
        if (*(s32 *)(grp + 0x48) & 0x1000) { /* PS1-layout */
            func_8001A050(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->f44 = -0x10;
                rec->fAC += 1;
                *(s16 *)(grp + 4) = D_80114C4C[rec->f0B]; /* PS1-layout */
                *(u16 *)grp |= 8;
            } else if (*(s16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
                *(u16 *)grp |= 1;
            } else {
                rec->state = 3;
                rec->fAC = 0x11;
                *(s16 *)(grp + 4) = 0x12; /* PS1-layout */
            }
        }
        break;
    case 3:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            *(u16 *)grp |= 9;
            return;
        }
        *(s16 *)(grp + 0x44) = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x80); /* PS1-layout */
        rec->f56 = (rec->f56 + *(s16 *)(grp + 0x44)) & 0xFFF; /* PS1-layout */
        break;
    }
}

/* Switch on state; the group is at +0x328 and f3C of the group points at a byte table. 0: state = 1, fAC = 0xC, f330 = 0, clears mask 8 of group f00. With f03 mask 0x40: f44 = 8, f3C = D_80114C64, f32A = 7, f32C = D_80114C64[0], f330 = descriptor byte [f32E * 16 + 0xB] of D_80098844[f02]. Otherwise: f44 = 0x10, f3C = D_80114C58, f32C = D_80114C58[0]. Clears group f00 mask 4 when f6E <= 0. Falls into 1. 1: state = 2 when group f04 is negative; falls into 2. 2: decrements group f04, sets f46 = (table[f0B + 1] - f04) * 8, calls func_8002FEA4(rec, f44 * 16, f46 * 16, 0) and stores func_8004B414(rec) in group f48; returns when that is 0. Mask 0xF00 of it: f44 = 0. Mask 0x1000: sound 0xDE, f0B += 2; below 0xA it sets state = 1, fAC += 1, f44 = 8 (f03 mask 0x40) or 0x10, group f04 = table[f0B] and group f00 mask 8; from 0xA, group f00 mask 1 when f6E <= 0, else state = 3, fAC = 0x11, group f04 = 0x12. 3: decrements f32C and sets group f00 mask 9 when it goes negative; else f36C = func_80031BEC(pos, D_800B51C4, f56, 0x80) and f56 = (f56 + f36C) & 0xFFF. */
void func_80106BA0(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 v;
    s32 r;
    s32 t;
    u8 *tab;
    u8 b;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0xC;
        arg0->f330 = 0;
        s->f00 &= 0xFFF7;
        if (arg0->f03 & 0x40) {
            arg0->f44 = 8;
            tab = D_80114C64;
            s->f3C = PS1_A(tab);
            b = *tab;
            arg0->f32A = 7;
            arg0->f32C = b;
            arg0->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[(s16)arg0->f32E * 16 + 0xB];
        } else {
            arg0->f44 = 0x10;
            s->f3C = PS1_A(D_80114C58);
            arg0->f32C = D_80114C58[0];
        }
        if (arg0->f6E <= 0) {
            s->f00 &= 0xFFFB;
        }
    case 1:
        if (s->f04 < 0) {
            arg0->state = 2;
        }
    case 2:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        v = PS1_P(u8, s->f3C)[arg0->f0B + 1] - t;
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
                arg0->fAC += 1;
                if (arg0->f03 & 0x40) {
                    arg0->f44 = 8;
                } else {
                    arg0->f44 = 0x10;
                }
                s->f04 = PS1_P(u8, s->f3C)[arg0->f0B];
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
            s->f00 |= 9;
            return;
        }
        arg0->f36C = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80);
        arg0->f56 = (arg0->f56 + (s16)arg0->f36C) & 0xFFF;
        break;
    }
}

/* Sets the halfword at +0x36E to func_80031198(D_800B51C4, pos) minus the halfword at D_800B5206. Switch on state. 0: state = 1, fAC = 1, f32C = 0x5A, f330 = 0, falls into 1. 1: f09 = 3 (clearing the state/f0B halfword) and return when f80 (unsigned) is above 0x480000 and group f00 (group at +0x328) has mask 0x10. Else group f44 = func_80031BEC(pos, D_800B51C4, f56, 0x20), f56 = (f56 + that) & 0xFFF, func_8002FEA4(rec, 0x34, 0, 0), group f48 = func_8004B414(rec), sound 0xB0 when fA6 is 1, pos.y = func_80048E6C(rec) (fix.y = pos.y << 16). If pos.y differs from pos2.y by 0x21 or more, pos2 and fix2 are copied to pos and fix and the next step follows. Then if that happens or group f48 has mask 0xF00: f09 = 1, state/f0B cleared, f0E = 4, return. Else if group f36 is 0 and f80 <= 0x11FFF: f09 = 0xA, state/f0B cleared, clears group f00 mask 1, return. Else if group f34 is 0, f80 <= 0x11FFFF, group f44 is under 0x10 in absolute value and (group f46 + 0x400) & 0xFFF < 0x800: f09 = 4, state/f0B cleared, return. Otherwise sets group f00 mask 1 when mask 0x10 is clear. */
void func_80106E6C(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s16 step;
    s32 h;
    u16 f;

    *(s16 *)((u8 *)arg0 + 0x36E) = func_80031198((SVECTOR *)D_800B51C4, (SVECTOR *)&arg0->pos) - *(u16 *)D_800B5206; /* PS1-layout: the unnamed bytes at 0x36E (pad36E) */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f32C = 0x5A;
        arg0->f330 = 0;
    case 1:
        if ((u32)arg0->f80 > 0x480000 && (s->f00 & 0x10)) {
            arg0->f09 = 3;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            return;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        s->f44 = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        s->f48 = func_8004B414((u8 *)arg0);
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
        if (s->f48 & 0xF00) {
restart:
            arg0->f09 = 1;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            arg0->f0E = 4;
            return;
        }
        if (s->f36 == 0 && (u32)arg0->f80 <= 0x11FFF) {
            arg0->f09 = 0xA;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            s->f00 = s->f00 & 0xFFFE;
            return;
        }
        if (s->f34 == 0 && (u32)arg0->f80 <= 0x11FFFF) {
            s16 t = s->f44;

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((s->f46 + 0x400) & 0xFFF) < 0x800) {
                    arg0->f09 = 4;
                    ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
                    return;
                }
            }
        }
        f = s->f00;
        if (!(f & 0x10)) {
            s->f00 = f | 1;
        }
        break;
    }
}

/* Switch on state. 0: state = 1, fAC = 4, f32C = 0x2D, f330 = descriptor byte [f32E * 16 + 0xA] of D_80098844[f02], falls into 1. 1: sound 0xB5 when fA6 is 1; decrements group f04 (group at +0x328) and, when it is <= 0, sets group f36 = 0x2D and group f00 mask 1. Group f44 = func_80031BEC(pos, D_800B51C4, f56, 0x20), f56 = (f56 + that) & 0xFFF, func_8002FEA4(rec, 0x34, 0, 0), group f48 = func_8004B414(rec), pos.y = func_80048E6C(rec) (fix.y = pos.y << 16); when pos.y differs from pos2.y by 0x21 or more, pos2 and fix2 are copied to pos and fix. */
void func_80107110(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s16 step;
    s32 h;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        arg0->f32C = 0x2D;
        arg0->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[(s16)arg0->f32E * 16 + 0xA];
    case 1:
        if (arg0->fA6 == 1) {
            func_8001A050(0xB5, &arg0->pos);
        }
        s->f04 -= 1;
        if ((s16)(u16)s->f04 <= 0) {
            s->f36 = 0x2D;
            s->f00 |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        s->f44 = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        s->f48 = func_8004B414((u8 *)arg0);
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

/* The turn pick of an actor slot (group at +0x328): the low nibble of the group halfword +0x32A is looked up in the running sum of the four byte limits D_80114C70 (6, 4, 4, 2);
 * the index of the first sum it does not exceed (4 if none) sets the heading step +0x66 (0, +0x10, -0x10 for 0, 1, 2) with f09 = 2, or f09 = 0 for 3 and 4; clears +0xA. Returns 1.
 * The same function as st00's func_80103FAC (identical asm: tools/families.py). */
s32 func_801072C0(StgRec *rec) {
    s16 sum = 0; /* a halfword: the asm sign-extends the sum after each add (shift-left / shift-right-arithmetic by 16); formlint: s32 gives 9 differing lines, 204 -> 192 B */
    s16 i = 0; /* a halfword, the same sign-extensions after each step and before each index (formlint: s32 gives 18 differing lines, 204 -> 176 B) */
    s32 nib = rec->f32A & 0xF;

    for (; i < 4; i++) {
        sum += D_80114C70[i];
        if (nib < sum) {
            break;
        }
    }
    rec->f09 = 2;
    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 0x10;
        break;
    case 2:
        rec->f66 = -0x10;
        break;
    default:
        rec->f09 = 0;
        break;
    }
    return 1;
}

/* Gets a node from func_80031518 into the word at +0x374. When non-null, sets its flag to 1. If f32E is 0: node kind 6, byte 3 = 0, word +0x20 = f20 + 0xFFC40000, words +0x9C = 0x20 and +0xA0 = 0x10, sound 0xB2 at pos. Else kind 9, byte 3 = 3, word +0x20 = f20 + 0xFFB00000. Then, in the record at f4C of the group at +0x328, writes the word +0x1C = f1C, the word +0x24 = f24 and the halfword +0x64 = f56, and calls func_80030150(+0x1C, +0x14) and func_8002FFC4(+0x14, +0x1C, halfword +0x64, 0x6E0, 0, 0) on it. */
void func_8010738C(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    u8 *o = func_80031518();

    *(u32 *)((u8 *)arg0 + 0x374) = PS1_A(o); /* PS1-layout: f374 as u32 */
    if (o != 0) {
        PS1_P(ObjHdr, *(u32 *)((u8 *)arg0 + 0x374))->flag = 1; /* PS1-layout: f374 as u32 */
        if ((s16)arg0->f32E == 0) {
            PS1_P(ObjHdr, *(u32 *)((u8 *)arg0 + 0x374))->kind = 6; /* PS1-layout: f374 as u32 */
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 0; /* PS1-layout: f374 as u32 */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = (s32)arg0->f20 + 0xFFC40000; /* PS1-layout: a word over f374 and f376 */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x9C) = 0x20; /* PS1-layout: f374 as u32 */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0xA0) = 0x10; /* PS1-layout: f374 as u32 */
            func_8001A050(0xB2, &arg0->pos);
        } else {
            PS1_P(ObjHdr, *(u32 *)((u8 *)arg0 + 0x374))->kind = 9; /* PS1-layout: f374 as u32 */
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 3; /* PS1-layout: f374 as u32 */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = (s32)arg0->f20 + 0xFFB00000; /* PS1-layout: a word over f374 and f376 */
        }
        *(s32 *)(PS1_P(u8, (u32)s->f4C) + 0x1C) = arg0->f1C;
        *(s32 *)(PS1_P(u8, (u32)s->f4C) + 0x24) = (s32)arg0->f24;
        *(u16 *)(PS1_P(u8, (u32)s->f4C) + 0x64) = arg0->f56;
        func_80030150((s32 *)(PS1_P(u8, (u32)s->f4C) + 0x1C), (s16 *)(PS1_P(u8, (u32)s->f4C) + 0x14));
        func_8002FFC4((s16 *)(PS1_P(u8, (u32)s->f4C) + 0x14), (s32 *)(PS1_P(u8, (u32)s->f4C) + 0x1C),
                      *(s16 *)(PS1_P(u8, (u32)s->f4C) + 0x64), 0x6E0, 0, 0);
    }
}

/* Takes the masked address bits of f33C as a tick; does nothing more when 0. If f33C has mask 0x38000000: fB2 = f6E, f6E -= tick; when f6E <= 0 sets group f00 (group at +0x328) to (it & 0xFFFD) | 0x48 and reloads the tick from descriptor byte [f32E * 16 + 9] of D_80098844[f02]. With group f00 mask 8: f332 += tick; if f33C lacks mask 0x20000000 and f332 is below the descriptor byte, then (f32E = 0: clears the state/f0B halfword unless f09 is already 6, and sets f09 = 6) plays sound 0xA0; else if f09 is 5 plays 0xA0; else plays 0xA2, aims group f44 with func_80031198 (pos and the point at group +0x1C, or D_80114C74 and that point, by group f22 mask 1) and sets f09 = 7 or 8 and f56 to match, then clears the state/f0B halfword and group f0A. Without group f00 mask 8: plays 0xA2 when f33C has mask 0x20000000 or f332 has reached the descriptor byte, but 0xA0 when f09 is 5; else 0xA0. Then f15E = 0x7FFF and clears mask 0x40 of f03. Without mask 0x38000000 it plays sound 0xA3. Returns 1. */
s32 func_801074C4(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    u32 w = arg0->f33C;
    s32 a = w & PSX_TAG_ADDR_MASK;
    u16 sum;
    s16 id;

    if (a != 0) {
        if (w & 0x38000000) {
            arg0->fB2 = (u16)arg0->f6E;
            arg0->f6E -= a;
            if ((s16)(u16)arg0->f6E <= 0) {
                s->f00 = (s->f00 & 0xFFFD) | 0x48;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[(s16)arg0->f32E * 16 + 9];
            }
            if (s->f00 & 8) {
                sum = (u16)arg0->f332 + a;
                arg0->f332 = sum;
                if (!(arg0->f33C & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[(s16)arg0->f32E * 16 + 9]) {
                    if ((s16)arg0->f32E == 0) {
                        if (arg0->f09 != 6) {
                            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
                        }
                        arg0->f09 = 6;
                    }
                    goto call_a0;
                }
                if (arg0->f09 == 5) {
                    goto call_a0;
                }
                func_8001A050(0xA2, &arg0->pos);
                if (s->f22 & 1) {
                    s->f44 = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)s + 0x1C) /* PS1-layout: the address of +0x1C of the sub-record at +0x328 passed to func_80031198 as a byte pointer */);
                    if ((((arg0->f56 - s->f44) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 7;
                        arg0->f56 = (u16)s->f44;
                    } else {
                        arg0->f09 = 8;
                        arg0->f56 = ((u16)s->f44 + 0x800) & 0xFFF;
                    }
                } else {
                    s->f44 = func_80031198((SVECTOR *)&D_80114C74, (SVECTOR *)((u8 *)s + 0x1C) /* PS1-layout: the address of +0x1C of the sub-record at +0x328 passed to func_80031198 as a byte pointer */);
                    if ((((s->f44 - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 8;
                        arg0->f56 = (u16)s->f44;
                    } else {
                        arg0->f09 = 7;
                        arg0->f56 = ((u16)s->f44 + 0x800) & 0xFFF;
                    }
                }
                ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
                s->f0A = 0;
            } else {
                if ((arg0->f33C & 0x20000000)
                    || (id = 0xA0, !(arg0->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[(s16)arg0->f32E * 16 + 9]))) {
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

extern u32 D_80114C7C[];
extern s16 D_80114CA0[];
extern StgPos D_8011A6B0;
extern StgPos32 D_8011A6B8;
void func_80102F24(ObjHdr *h);

void func_80017684(s32 *src, s32 *dst, s32 count);

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (the st09 twin func_80106FCC, with this stage's handler row D_80114C7C): remembers the
 * animation byte, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at +0x32A, runs the handler
 * of the state byte f08, copies six words from +0x35C to the scratchpad (0x120) and runs func_8003346C and, with record flag bit 2, func_8002C8CC. With record
 * flag bit 1: group flag 4 copies the 8 bytes at +0x188 to +0x334 and starts the effect func_800341BC on them; unless bit 0x40 of +0xF is set, bit 2 of +0xF runs
 * func_80102F24 on the record at +0x374 and bit 1 clears the byte +9 of the two records at +0x378 and +0x37C (unless bit 4); then twice moves the record by the
 * table D_80114CA0 (turning +0x56 by the group's +0x46 halfword for the step) and stores the moved position into the two child records at +0x378 and +0x37C
 * (halfwords at their +0x1C..0x20), restoring the position and angle. Clears the word +0x33C (group +0x14). */
void func_80107788(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *grp;
    s16 i; /* the asm sign-extends the index (sll/sra 16) before it indexes D_80114CA0 and after the increment, before the `< 2` test */
    u16 ang;

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f32A = rand();
    PS1_FN(StgFn, D_80114C7C[rec->f08])(rec);
    func_80017684((s32 *)((u8 *)rec + 0x35C), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 6); /* PS1-layout */
    func_8003346C((u8 *)rec);
    grp = (u8 *)rec + 0x328; /* PS1-layout */
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    if (rec->f00 & 1) {
        if (rec->f328 & 4) {
            *(SVECTOR *)((u8 *)rec + 0x334) = rec->f180[1]; /* PS1-layout */
            func_800341BC((u8 *)rec + 0x334 /* PS1-layout */, 0x50, 0, 0x8000, rec->f01, (u8 *)rec + 0x33C /* PS1-layout */, (u16)rec->f330 | 0x4880000, 0x800000, 0);
        }
        if (rec->f00 & 1) {
            if (!(rec->f0F & 0x40)) {
                if (!(rec->f0F & 2)) {
                    func_80102F24(PS1_P(ObjHdr, *(u32 *)((u8 *)rec + 0x374) /* PS1-layout */));
                }
                if (rec->f0F & 1) {
                    if (!(rec->f0F & 4)) {
                        PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x378) /* PS1-layout */)->f09 = 0;
                        PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x37C) /* PS1-layout */)->f09 = 0;
                    }
                    rec->f0F &= 0xFE;
                }
                i = 0;
                do {
                    D_8011A6B0 = ((StgMove *)rec)->pos;
                    D_8011A6B8 = ((StgMove *)rec)->fix;
                    ang = rec->f56;
                    rec->f56 = (*(u16 *)(grp + 0x46) + ang) & 0xFFF; /* PS1-layout */
                    func_8002FEA4((u8 *)rec, D_80114CA0[i], -0x8A0, 0);
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x1C) = rec->pos.x; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x1E) = rec->pos.y; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x20) = rec->pos.z; /* PS1-layout */
                    i++;
                    ((StgMove *)rec)->pos = D_8011A6B0;
                    ((StgMove *)rec)->fix = D_8011A6B8;
                    rec->f56 = ang;
                } while (i < 2);
            }
        }
    }
    *(u32 *)(grp + 0x14) = 0; /* PS1-layout */
}

/* Sets up an actor of this stage (`arg0` is its record; the set-up half of the per-frame steps above, caller not traced; g = the group at +0x328). Unless flag
 * 0x40 of the byte +0xF is set it first takes four child records (func_80031618) into the slots g + 0x50 (+0x378..+0x384), each marked 9 with the bytes +2 / +3
 * set to 0xF / 1 and +0xC to the high nibble of the actor's byte +3; if one cannot be had it gives back the ones taken (func_80031988) and leaves. It reads
 * the bytes +0xD / +0xE from the records in the slots at g + 0x58 / g + 0x5C, takes one more record (func_80031418) into g + 0x4C (+0x374) and fills it from
 * the table row D_80113FC0[byte +0xC * 0x14] (byte and word copies, the position halfwords widened to words at +0x1C..+0x3C, the clears at +0x54..+0x60);
 * a failed take gives everything back here too. Then it clears the motion words and the group's words, sets the hit points f6E / fB0 / fB2 from byte +8 of
 * the per-kind record D_80098844[byte +2] shifted left 4, the height from the ground (func_80048E6C), f08 = 1, f09 = 2 with flag 0x40 else 0, and the colour
 * f15E = 0x4210. What the slots stand for is not decoded.
 * The same function as st09's func_80107334 (identical asm: tools/families.py). */
void func_80107AF0(StgRec *arg0) {
    s32 k;
    u8 *g;
    u8 *row;
    s16 i; /* s16: an s32 counter makes the loops 56 B smaller (formlint); asm: `sll v0,s1,16; sra s0,v0,16` narrows the counter (s1/s0) that an addiu steps */
    u8 *o;
    u8 *m;
    u8 *n;

    g = (u8 *)arg0 + 0x328; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
    if (!(arg0->f0F & 0x40)) {
        i = 0;
        do {
            o = func_80031618();
            *(u32 *)(g + 0x50 + i * 4) = PS1_A(o); /* PS1-layout */
            if (o != NULL) {
                *o = 9;
                PS1_P(u8, *(u32 *)(g + 0x50 + i * 4))[2] = 0xF; /* PS1-layout */
                PS1_P(u8, *(u32 *)(g + 0x50 + i * 4))[3] = 1; /* PS1-layout */
                PS1_P(u8, *(u32 *)(g + 0x50 + i * 4))[0xC] = ((u8 *)arg0)[3] >> 4; /* PS1-layout */
            } else {
                func_80031824((u8 *)arg0);
                while (i == 0) {
                    i = i - 1;
                    func_80031988(PS1_P(u8, *(u32 *)(g + 0x50 + i * 4))); /* PS1-layout */
                }
                return;
            }
            i = i + 1;
        } while (i < 4);
        arg0->f0D = PS1_P(u8, *(u32 *)(g + 0x58))[1]; /* PS1-layout */
        arg0->f0E = PS1_P(u8, *(u32 *)(g + 0x5C))[1]; /* PS1-layout */
        n = func_80031418();
        *(u32 *)(g + 0x4C) = PS1_A(n); /* PS1-layout */
        if (n != NULL) {
            row = D_80113FC0 + arg0->f0C * 0x14;
            *n = row[0];
            PS1_P(u8, *(u32 *)(g + 0x4C))[2] = row[2]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(g + 0x4C))[3] = row[3]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(g + 0x4C))[4] = row[4]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(g + 0x4C))[5] = row[5]; /* PS1-layout */
            *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C)) + 0xC) = *(u32 *)(row + 8); /* PS1-layout */
            m = PS1_P(u8, *(u32 *)(g + 0x4C)); /* PS1-layout */
            *(P8 *)(m + 0x2C) = *(P8 *)(row + 0xC); /* PS1-layout */
            *(P8 *)(m + 0x14) = *(P8 *)(m + 0x2C); /* PS1-layout */
            *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x14) << 16;
            *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x16) << 16;
            *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x18) << 16;
            *(u16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x5C) = 0;
            *(u16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x5E) = row[7] << 4;
            *(u16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, *(u32 *)(g + 0x4C) /* PS1-layout */) + 0x60) = 0;
            PS1_P(u8, *(u32 *)(g + 0x4C))[0xD] = ((u8 *)arg0)[1]; /* PS1-layout */
        } else {
            func_80031824((u8 *)arg0);
            i = 0;
            do {
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x50 + i * 4))); /* PS1-layout */
                i = i + 1;
            } while (i < 4);
            return;
        }
    }
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    *(u32 *)(g + 0x34) = 0; /* PS1-layout */
    *(u32 *)(g + 0x38) = 0; /* PS1-layout */
    *(u32 *)(g + 0x3C) = 0; /* PS1-layout */
    *(u32 *)(g + 0x40) = 0; /* PS1-layout */
    *(u32 *)(g + 0x44) = 0; /* PS1-layout */
    *(u32 *)(g + 0x48) = 0; /* PS1-layout */
    *(u16 *)g = 6;
    *(u32 *)(g + 4) = 0; /* PS1-layout */
    *(u32 *)(g + 8) = 0; /* PS1-layout */
    *(u32 *)(g + 0x14) = 0; /* PS1-layout */
    *(u32 *)(g + 0x18) = 0; /* PS1-layout */
    *(u32 *)(g + 0x28) = 0; /* PS1-layout */
    k = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] << 4;
    arg0->f78 = PS1_A(D_80114C94);
    arg0->fB2 = arg0->fB0 = arg0->f6E = k;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f08 = 1;
    if (arg0->f0F & 0x40) {
        arg0->f09 = 2;
    } else {
        arg0->f09 = 0;
    }
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
    arg0->f15E = 0x4210;
}

/* Calls func_801083E4(rec) if f328 has mask 2, then D_80114C88[f09](rec). Decrements f332 if nonzero. If f328 lacks mask 8, calls func_80051B68(rec, 3, -1, 0). */
void func_80107EB8(StgRec *rec) {
    s16 remaining;

    if (rec->f328 & 2) {
        func_801083E4(rec);
    }
    PS1_FN(StgFn, D_80114C88[rec->f09])(rec);
    remaining = rec->f332;
    if (remaining != 0) {
        rec->f332 = (s16)(remaining - 1);
    }
    if (!(rec->f328 & 8)) {
        func_80051B68((u8 *)rec, 3, -1, 0U);
    }
}

/* Calls func_80031824(rec). If f0F lacks mask 0x40: func_80031988 on the records at the words +0x378 and +0x37C; if f0F also lacks mask 2: func_80031824 on the record at the word +0x374, then func_80031988 on those at +0x380 and +0x384. */
void func_80107F58(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    if (!(arg0->f0F & 0x40)) {
        func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x378))); /* PS1-layout: a word over f378 and f37A */
        func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x37C))); /* PS1-layout: a word over f37C and f37E */
        if (!(arg0->f0F & 2)) {
            func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))); /* PS1-layout: a word over f374 and f376 */
            func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x380))); /* PS1-layout: a word over f380 and f382 */
            func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x384))); /* PS1-layout: a word over f385 and f387 */
        }
    }
}

/* Sets f330 = 0, advances the halfword at +0x36E by 0x40 (mod 0x1000), sets pos.y = func_80048E6C(rec) and f20 = pos.y << 16. */
void func_80107FE4(StgRec *rec) {
    s16 ground_height;

    rec->f330 = 0;
    *(u16 *)((u8 *)rec + 0x36E) = (u16) ((*(u16 *)((u8 *)rec + 0x36E) + 0x40) & 0xFFF); /* PS1-layout */
    ground_height = func_80048E6C((u8 *)rec);
    rec->pos.y = ground_height;
    rec->f20 = (u32) ground_height << 0x10;
}

/* Sets f330 = 0. Switch on state. 0: advances the halfword at +0x36E by 0x40 (mod 0x1000); when (f56 + it) & 0x3FF is 0, sets state = 1 and f32C = 0xF and continues into the code of 1. 1: decrements group f04 (group at +0x328); when it is negative, runs a loop of 2: gets a node from func_80031518 and, when non-null, sets f00 = 1, f02 = 9, f03 = 1, copies pos and fix from rec, sets f64 = (f56 + group f46, plus 0x800 on the second pass) & 0xFFF and calls func_8002FFC4(pos, fix, f64, 0x600, -0x7C0, 0); afterwards state = 0. Then, for every state, pos.y = func_80048E6C(rec) and f20 = pos.y << 16. */
void func_8010802C(StgRec *arg0) {
    StgGrp328 *grp;
    s16 i; /* matching: an s16 loop index (an s32 i changes six listing lines and shrinks the function by 12 bytes); asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 y;
    s32 ang;
    StgRec *fx;

    grp = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    arg0->f330 = 0;
    switch (arg0->state) {
    case 0:
        *(u16 *)((u8 *)arg0 + 0x36E) =  ((*(u16 *)((u8 *)arg0 + 0x36E) + 0x40) & 0xFFF); /* PS1-layout */
        if (((arg0->f56 + *(u16 *)((u8 *)arg0 + 0x36E)) & 0x3FF) == 0) { /* PS1-layout */
            arg0->state = 1;
            arg0->f32C = 0xF;
        case 1:
            grp->f04 = grp->f04 - 1; /* NEEDED: `grp->f04` is read again at each of its 2 uses, as the original does: a local for it changes 5 differing lines, size 420 -> 416 B */
            if (grp->f04 < 0) {
                i = 0;
                do {
                    fx = (StgRec *)func_80031518();
                    if (fx != NULL) {
                        fx->f00 = 1;
                        fx->f02 = 9;
                        fx->f03 = 1;
                        ((StgMove *)fx)->pos = ((StgMove *)arg0)->pos;
                        ((StgMove *)fx)->fix = ((StgMove *)arg0)->fix;
                        if (i != 0) {
                            ang = (u16)arg0->f56 + (u16)grp->f46 + 0x800;
                            fx->f64 = ang & 0xFFF; /* stored in each arm: one store after the join compiles with the value forwarded to the call (no lh reload) */
                        } else {
                            ang = (u16)arg0->f56 + (u16)grp->f46;
                            fx->f64 = ang & 0xFFF;
                        }
                        func_8002FFC4((s16 *)&((StgMove *)fx)->pos, (s32 *)&((StgMove *)fx)->fix, fx->f64, 0x600, -0x7C0, 0);
                    }
                    i = i + 1;
                } while (i < 2);
                arg0->state = 0;
            }
        }
        break;
    }
    y = func_80048E6C((u8 *)arg0);
    arg0->pos.y = y;
    arg0->f20 = (u32) y << 0x10;
}

/* Switch on state. 0: state = 1, f46 = -0x1E, f4E = 3; gets a node from func_80031618 and, when non-null, sets kind 5, f2 = 0x80, f3 = 0x41 and f38 = the position at +0x180; sets the byte at +0xFB to -1, f330 = 0, f32C = 0xA and f328 = (f328 & 0xFFFB) | 8; falls into 1. 1: decrements the halfword f32C; when it is negative: state = 2, clears mask 2 of f00, sets mask 4 of f0F, gets a node (kind 5, f2 = 0x80, f3 = 0x40, f38 = the position at +0x188), calls func_80047148(rec, +0x180) and, when f0F lacks mask 0x42, sets byte 8 of the record at the word +0x374 to 4; falls into 2. Otherwise calls func_8002FEA4(rec, 0, f46 * 16, 0), f46 += f4E, func_8004B414(rec) and returns. 2: if f0F lacks mask 0x40, only when f0F has mask 2 it calls func_80031824(rec) and func_80031988 on the records at the words +0x378 and +0x37C; if f0F has mask 0x40 it calls func_80031824(rec). */
void func_801081D0(StgRec *arg0) {
    u8 *g = (u8 *)arg0 + 0x328; /* PS1-layout: the sub-record at +0x328 as bytes (StgGrp328 f04 at +4, f4C at +0x4C, and the words at +0x50 and +0x54 past its end) */
    StgFx *fx;
    u16 t;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->f46 = -0x1E;
        arg0->f4E = 3;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f38 = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
        }
        *(s8 *)((u8 *)arg0 + 0xFB) = -1; /* PS1-layout: the top byte of fF8 */
        arg0->f330 = 0;
        arg0->f32C = 0xA;
        arg0->f328 = (arg0->f328 & 0xFFFB) | 8;
    case 1:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout: StgGrp328 f04 */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s16)t < 0) {
            arg0->state = 2;
            arg0->f00 &= 0xFD;
            arg0->f0F |= 4;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f38 = *(StgPos *)((u8 *)arg0 + 0x188); /* PS1-layout */
            }
            func_80047148(arg0, (u8 *)arg0 + 0x180); /* PS1-layout */
            if (!(arg0->f0F & 0x42)) {
                PS1_P(u8, *(u32 *)(g + 0x4C))[8] = 4; /* PS1-layout */
            }
        } else {
            func_8002FEA4((u8 *)arg0, 0, arg0->f46 * 16, 0);
            arg0->f46 = arg0->f46 + arg0->f4E;
            func_8004B414((u8 *)arg0);
            return;
        }
    case 2:
        if (!(arg0->f0F & 0x40)) {
            if (arg0->f0F & 2) {
                func_80031824((u8 *)arg0);
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x50))); /* PS1-layout */
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x54))); /* PS1-layout */
            }
        } else {
            func_80031824((u8 *)arg0);
        }
        break;
    }
}

/* Takes the masked address bits of f33C as a tick; does nothing when 0. With f33C mask 0x38000000: fB2 = f6E, f6E -= tick, then when f6E <= 0 plays sound 0xA2, sets f09 = 1, clears the state/f0B halfword and mask 2 of f328; otherwise plays 0xA0; f15E = 0x7FFF either way. Without that mask plays sound 0xA3. Returns 1. */
s32 func_801083E4(StgRec *arg0) {
    u32 n = arg0->f33C;
    u32 m = n & PSX_TAG_ADDR_MASK;
    s16 id;
    StgPos *p;

    if (m != 0) {
        if (n & 0x38000000) {
            arg0->fB2 = arg0->f6E;
            arg0->f6E -= m;
            if ((s16) arg0->f6E <= 0) {
                id = 0xA2;
                p = &arg0->pos;
                arg0->f09 = 1;
                ((StgStateHw *)arg0)->state_f0B = 0;
                arg0->f328 &= 0xFFFD;
            } else {
                id = 0xA0;
                p = &arg0->pos;
            }
            func_8001A050(id, p);
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_80114CB0[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): copies 8 bytes from +0x14 to +0x2C, the words
 * f1C..f28 to f34..f40 and 8 bytes from +0x54 to +0x5C (previous-frame copies), sets f15E to 0x4210 and a random halfword at
 * f1DA, sets f00 bit 1 when f03 is 2 and f08 is not 0, runs D_80114CB0[f08]; for f03 2 and f08 not 0 it plays the sounds 0x190
 * and 0x191 as the signed byte at +0x64 leaves and re-enters zero (the byte at +0x67 remembers which), clears f00 bit 1 when
 * f15E has bit 0x8000 and the byte at +0x66 is 0, and sets f15E to 0x7FFF when the tail word +0x350 has an address in it;
 * clears that tail word. */
void func_80108498(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    s8 *snd;
    u8 *tail;

    *(Bytes8U *)((u8 *)obj + 0x2C) = *(Bytes8U *)((u8 *)obj + 0x14); /* PS1-layout */
    obj->f34 = (u32)obj->f1C;
    ((StgMove *)obj)->fix2.y = obj->f20;
    ((StgMove *)obj)->fix2.z = obj->f24;
    obj->f40 = obj->f28;
    *(Bytes8U *)((u8 *)obj + 0x5C) = *(Bytes8U *)((u8 *)obj + 0x54); /* PS1-layout */
    obj->f15E = 0x4210;
    tail = (u8 *)obj + 0x348; /* PS1-layout: tail view at +0x348, word at tail +8 */
    obj->f1DA = rand();
    snd = (s8 *)obj + 0x64; /* PS1-layout: byte view at +0x64 */
    if (obj->f03 == 2 && obj->f08 != 0) { /* f08 is read three times: cached in a local it gives 27 differing lines, size 472 -> 464 B */
        obj->f00 |= 2;
    }
    PS1_FN(StgFn, D_80114CB0[obj->f08])(obj);
    if (obj->f03 == 2) {
        if (obj->f08 != 0) {
            if (snd[3] != 0 && snd[0] == 0) { /* PS1-layout */
                func_8001A050(0x190, &((StgMove *)obj)->pos);
                snd[3] = 0; /* PS1-layout */
            }
            if (snd[3] == 0 && snd[0] > 0) { /* PS1-layout */
                func_8001A050(0x191, &((StgMove *)obj)->pos);
                snd[3] = 1; /* PS1-layout */
            }
            if ((*(s16 *)&obj->f15E & 0x8000) && (snd[2] == 0)) { /* PS1-layout; the signed halfword read (lh) */
                obj->f00 &= 0xFD;
            }
        }
        if (obj->f03 == 2 && (*(u32 *)(tail + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout */
            obj->f15E = 0x7FFF;
        }
    }
    *(u32 *)(tail + 8) = 0; /* PS1-layout */
}

extern u32 D_80098844;
extern u8 D_80114CA4[];
void func_80108808(StgRec *);
void func_8003354C(u8 *);
/* Calls func_8003354C, sets bit 1 of f00, calls func_8002F9C4(actor, 0), sets the words f158/f15C and f78 (address of D_80114CA4), and sets
 * the life f6E/fB0/fB2 from byte 8 of the D_80098844[f02] entry shifted left 4 (bytes 0xA and 0xB of the entry go to +0x73 and +0xC8). If
 * f03 is 0 it sets f08 = 1, f44 = 0x50, fAC = 1; otherwise f08 = 3, f44 = 0x1E0, fAC = 0. It then calls func_800322A8(actor, fAC, 0) and
 * func_80108808(actor). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80108670(StgRec *actor) {
    u8 *rec;
    s32 h;
    u32 tblB;

    func_8003354C((u8 *)actor);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, 0);
    actor->f158 = 0x01000100;
    *(u32 *)((u8 *)actor + 0x15C) = 0x100; /* PS1-layout */
    actor->f78 = (s32)PS1_A(D_80114CA4);
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    *(u32 *)&actor->f70 = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x74) = 0; /* PS1-layout */
    *((u8 *)actor + 0x386) = 0; /* PS1-layout */
    *((u8 *)actor + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA]; /* PS1-layout */
    tblB = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB]; /* codegen: loaded ahead of the stores that follow, as the object does */
    actor->f1DC = 0;
    actor->f1D8 = 0;
    actor->f1DD = 0x1E;
    *((u8 *)actor + 0x67) = 0; /* PS1-layout */
    actor->fCA = 0;
    *(s16 *)((u8 *)actor + 0xC8) = tblB; /* PS1-layout */
    func_80036478((u8 *)actor + 0x368, 5, -0x60); /* PS1-layout */
    h = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    rec = (u8 *)actor + 0x348; /* PS1-layout */
    actor->f6E = h;
    actor->fB0 = h;
    actor->fB2 = h;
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
    *(s32 *)(rec + 8) = 0; /* PS1-layout */
    func_80108808(actor);
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80108670);
#endif

s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
extern u32 D_80114CC0[];
void func_8010AC80(StgRec *arg0);

/* Per-frame update. Clears mask 8 of fCA and sets it when func_8003648C(+0x368, rec) is non-zero; decrements f1DD and f1D8 when non-zero. The tick is the masked address bits of the word over f350 and f352. With a tick: f1DC += 1 when f09 is 1, fB2 = f6E, f6E -= tick, f1D8 += tick. If f6E <= 0: f09 = 7, clears mask 2 of fCA. Else f15E = 0x7FFF and, when (fCA lacks mask 0x10 and f1D8 has reached descriptor byte [9] of D_80098844[f02]) or the word has mask 0x20000000: unless f09 is 5, plays sound 0xA2, f09 = 6, f56 = func_80031F84(pos, +0x358, f56, 0) + 0x800 (mod 0x1000), f44 = 0xC0, f46 = -0xC0, and sets state 0 / fAC 8 or state 1 / fAC 0xA by whether the upper halfword of the result is 0, each followed by func_800322A8(rec, fAC, 0). Else plays sound 0xA0; with f1DD non-zero, f1DC == 2 and f09 not 5 it sets f09 = 5, state 0, fAC 6, func_800322A8(rec, 6, 0) and mask 0x40 of fCA; with f1DD zero it sets f1DD = 0x1E, f1DC = 0 and, when func_80031DCC against the player returns 0 and f09 is not 8, f09 = 6, state 4, aims with func_80031BEC, fAC = 0xD and calls func_800322A8. With no tick, when f09 is not 2, 3, 4, 5 or 8 and fCA lacks mask 0x10: decrements the byte at +0x386 when non-zero; with fCA mask 8 it chooses f09 and state (1/0, 3/0, 3/5, 0/6, 4) from f80, f03 and the func_80031DCC test and may call func_800322A8; without fCA mask 8, when f09 is 0 and state is 6 it sets f44 = 0x50, state 0, f0F = 0, f385 = 0x78, clears the byte at +0x384 and clears mask 0x81 of fCA. Then calls D_80114CC0[f09](rec); plays sound 0x159 (fA6 mask 4) or 0x15A (mask 8); calls func_8010AC80(rec) unless f09 is 5, 6 or 7; calls func_800341BC on the sub-record at +0x348 with arguments that depend on f03 (2) and f00 mask 2; with fCA mask 2 it does two more func_800341BC calls at positions from ApplyMatrix of the matrices at +0x228 and +0x268; and calls func_8002C8CC(rec, 0xA0, 0x200, 0) when f03 is not 2 and f00 has mask 2. */
void func_80108808(StgRec *arg0) {
    SVECTOR sv;
    VECTOR out;
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout */
    u8 *c4 = (u8 *)arg0 + 0xC4; /* PS1-layout: c4[6] is fCA and sub + 0x3A is f382; the original reaches them through these pointers in some arms and by name in others (same bytes), and the register choice follows */
    u8 *cnt = (u8 *)arg0 + 0x1D8; /* PS1-layout: f1D8, f1DC, f1DD in the hit arm */
    u8 *p64 = (u8 *)arg0 + 0x64; /* PS1-layout: three bytes cleared as p64[0..2] and the byte at +0x66 read through it */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 dmg;
    s32 r;
    u8 a6; /* matching form: an unsigned byte copy of the signed fA6 (lbu, not lb); a word local changes one instruction byte */

    arg0->fCA &= 0xF7;
    if (func_8003648C((u8 *)arg0 + 0x368, (u8 *)arg0) != 0) { /* PS1-layout */
        arg0->fCA |= 8;
    }
    if (arg0->f1DD != 0) {
        arg0->f1DD--;
    }
    if ((u16)arg0->f1D8 != 0) {
        arg0->f1D8--;
    }
    dmg = *(u32 *)((u8 *)arg0 + 0x350) /* PS1-layout: a word over f350 and f352 */ & PSX_TAG_ADDR_MASK;
    if (dmg != 0) {
        if (arg0->f09 == 1) {
            arg0->f1DC++;
        }
        arg0->fB2 = arg0->f6E;
        arg0->f6E = (u16)arg0->f6E - dmg;
        arg0->f1D8 = (u16)arg0->f1D8 + dmg;
        if (arg0->f6E <= 0) {
            arg0->f09 = 7;
            arg0->fCA &= 0xFD;
        } else {
            arg0->f15E = 0x7FFF;
            if ((!(arg0->fCA & 0x10) && (u16)arg0->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9]) || (*(u32 *)((u8 *)arg0 + 0x350) /* PS1-layout: a word over f350 and f352 */ & 0x20000000)) {
                if (arg0->f09 != 5) {
                    func_8001A050(0xA2, &arg0->pos);
                    c4[6] = (c4[6] | 0x10) & 0xDF; /* PS1-layout */
                    *(s16 *)cnt = 0; /* PS1-layout */
                    cnt[4] = 0; /* PS1-layout */
                    cnt[5] = 0x1E; /* PS1-layout */
                    arg0->f09 = 6;
                    r = func_80031F84(&arg0->pos, sub + 0x10 /* PS1-layout */, arg0->f56, 0);
                    arg0->f44 = 0xC0;
                    arg0->f46 = -0xC0;
                    c4[6] &= 0xFD; /* PS1-layout */
                    arg0->f56 = (r + 0x800) & 0xFFF;
                    if ((r & 0xFFFF0000) == 0) {
                        arg0->state = 0;
                        arg0->fAC = 8;
                        func_800322A8((u8 *)arg0, 8, 0);
                    } else {
                        arg0->state = 1;
                        arg0->fAC = 0xA;
                        func_800322A8((u8 *)arg0, 0xA, 0);
                    }
                }
            } else {
                func_8001A050(0xA0, &arg0->pos);
                if (arg0->f1DD != 0) {
                    if (arg0->f1DC == 2 && arg0->f09 != 5) {
                        arg0->f09 = 5;
                        arg0->state = 0;
                        arg0->fAC = 6;
                        func_800322A8((u8 *)arg0, 6, 0);
                        arg0->fCA |= 0x40;
                    }
                } else {
                    arg0->f1DD = 0x1E;
                    arg0->f1DC = 0;
                    if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C) /* PS1-layout */, arg0->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && arg0->f09 != 8) {
                        arg0->f09 = 6;
                        arg0->state = 4;
                        func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f382);
                        arg0->fAC = 0xD;
                        func_800322A8((u8 *)arg0, 0xD, 0);
                    }
                }
            }
        }
    } else {
        if (arg0->f09 != 2 && arg0->f09 != 3 && arg0->f09 != 4 && arg0->f09 != 5 && !(arg0->fCA & 0x10) && arg0->f09 != 8) {
            if (*(s8 *)arg0->pad386 /* PS1-layout: the byte at +0x386, no named field */ != 0) {
                (*(s8 *)arg0->pad386 /* PS1-layout: the byte at +0x386, no named field */)--;
            }
            if (arg0->fCA & 8) {
                if (arg0->f09 != 1) {
                    if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C) /* PS1-layout */, arg0->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        if ((u32)arg0->f80 > 0x80000) {
                            arg0->f09 = 1;
                            arg0->state = 0;
                        } else if ((u32)arg0->f80 <= 0x1E847 && *(s8 *)arg0->pad386 /* PS1-layout: the byte at +0x386, no named field */ == 0) {
                            if (arg0->f03 != 2) {
                                arg0->f09 = 3;
                                arg0->state = 0;
                            } else {
                                arg0->f09 = 3;
                                arg0->state = 5;
                                p64[2] = 0; /* PS1-layout */
                                p64[1] = 0; /* PS1-layout */
                                p64[0] = 0; /* PS1-layout */
                            }
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        } else {
                            arg0->f09 = 0;
                            arg0->state = 6;
                            if (!(c4[6] & 0x80)) { /* PS1-layout */
                                c4[7] = 0; /* PS1-layout */
                                c4[6] |= 0x80; /* PS1-layout */
                            }
                            *(s16 *)(sub + 0x3A) = 0x10; /* PS1-layout */
                            if (arg0->f03 != 2 && !(c4[6] & 1)) { /* PS1-layout */
                                arg0->f09 = 4;
                                arg0->fAC = 5;
                                c4[6] = (c4[6] | 3) & 0x7F; /* PS1-layout */
                                func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                            }
                        }
                    } else {
                        arg0->f09 = 0;
                        arg0->state = 6;
                        if (!(arg0->fCA & 0x80)) {
                            arg0->padCB[0] = 0;
                            arg0->fCA |= 0x80;
                        }
                        arg0->f382 = 0x10;
                        if ((u32)arg0->f80 <= 0x1E847 && *(s8 *)arg0->pad386 /* PS1-layout: the byte at +0x386, no named field */ == 0) {
                            if (arg0->f03 != 2) {
                                arg0->f09 = 3;
                                arg0->state = 0;
                            } else {
                                arg0->f09 = 3;
                                arg0->state = 5;
                                p64[2] = 0; /* PS1-layout */
                                p64[1] = 0; /* PS1-layout */
                                p64[0] = 0; /* PS1-layout */
                            }
                            c4[6] &= 0x7F; /* PS1-layout */
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        }
                    }
                }
                if ((*(u32 *)((u8 *)arg0 + 8) /* PS1-layout: a word over the bytes f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)arg0->fAC != 1) {
                    arg0->fAC = 1;
                    func_800322A8((u8 *)arg0, 1, 0);
                }
            } else {
                if (arg0->f09 == 0) {
                    if (arg0->state == 6) {
                        arg0->f44 = 0x50;
                        arg0->state = 0;
                        arg0->f0F = 0;
                        arg0->f385 = 0x78;
                        arg0->pad384[0] = 0;
                        arg0->fCA &= 0x7E;
                    }
                }
            }
        }
    }
    PS1_FN(StgFn, D_80114CC0[arg0->f09])(arg0);
    a6 = arg0->fA6;
    if (a6 & 4) {
        func_8001A050(0x159, &arg0->pos);
    } else if (a6 & 8) {
        func_8001A050(0x15A, &arg0->pos);
    }
    if (arg0->f09 != 5 && arg0->f09 != 6 && arg0->f09 != 7) {
        func_8010AC80(arg0);
    }
    if (arg0->f03 == 2) {
        if (((s16)arg0->f15E & 0x8000) && *(s8 *)(p64 + 2) /* PS1-layout: the byte at +0x66 */ == 0) {
            arg0->f00 &= 0xFD;
        }
        if (!(arg0->f00 & 2)) { /* the copy and the call are written in each arm (the original has both): a shared copy with the last argument chosen by the test is another sequence */
            *(SVECTOR *)sub = arg0->f180[0]; /* PS1-layout */
            func_800341BC(sub, 0x50, 0, 0x8000, arg0->f01, sub + 8 /* PS1-layout */, *(s8 *)((u8 *)arg0 + 0x73) /* PS1-layout: a byte inside f70 */ | 0x04080000, 0x800000, 0x80);
        } else {
            *(SVECTOR *)sub = arg0->f180[0]; /* PS1-layout */
            func_800341BC(sub, 0x50, 0, 0x8000, arg0->f01, sub + 8 /* PS1-layout */, *(s8 *)((u8 *)arg0 + 0x73) /* PS1-layout: a byte inside f70 */ | 0x04080000, 0x800000, 0);
        }
    } else {
        *(SVECTOR *)sub = arg0->f180[0]; /* PS1-layout */
        func_800341BC(sub, 0x50, 0, 0x8000, arg0->f01, sub + 8 /* PS1-layout */, *(s8 *)((u8 *)arg0 + 0x73) /* PS1-layout: a byte inside f70 */ | 0x04080000, 0x800000, 0);
    }
    if (c4[6] & 2) { /* PS1-layout */
        sv.vy = 0x4D0;
        sv.vx = 0;
        sv.vz = -0x20;
        ApplyMatrix((MATRIX *)((u8 *)arg0 + 0x228) /* PS1-layout */, &sv, &out);
        ((StgPos *)sub)->x = *(u16 *)((u8 *)arg0 + 0x190) /* PS1-layout */ + out.vx;
        ((StgPos *)sub)->y = *(u16 *)((u8 *)arg0 + 0x192) /* PS1-layout */ + out.vy;
        ((StgPos *)sub)->z = *(u16 *)((u8 *)arg0 + 0x194) /* PS1-layout */ + out.vz;
        func_800341BC(sub, 0x28, 0, 0x8000, arg0->f01, sub + 0x18 /* PS1-layout */, *(u16 *)(c4 + 4) /* PS1-layout: the halfword at +0xC8 */ | 0x05080000, 0, 0x80);
        ApplyMatrix((MATRIX *)((u8 *)arg0 + 0x268) /* PS1-layout */, &sv, &out);
        ((StgPos *)sub)->x = *(u16 *)((u8 *)arg0 + 0x1A0) /* PS1-layout */ + out.vx;
        ((StgPos *)sub)->y = *(u16 *)((u8 *)arg0 + 0x1A2) /* PS1-layout */ + out.vy;
        ((StgPos *)sub)->z = *(u16 *)((u8 *)arg0 + 0x1A4) /* PS1-layout */ + out.vz;
        func_800341BC(sub, 0x28, 0, 0x8000, arg0->f01, sub + 0x18 /* PS1-layout */, *(u16 *)(c4 + 4) /* PS1-layout: the halfword at +0xC8 */ | 0x05080000, 0, 0x80);
    }
    if (arg0->f03 != 2 && (arg0->f00 & 2)) {
        func_8002C8CC((u8 *)arg0, 0xA0, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010911C(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* If f80 (unsigned) <= 0x80000 or the halfword Game_stage is 0x21D: f08 = 1, f09 = 5, state = 0, fAC = 6, func_800322A8(rec, 6, 0), sets mask 0x40 of fCA; else calls func_80032488(rec). If f03 is 2: f15E = -0x8000 and clears the bytes at +0x64 to +0x66. */
void func_8010913C(StgRec *rec) {
    u8 *channels;

    void func_800322A8(u8 *rec, s32 animation_index, s32 frame_index);

    channels = (u8 *)rec + 0x64; /* PS1-layout */
    if (((u32)rec->f80 <= 0x80000U) || (*(u16 *)Game_stage == 0x21D)) {
        rec->f08 = 1;
        rec->f09 = 5;
        rec->state = 0;
        rec->fAC = 6;
        func_800322A8((u8 *)rec, 6, 0);
        rec->fCA |= 0x40;
    } else {
        func_80032488(rec);
    }
    if (rec->f03 == 2) {
        *(s16 *)&rec->f15E = -0x8000;
        channels[2] = 0; /* PS1-layout: record +0x66: the byte at the start of f66 */
        channels[1] = 0; /* PS1-layout: record +0x65: a byte inside f64 */
        channels[0] = 0; /* PS1-layout: record +0x64: the byte at the start of f64 */
    }
}

extern u32 D_80114CE4[];

/* Colour-fade step of a stage object: runs the state handler D_80114CE4[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void func_801091F8(StgRec *obj) {
    u8 *chan = (u8 *)obj + 0x64; /* PS1-layout: the three colour bytes at +0x64..+0x66 */
    s32 level;
    s32 red, green, blue;

    PS1_FN(StgFn, D_80114CE4[obj->state])(obj);
    if (obj->f03 == 2) {
        /* PS1-layout: c[0], c[1] and c[2] are the bytes at +0x64, +0x65 and +0x66 */
        red = chan[0] & 0x1F; /* PS1-layout */
        green = chan[1] & 0x1F; /* PS1-layout */
        blue = chan[2] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan[0] = chan[0] - 4; /* PS1-layout */
        chan[1] = chan[1] - 4; /* PS1-layout */
        if ((s8)chan[0] < 0) { /* PS1-layout */
            chan[0] = 0; /* PS1-layout */
            chan[1] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            /* PS1-layout: c[2] is the byte at +0x66 */
            level = chan[2] - 1; /* PS1-layout */
            chan[2] = level; /* PS1-layout */
            if ((s8)level < 0) {
                chan[2] = 0; /* PS1-layout */
            }
        }
    }
}

/* If fC4 has mask 0xF00: f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE when f56 is above f380 and 0xD otherwise, func_800322A8(rec, fAC, 0), func_801095C0(rec), return. Otherwise calls func_8002FEA4(rec, f44, 0, 0). If f385 is non-zero it only decrements it. Else, when fA6 is 1: if f1DA lacks mask 1, adds 1 to the byte at +0x384 when f0F is 0, and when that byte is not 1 sets f385 = 0x78, f0F = 0 and returns. Then state = 3, f0D = -0x80, f0E = 0, f0F = 3, copies pos to +0x378, f385 = 0xA, clears the byte at +0x384 and f380 = f56. */
void func_801092E4(StgRec *arg0) {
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
        func_801095C0((StgRec *)arg0);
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

/* Turns f56 by 0x40 per call. When f0E is 0 it steps down (f56 - 0x40) and counts as arrived when f56 equals (f380 - 0x400) & 0xFFF; otherwise it steps up and counts as arrived at (f380 + 0x400) & 0xFFF. On arrival state = 2 and f385 = 5 with f56 left unchanged. Finally f56 &= 0xFFF. */
void func_8010944C(StgRec *h) {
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

/* Decrements the byte f385; when its low byte reaches 0: f44 = 0x50, f385 = 0x78, state = 0, fAC = 1, clears mask 1 of fCA and calls func_800322A8(rec, 1, 0). */
void func_801094D4(StgRec *arg0) {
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

/* state = 1, f385 = 0xA. If f1DA has mask 1: f0E = 0, fAC = 0xD; else f0E = 1, fAC = 0xE. Then func_800322A8(rec, fAC, 0). */
void func_80109538(StgRec *arg0) {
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

/* If f385 is 0, sets state = 1; otherwise decrements f385. */
void func_80109590(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

/* When f56 equals f380: f44 = 0x50, state = 0, f0F = 0, clears the byte at +0x384, fAC = 1, clears mask 1 of fCA and calls func_800322A8(rec, 1, 0). Otherwise f56 moves by 0x80 towards f380 (up when f380 >= f56, else down). Finally f56 &= 0xFFF. */
void func_801095C0(StgRec *h) {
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

/* Turns f56 toward the player position D_800B51C4 (func_80031BEC) and moves with func_8002FEA4. When f03 is 2, f09 is 0 and the state is 6 it
 * does so for up to 0xB4 calls (counter in padCB[0]); after that it clears the counter and the state, sets f09 to 1 and clears mask 0x80 of fCA.
 * In every other case it does one turn and move per call. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010965C(StgRec *rec) {
    u8 *sub = (u8 *)rec + 0x348; /* PS1-layout */

    if (rec->f03 == 2 && (*(u32 *)((u8 *)rec + 0x08) /* PS1-layout */ & 0xFFFF00) == 0x60000) {
        if (rec->padCB[0] < 0xB4U) {
            rec->f56 = (s16)(((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, rec->f382)) & 0xFFF);
            func_8002FEA4((u8 *)rec, (s32)rec->f44, 0, 0);
            rec->padCB[0]++;
            return;
        }
        rec->padCB[0] = 0;
        rec->f09 = 1;
        rec->state = 0;
        rec->fCA &= 0x7F;
        return;
    }
    rec->f56 = (s16)(((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, ((StgTail348 *)sub)->u38.h.f382)) & 0xFFF);
    func_8002FEA4((u8 *)rec, (s32)rec->f44, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_8010965C);
#endif

/* An object-loop step: runs the record's per-state handler D_80114D00[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py). */
void func_80109768(StgRec *obj) {
    u8 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, D_80114D00[obj->state])(obj);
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

/* fAC = 0 with func_800322A8(rec, 0, 0), f385 = 0xA, f1DE = 0x5A, state = 1, f387 = 1. */
void func_80109878(StgRec *arg0) {
    arg0->fAC = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f385 = 0xA;
    arg0->f1DE = 0x5A;
    arg0->state = 1;
    arg0->f387 = 1;
}

/* Sets f387 = 1. While f385 is non-zero: decrements it, f56 = (f56 + func_80031BEC(pos, the player pos, f56, 0x80)) & 0xFFF, return. When it is 0: fAC = 2 with func_800322A8(rec, 2, 0); if f03 is 2, f387 = 7 and the bytes at +0x64 to +0x66 are cleared; f44 = 0x1E0, state = 2, f382 = 0x10. */
void func_801098C8(StgRec *arg0) {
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

/* When func_80031DCC(the point at +0x1C, f56, 0x400, D_800B51CC, D_800B5206[0], 0x400) returns 0 or f1DE is 0: if f03 is 2 and f1DE is 0 it sets f09 = 5, state = 0, fAC = 6, calls func_800322A8(rec, 6, 0), sets mask 0x40 of fCA and returns; otherwise state = 3, f385 = 0x14, clears the byte at +0xCB, sets mask 0x80 of fCA and calls func_80109B00(rec). Otherwise decrements f1DE and, when f80 (unsigned) <= 0x1387F: fAC = 4, f09 = 2, sets mask 2 of fCA, calls func_800322A8(rec, fAC, 0), plays sound 0x15B, sets the halfword at +0xC8 to descriptor byte [0xC] of D_80098844[f02] and calls func_80109C28(rec); else calls func_8010965C(rec). */
void func_80109990(StgRec *arg0) {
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
        func_80109B00(arg0);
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
        func_80109C28(arg0);
        return;
    }
    func_8010965C(arg0);
}

/* If fC4 has mask 0xF00: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) & 0xFFF, fAC = 0xE when f380 is below f56 and 0xD otherwise, func_800322A8(rec, fAC, 0), func_801095C0(rec), return. Else if f385 is non-zero: func_8002FEA4(rec, f44, 0, 0), decrements f385, return. Else if fA6 is not 1: func_8002FEA4(rec, f44, 0, 0), return. Else f09 = 0 and f44 = 0x50. */
void func_80109B00(StgRec *arg0) {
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
        func_801095C0((void *)arg0); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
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

/* If f385 is non-zero decrements it; otherwise f09 = 0 and f44 = 0x50. */
void func_80109BF4(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

/* Updates the packed tint when f03 is 2 and handles the fA7 == -1
 * completion marker by selecting a handler or changing group flags and
 * timers. The actor identity and non-colour group fields are unknown. */
#ifdef NON_MATCHING
void func_80109C28(StgRec *obj) {
    u8 *channels = (u8 *)obj + 0x64;    /* PS1-layout */
    u8 *grp = (u8 *)obj + 0x348;    /* PS1-layout */
    u8 *flags = (u8 *)obj + 0xC4;   /* PS1-layout */
    u32 red, green, blue, tint;

    if (obj->fA6 == 0) {
        obj->f382 = 0x20;
        func_8010965C(obj);
    }
    if (obj->f03 == 2) {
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
    if (obj->fA7 == -1) {
        if (obj->f03 != 2) {
            flags[6] &= 0xFD; /* PS1-layout */
            obj->f44 = 0x50;
            obj->f09 = 0;
            *(s16 *)(grp + 0x3A) = 0x10; /* PS1-layout */
            grp[0x3E] = 0x3C; /* PS1-layout */
            flags[6] |= 0x80; /* PS1-layout */
            flags[7] = 0; /* PS1-layout */
        } else {
            obj->f09 = 8;
            obj->state = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109C28);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_80114D14 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80109D7C(StgRec *obj) {
    PS1_FN(StgFn, D_80114D14[obj->state])(obj);
}

/* Steps f56 towards the player: f56 = (f56 + func_80031BEC(pos, the player pos, f56, f382)) & 0xFFF. When that step is 0 (as a halfword): fAC = 3, sets mask 2 of fCA, calls func_800322A8(rec, fAC, 0), reads descriptor byte [0xB] of D_80098844[f02], sets state = 1 and stores the byte in the halfword at +0xC8. */
void func_80109DB8(StgRec *arg0) {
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

/* Sets state = 2 when fA6 is 2. */
void func_80109E60(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

/* f395 += 8; sets state = 3 when fA6 is 1. */
void func_80109E7C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

/* f395 -= 8; once f395 is below 0x21: state = 4 and clears mask 2 of fCA. */
void func_80109EA4(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

/* When fA7 is -1: the byte at +0x386 = 0x3C; if f03 is not 2 then f09 = 0 and state = 6, else f09 = 8 and state = 0. If the byte at +0xCA has mask 0x80 the byte at +0xCB = 0 (and the mask is set again in +0xCA). Then the halfword at +0x382 = 0x10, fAC = 1 and func_800322A8(rec, 1, 0). */
void func_80109EDC(StgRec *arg0) {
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
 * from the three bytes at +0x64. The actor identity is unknown. */
#ifdef NON_MATCHING
void func_80109F78(StgRec *obj) {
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
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109F78);
#endif

/* Turns toward the player with limit f382 and advances the packed
 * tint from the bytes at +0x64. The fA7 == -1 marker resets state;
 * the actor identity is unknown. */
#ifdef NON_MATCHING
void func_8010A040(StgRec *obj) {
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
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_8010A040);
#endif

/* f56 = (f56 + func_80031BEC(pos, D_800B51C4, f56, f382)) & 0xFFF. When fA7 is -1: f09 = 1 and state = 0. When f03 is 2: packs the low 5 bits of the bytes at +0x64, +0x65 and +0x66 into f15E (the +0x64 byte | the +0x65 byte << 5 | the +0x66 byte << 10), then the bytes at +0x64 and +0x65 -= 4; if the +0x64 byte went negative as a signed byte, both bytes = 0 and f15E gets mask 0x8000. While f15E (as a halfword) is negative, the byte at +0x66 -= 1, clamped to 0 when it goes negative. */
void func_8010A12C(StgRec *r) {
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
        c1 = c0 + 1; /* PS1-layout: c1 points at the second byte of f64 */
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | ((u32)b << 5) | ((u32)c << 10);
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

/* The same function as st09's func_8010CAB4 (identical asm: tools/families.py). */
/* Dispatches the state, advances the three tint channels and updates
 * movement, collision and ground height. Height and collision checks select
 * animations or ground placement; the actor identity is unknown. */
void func_8010A238(StgRec *rec) {
    s32 ground_height;
    u8 *blk;
    s8 blue; /* kept s8: s32 changes 23 lines (484 -> 480 bytes) */
    s32 next_blue;

    blk = (u8 *)rec + 0xC4; /* PS1-layout: the block at 0xC4 (word, then flags at +6) */
    PS1_FN(StgFn, D_80114D30[rec->state])(rec);
    if (rec->f03 == 2) {
        blue = *(s8 *)((u8 *)rec + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (blue == 0) {
            *(s16 *)((u8 *)rec + 0x15E) = -0x8000; /* PS1-layout */
            *((u8 *)rec + 0x66) = 0; /* PS1-layout */
            *((u8 *)rec + 0x65) = 0; /* PS1-layout */
            *((u8 *)rec + 0x64) = 0; /* PS1-layout */
        } else {
            rec->f15E = (*((u8 *)rec + 0x64) & 0x1F) | ((*((u8 *)rec + 0x65) & 0x1F) << 5) | ((blue & 0x1F) << 0xA); /* PS1-layout */
            *((u8 *)rec + 0x64) = *((u8 *)rec + 0x64) - 4; /* PS1-layout */
            *((u8 *)rec + 0x65) = *((u8 *)rec + 0x65) - 4; /* PS1-layout */
            if (*(s8 *)((u8 *)rec + 0x64) < 0) { /* PS1-layout */
                *((u8 *)rec + 0x64) = 0; /* PS1-layout */
                *((u8 *)rec + 0x65) = 0; /* PS1-layout */
                rec->f15E = rec->f15E | 0x8000;
            }
            if ((s16)rec->f15E & 0x8000) { /* kept as a reread: a cached local changes 26 lines (484 -> 480 bytes) */
                next_blue = *((u8 *)rec + 0x66) - 1; /* PS1-layout */
                *((u8 *)rec + 0x66) = next_blue; /* PS1-layout */
                if ((s8)next_blue < 0) {
                    *((u8 *)rec + 0x66) = 0; /* PS1-layout */
                }
            }
        }
    }
    func_80032488(rec);
    *(s32 *)blk = func_8004B414((u8 *)rec);
    ground_height = func_80048E6C((u8 *)rec);
    if (!(blk[6] & 0x40)) { /* PS1-layout */
        if ((ground_height - *(s16 *)((u8 *)rec + 0x2E)) >= 0x10) { /* PS1-layout: halfword at 0x2E */
            if (rec->f09 != 5) {
                rec->f09 = 5;
                rec->state = 0;
                rec->fAC = 6;
                func_800322A8((u8 *)rec, 6, 0);
            }
        } else {
            if (rec->f09 == 5) {
                if (rec->state != 2) {
                    rec->state = 2;
                    rec->fAC = 7;
                    func_800322A8((u8 *)rec, 7, 0);
                    rec->f74 = 0;
                }
            }
            rec->pos.y = ground_height;
            rec->f20 = (s32)((u32)ground_height << 0x10);
        }
    }
}

/* When fA6 is 1: f46 = -0x200, state = 1, f74 = 1 and func_8001A050(0x15F, pos). */
void func_8010A41C(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

/* func_8002FEA4(rec, f44, f46, 0), then f46 += f4E. Once f46 is >= 0: if f1DC is 2, f56 = (f56 + func_80031BEC(pos, D_800B51C4, f56, 0x10)) & 0xFFF; clears mask 0x40 of fCA. */
void func_8010A464(StgRec *rec) {
    s16 vertical_velocity;

    func_8002FEA4((u8 *)rec, rec->f44, rec->f46, 0); /* NEEDED (formlint): reread rec->f46 x2 cached in a new local of the field's own type: 27 differing lines, size 156 -> 164 B. */
    vertical_velocity = rec->f46 + rec->f4E;
    rec->f46 = vertical_velocity;
    if (vertical_velocity >= 0) {
        if (rec->f1DC == 2) {
            rec->f56 = (s16)(((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x10)) & 0xFFF);
        }
        rec->fCA &= 0xBF;
    }
}

/* When fA7 is -1: fAC = 1 with func_800322A8(rec, 1, 0), f44 = 0x50, f09 = 0, state = 0, f0F = 0, f385 = 0x78, the byte at +0x384 = 0 and fCA &= 0xFC. */
void func_8010A500(StgRec *arg0) {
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
