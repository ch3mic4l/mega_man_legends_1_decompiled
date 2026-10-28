#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "psyq/libgpu.h"
s32 func_8003648C(void *, u8 *);
void func_80109E1C(StgRec *arg0);
void func_8010F888(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
extern u8 D_801144F4[];
extern u8 D_80114634[];
extern u8 D_80114694[];
extern u8 D_80114754[];
extern u8 D_801147D4[];
extern u8 D_8011485C[];
void func_801001E8(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114FB8[];
extern u8 D_800989F8[];
void func_801003F4(void);
void func_801004B4(StgRec *arg0);
void func_801004E4(StgRec *arg0);
extern u32 D_80115088[];
void func_80100748(StgRec *arg0);
void func_80100C94(StgHdlRec *h);
extern u32 D_80115244[];
void func_80100CC4(StgRec *arg0);
void func_801010A0(StgHdlRec *h);
void func_801010A8(StgHdlRec *h);
extern u32 D_80115414[];
void func_80101198(ObjHdr *arg0);
extern u32 D_801154B0[];
void func_80101C28(ObjHdr *arg0);
extern u32 D_801154E0[];
void func_80101EB4(ObjHdr *arg0);
extern u32 D_80115500[];
void func_80101EF0(StgFx *arg0);
void func_801023C4(StgRec *arg0);
extern u32 D_80115524[];
void func_80102DB4(StgFx *arg0);
extern u32 D_80115530[];
void func_80102E88(StgRec *arg0);
void func_80102EC4(StgRec *arg0);
void func_801032A4(StgFx *arg0);
void func_801032E0(StgFx *arg0);
extern u32 D_80115544[];
void func_8010343C(StgFx *h);
void func_801035DC(StgRec *arg0);
void func_801035E4(StgFx *h);
void func_80103604(StgFx *arg0);
void func_801037E8(u8 *arg0);
void func_80103808(StgRec *arg0);
void func_80103D84(u8 *arg0);
void func_801047EC(StgRec *arg0);
extern u32 D_801159E0[];
void func_80104EDC(ObjHdr *arg0);
void func_801052F0(StgRec *arg0);
extern u32 D_80115A58[];
void func_801053B4(ObjHdr *arg0);
void func_8010583C(StgRec *arg0);
extern u32 D_80115A74[];
void func_8010585C(ObjHdr *arg0);
void func_80105D08(StgRec *arg0);
void func_80106418(u8 *arg0);
extern u32 D_80098844;
/* Handler on state; the halfword at 0x32C is a countdown, the halfword at 0x328 a flag mask. First: when f33C & 0x02000000, f330 = 0. 0: state = 1, fAC = 2, f64 = 0, 0x32C = 5, 0x330 = byte 0xA of the 16-byte row (halfword 0x32E) of D_80098844[f02]; falls through. 1: 0x32C -= 1; while it is >= 0 stays; else state = 2, 0x32C = 5; falls through. 2: 0x32C -= 1; while it is > 0 stays; else state = 3, func_8001A050(0xB4, pos); when 0x328 has mask 0x20: 0x32C = f0D, clears mask 0x20, returns; else 0x32C = 0x2D, returns. 3: when 0x32C < 4: state = 4, f64 = 0x100; falls through. 4: 0x32C -= 1; when it is < 0: state = 5, fAC++, 0x32C = 0xA, 0x330 = 0; falls through. Otherwise: when the word at 0x33C has mask 0x02000000: f09 = 6, state_f0B = 0, returns. Else 0x36C = func_80031BEC(pos, player pos, f56, f64); f56 = (f56 + 0x36C) & 0xFFF; func_8002FEA4(arg0, 0x300, 0, 0); 0x370 = func_8004B414(arg0); pos.y = func_80048E6C(arg0), fix.y = pos.y << 16; when |pos.y - pos2.y| > 0x20: f09 = 8, state_f0B = 0, f03 |= 0x40, pos = pos2, fix = fix2, 0x32C = -1. When 0x370 has mask 0xF00: 0x32C = -1. 5: when f03 has mask 0x20: func_80031824(arg0); 0x32C -= 1; when it is < 0: 0x35C = 0x1E, 0x328 |= 1. */
void func_80106850(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 r;
    s32 h;

    if (arg0->f33C & 0x02000000) {
        arg0->f330 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f64 = 0;
        *(u16 *)(s + 4) = 5; /* PS1-layout */
        *(s16 *)(s + 8) /* PS1-layout */ = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) /* PS1-layout */ * 16 + 0xA]; /* PS1-layout: byte +0xA of the 16-byte descriptor row the halfword at s + 6 selects */
        /* fallthrough */
    case 1:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) >= 0) { /* PS1-layout */
            break;
        }
        arg0->state = 2;
        *(u16 *)(s + 4) = 5; /* PS1-layout */
        /* fallthrough */
    case 2:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) > 0) { /* PS1-layout */
            break;
        }
        arg0->state = 3;
        func_8001A050(0xB4, &arg0->pos);
        if (*(u16 *)s & 0x20) { /* PS1-layout */
            *(u16 *)(s + 4) = arg0->f0D; /* PS1-layout */
            *(u16 *)s &= 0xFFDF; /* PS1-layout */
            return;
        }
        *(u16 *)(s + 4) = 0x2D; /* PS1-layout */
        return;
    case 3:
        if (*(s16 *)(s + 4) < 4) { /* PS1-layout */
            arg0->state = 4;
            arg0->f64 = 0x100;
        }
        /* fallthrough */
    case 4:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            arg0->state = 5;
            arg0->fAC++;
            *(u16 *)(s + 4) = 0xA; /* PS1-layout */
            *(u16 *)(s + 8) = 0; /* PS1-layout */
        } else {
            if (*(u32 *)(s + 0x14) & 0x02000000) { /* PS1-layout */
                arg0->f09 = 6;
                ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout */
                return;
            }
            r = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, arg0->f64);
            *(s16 *)(s + 0x44) = r; /* PS1-layout */
            arg0->f56 = (arg0->f56 + r) & 0xFFF;
            func_8002FEA4((u8 *)arg0, 0x300, 0, 0);
            *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0); /* PS1-layout */
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (s32)((u32)h << 16);
            /* |pos.y - pos2.y| as a ternary on the difference (a stored d with d = -d gives negu, not the second subtraction) */
            if ((((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y < 0 ? -(((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) : ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) > 0x20) {
                arg0->f09 = 8;
                ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout */
                arg0->f03 |= 0x40;
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                *(s16 *)(s + 4) = -1; /* PS1-layout */
            }
            if (*(s32 *)(s + 0x48) & 0xF00) { /* PS1-layout */
                *(s16 *)(s + 4) = -1; /* PS1-layout */
            }
            break;
        }
    case 5:
        if (arg0->f03 & 0x20) {
            func_80031824((u8 *)arg0);
        }
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            *(u16 *)(s + 0x34) = 0x1E; /* PS1-layout */
            *(u16 *)s |= 1; /* PS1-layout */
        }
        break;
    }
}

void func_80107C2C(StgRec *arg0);

/* Handler on state; 0x32C is a countdown, 0x328 flags. 0: state = 1, fAC = 0x15, 0x32C = 0xD, 0x330 = 0, func_8001A050(0xB1, pos); falls through. 1: 0x32C -= 1; when it is < 0: state = 2, 0x32C = 0 when the halfword at 0x32E is nonzero, else 0x10; falls through. Otherwise func_8002FEA4(arg0, -0x70, 0, 0), func_8004B414(arg0), pos.y = func_80048E6C(arg0), fix.y = pos.y << 16, and when |pos.y - pos2.y| > 0x20: pos = pos2, fix = fix2. 2: 0x32C -= 1; when it is <= 0: state = 3, fAC++, 0x32C = 0xB, func_80107C2C(arg0). 3: 0x32C -= 1; when it is < 0: state = 4, 0x32C = 6; falls through. Otherwise the same walk and ground snap as 1 with func_8002FEA4(arg0, -0x32C * 0x20, 0, 0). 4: 0x32C -= 1; when it is < 0: 0x35C = byte 0xC of the 16-byte row (halfword 0x32E) of D_80098844[f02], 0x328 |= 1, returns. Otherwise the same walk and ground snap with func_8002FEA4(arg0, 0xE0, 0, 0). */
void func_80106B74(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 h;
    s32 t;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x15;
        *(u16 *)(s + 4) = 0xD; /* PS1-layout */
        *(u16 *)(s + 8) = 0; /* PS1-layout */
        func_8001A050(0xB1, &arg0->pos);
        /* fallthrough */
    case 1:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            arg0->state = 2;
            if (*(s16 *)(s + 6) != 0) { /* PS1-layout */
                *(u16 *)(s + 4) = 0; /* PS1-layout */
            } else {
                *(u16 *)(s + 4) = 0x10; /* PS1-layout */
            }
        } else {
            func_8002FEA4((u8 *)arg0, -0x70, 0, 0);
            func_8004B414((u8 *)arg0);
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (s32)((u32)h << 16);
            /* |pos.y - pos2.y| written as a ternary on the difference: with a stored d and d = -d cc1 emits negu, not the second subtraction */
            if ((((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y < 0 ? -(((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) : ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) > 0x20) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            break;
        }
    case 2:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) <= 0) { /* PS1-layout */
            arg0->state = 3;
            arg0->fAC++;
            *(u16 *)(s + 4) = 0xB; /* PS1-layout */
            func_80107C2C(arg0);
        }
        break;
    case 3:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if (*(s16 *)(s + 4) < 0) { /* PS1-layout */
            arg0->state = 4;
            *(u16 *)(s + 4) = 6; /* PS1-layout */
        } else {
            /* the same walk and bounce as case 1, written out (cc1 cross-jumps them) */
            func_8002FEA4((u8 *)arg0, -*(s16 *)(s + 4) * 0x20, 0, 0); /* PS1-layout */
            func_8004B414((u8 *)arg0);
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (s32)((u32)h << 16);
            if ((((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y < 0 ? -(((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) : ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) > 0x20) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            break;
        }
    case 4:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            /* table byte read before the flag store, kept for the match */
            t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xC]; /* PS1-layout */
            *(u16 *)s |= 1; /* PS1-layout */
            *(u16 *)(s + 0x34) = t; /* PS1-layout */
            return;
        }
        func_8002FEA4((u8 *)arg0, 0xE0, 0, 0);
        func_8004B414((u8 *)arg0);
        h = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = h;
        ((StgMove *)arg0)->fix.y = (s32)((u32)h << 16);
        if ((((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y < 0 ? -(((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) : ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y) > 0x20) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        break;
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
void func_80106E00(StgRec *rec) {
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
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80106850", func_80106E00);
#endif

/* Switch on state, with s the group at +0x328. State 0: sets state to 1, fAC to 6, f32C to 0xA and
 * f330 to 0, then falls into state 1. State 1: decrements the halfword s+4; when it is negative
 * (s16) state becomes 2, else f46 = 0xA - the new count; falls into state 2. State 2:
 * func_8002FEA4(arg0, 0, f46 << 7, 0); when func_8004B414(arg0) has mask 0x1000 and the halfword
 * s+4 is negative, mask 0x01 is set in the halfword at s+0. */
void func_80107108(StgRec *arg0) {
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

extern u8 D_80115AC4[];

/* Handler on state; 0x32C is a countdown, 0x328 flags, 0x370 the result of func_8004B414. 0: state = 1, fAC = 7, f44 = -0x10, f32C = D_80115AC4[0], f330 = 0, clears mask 0x08 of f328, and clears mask 0x0C when f6E <= 0; falls through. 1: when the halfword 0x32C is < 0: state = 2; falls through. 2: 0x32C -= 1 (call it t); v = D_80115AC4[1 + f0B] - t; f46 = v * 8; func_8002FEA4(arg0, f44 * 16, (v << 19) >> 12, 0); 0x370 = func_8004B414(arg0). When it is nonzero: mask 0xF00 sets f44 = 0; mask 0x1000: func_8001A050(0xDE, pos), f0B += 2; when f0B < 0xA: state = 1, f44 = -0x10, fAC++, 0x32C = D_80115AC4[f0B], 0x328 |= 8, returns; else when f6E <= 0: 0x328 |= 1, returns; else state = 3, fAC = 0x11, 0x32C = 0x12. 3: f32C -= 1; when it is < 0: f328 |= 9, returns. Otherwise f36C = func_80031BEC(pos, player pos, f56, 0x80); f56 = (f56 + f36C) & 0xFFF. */
void func_80107208(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 v;
    s32 t;
    s32 r;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 7;
        arg0->f44 = -0x10;
        arg0->f32C = D_80115AC4[0];
        arg0->f330 = 0; /* store order kept for the match (f32C first) */
        arg0->f328 &= 0xFFF7;
        if (arg0->f6E <= 0) {
            arg0->f328 &= 0xFFF3;
        }
        /* fallthrough */
    case 1:
        if (*(s16 *)(s + 4) < 0) { /* PS1-layout */
            arg0->state = 2;
        }
        /* fallthrough */
    case 2:
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        v = D_80115AC4[1 + arg0->f0B] - t;
        arg0->f46 = v * 8;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 16, (s32)((u32)v << 19) >> 12, 0);
        r = func_8004B414((u8 *)arg0);
        *(s32 *)(s + 0x48) = r; /* PS1-layout */
        if (r != 0) {
            if (r & 0xF00) {
                arg0->f44 = 0;
            }
            if (*(s32 *)(s + 0x48) & 0x1000) { /* PS1-layout */
                func_8001A050(0xDE, &arg0->pos);
                arg0->f0B += 2;
                if (arg0->f0B < 0xA) {
                    arg0->state = 1;
                    arg0->f44 = -0x10;
                    arg0->fAC++;
                    *(u16 *)(s + 4) = D_80115AC4[arg0->f0B]; /* PS1-layout */
                    *(u16 *)s |= 8; /* PS1-layout */
                    return;
                }
                if (arg0->f6E <= 0) {
                    *(u16 *)s |= 1; /* PS1-layout */
                    return;
                }
                arg0->state = 3;
                arg0->fAC = 0x11;
                *(u16 *)(s + 4) = 0x12; /* PS1-layout */
                return;
            }
        }
        break;
    case 3:
        arg0->f32C--;
        if ((s16)arg0->f32C < 0) {
            arg0->f328 |= 9;
            return;
        }
        r = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80);
        arg0->f36C = r;
        arg0->f56 = (arg0->f56 + r) & 0xFFF;
        break;
    }
}

extern u8 D_80115ADC[];
extern u8 D_80115AD0[];
s32 func_8004B414(u8 *);
/* Handler on state; like func_80107208 but with the table address kept in the word at 0x364. 0: state = 1, fAC = 0xC, 0x330 = 0, clears mask 0x08 of 0x328. When f03 has mask 0x40: f44 = 8, 0x364 = address of D_80115ADC, 0x32A = 7, 0x32C = D_80115ADC[0], 0x330 = byte 0xB of the 16-byte row (halfword 0x32E) of D_80098844[f02]. Else: f44 = 0x10, 0x364 = address of D_80115AD0, 0x32C = D_80115AD0[0]. When the halfword at 0x6E is <= 0: clears mask 0x04 of 0x328. Falls through. 1: when 0x32C < 0: state = 2; falls through. 2: 0x32C -= 1 (call it t); v = (byte table at 0x364)[f0B + 1] - t; f46 = v * 8; func_8002FEA4(arg0, f44 * 16, f46 * 16, 0); 0x370 = func_8004B414(arg0); returns when it is 0. Mask 0xF00 sets f44 = 0. Mask 0x1000: func_8001A050(0xDE, pos), f0B += 2; when f0B < 0xA: state = 1, fAC++, f44 = 8 (f03 has mask 0x40) or 0x10, 0x32C = (byte table)[f0B], 0x328 |= 8; else when the halfword at 0x6E is <= 0: 0x328 |= 1; else state = 3, fAC = 0x11, 0x32C = 0x12. 3: 0x32C -= 1; when it is < 0: 0x328 |= 9, returns. Otherwise 0x36C = func_80031BEC(pos, D_800B51C4, f56, 0x80); f56 = (f56 + 0x36C) & 0xFFF. */
void func_80107440(StgRec *arg0) {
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
            tab = D_80115ADC;
            *(u32 *)(s + 0x3C) = PS1_A(tab);
            b = *tab;
            *(s16 *)(s + 2) = 7;
            *(u16 *)(s + 4) = b;
            *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xB];
        } else {
            arg0->f44 = 0x10;
            *(u32 *)(s + 0x3C) = PS1_A(D_80115AD0);
            *(u16 *)(s + 4) = D_80115AD0[0];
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
/* Always first: 0x36E = func_80031198(D_800B51C4, pos) - the halfword at D_800B5206. Handler on state. 0: state = 1, fAC = 1, 0x32C = 0x5A, 0x330 = 0; falls through. 1: when the word at 0x80 is > 0x480000 and 0x328 has mask 0x10: f09 = 3, the halfword at 0x0A = 0, returns. Else 0x36C = func_80031BEC(pos, D_800B51C4, f56, 0x20); f56 = (f56 + 0x36C) & 0xFFF; func_8002FEA4(arg0, 0x34, 0, 0); 0x370 = func_8004B414(arg0); when fA6 is 1: func_8001A050(0xB0, pos); pos.y = func_80048E6C(arg0), fix.y = pos.y << 16. When |pos.y - pos2.y| > 0x20: pos = pos2, fix = fix2 and the same exit as mask 0xF00 of 0x370: f09 = 1, the halfword at 0x0A = 0, f0E = 4, returns. When 0x35E is 0 and the word at 0x80 is <= 0x11FFF: f09 = 0xA, the halfword at 0x0A = 0, clears mask 0x01 of 0x328, returns. When 0x35C is 0 and the word at 0x80 is <= 0x11FFFF and |0x36C| < 0x10 and ((0x36E + 0x400) & 0xFFF) < 0x800: f09 = 4, the halfword at 0x0A = 0, returns. Otherwise when 0x328 has no mask 0x10: 0x328 |= 1. */
void func_8010770C(StgRec *arg0) {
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

extern u32 D_80098844;
/* Handler on state. 0: state = 1, fAC = 4, 0x32C = 0x2D, 0x330 = byte 0xA of the 16-byte row (halfword 0x32E) of D_80098844[f02]; falls through. 1: when fA6 is 1: func_8001A050(0xB5, pos). 0x32C -= 1; when it is <= 0: 0x35E = 0x2D, 0x328 |= 1. Then as in func_8010770C case 1: 0x36C = func_80031BEC(pos, D_800B51C4, f56, 0x20); f56 = (f56 + 0x36C) & 0xFFF; func_8002FEA4(arg0, 0x34, 0, 0); 0x370 = func_8004B414(arg0); pos.y = func_80048E6C(arg0), fix.y = pos.y << 16; when |pos.y - pos2.y| > 0x20: pos = pos2, fix = fix2. */
void func_801079B0(StgRec *arg0) {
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

extern u8 D_80115AE8[];

/* Picks the next move of a stage object (returns 1): the running sum of D_80115AE8[0..3] is compared with a random nibble
 * (f32A & 0xF) to pick a move 0..3; sets f09 to 2 and f66 to 0, 0x10 or -0x10 for moves 0, 1 and 2, f09 0 for move 3, and
 * clears the state/f0B halfword. */
s32 func_80107B60(StgRec *obj) {
    s16 sum; /* a halfword sum: as an s32, 9 differing lines, size 204 -> 192 B (formlint) */
    s16 move; /* a halfword index: as an s32, 19 differing lines, size 204 -> 176 B (formlint) */
    s32 roll;

    sum = 0;
    roll = obj->f32A & 0xF;
    move = 0;
    while (1) {
        sum += D_80115AE8[move];
        if (roll < sum) {
            break;
        }
        move++;
        if (move >= 4) {
            break;
        }
    }
    obj->f09 = 2;
    *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
    switch (move) {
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
/* o = func_80031518(); the word at 0x374 = the address of o. When o is not 0: o byte 0 = 1. When the halfword at 0x32E is 0: o byte 2 = 6, byte 3 = 0, o word 0x20 = arg0 word 0x20 - 0x3C0000, o words 0x9C = 0x20 and 0xA0 = 0x10, func_8001A050(0xB2, pos). Else: o byte 2 = 9, byte 3 = 3, o word 0x20 = arg0 word 0x20 - 0x500000. Then o word 0x1C = arg0 word 0x1C, o word 0x24 = arg0 word 0x24, o halfword 0x64 = f56, func_80030150(o + 0x1C, o + 0x14), func_8002FFC4(o + 0x14, o + 0x1C, o halfword 0x64, 0x6E0, 0, 0). */
void func_80107C2C(StgRec *arg0) {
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

extern StgPos D_80115AEC;
/* Returns 1. w = the word at 0x33C; a = w & PSX_TAG_ADDR_MASK. When a is 0 nothing else happens. When w has none of mask 0x38000000: func_8001A050(0xA3, pos). Otherwise: halfword 0xB2 = halfword 0x6E; halfword 0x6E -= a; when it is <= 0: 0x328 = (0x328 & 0xFFFD) | 0x48 and a = byte 9 of the 16-byte row (halfword 0x32E) of D_80098844[f02]. When 0x328 has mask 0x08: 0x332 += a; when w has no mask 0x20000000 and 0x332 is below that row byte: when the halfword 0x32E is 0: the halfword at 0x0A = 0 when f09 is not 6, then f09 = 6; whether or not the halfword 0x32E is 0, then func_8001A050(0xA0, pos). Else when f09 is 5: func_8001A050(0xA0, pos). Else func_8001A050(0xA2, pos), then: when the halfword at 0x34A has mask 0x01: 0x36C = func_80031198(pos, 0x344); when ((f56 - 0x36C + 0x400) & 0xFFF) < 0x800: f09 = 7, f56 = 0x36C; else f09 = 8, f56 = (0x36C + 0x800) & 0xFFF. Else (mask 0x01 clear): 0x36C = func_80031198(D_80115AEC, 0x344); when ((0x36C - f56 + 0x400) & 0xFFF) < 0x800: f09 = 8, f56 = 0x36C; else f09 = 7, f56 = (0x36C + 0x800) & 0xFFF. Then the halfword at 0x0A = 0 and 0x332 = 0. When 0x328 has no mask 0x08: id = 0xA0 when w has no mask 0x20000000 and 0x332 is below the row byte; otherwise 0xA2, or 0xA0 when f09 is 5; func_8001A050(id, pos). In both cases then: f15E = 0x7FFF, f03 &= 0xBF. */
s32 func_80107D64(StgRec *arg0) {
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
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_80115AEC, (SVECTOR *)(s + 0x1C));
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

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_80115AF4[];

/* pos2 = pos; words 0x34, 0x38, 0x3C, 0x40 = words 0x1C, 0x20, 0x24, 0x28; rot2 = rot; calls D_80115AF4[f03](h, word 0x28); when f00 has mask 0x02: func_8002C8CC(h, 0xC, 0x200, 0). */
void func_80108028(ObjHdr *h) {
    u32 temp_a1;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    *(u32 *)((u8 *)h + 0x34) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x1C) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x38) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x20) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x3C) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x24) /* PS1-layout */;
    temp_a1 = *(u32 *)((u8 *)h + 0x28) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x40) /* PS1-layout */ = temp_a1;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn2, D_80115AF4[((StgRec *)h)->f03])((StgRec *)h, PS1_P(s32, temp_a1));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0xC, 0x200, 0);
    }
}

void func_8002F9C4(u8 *, u8 *);
extern u8 D_80115B1C[];
extern u8 D_80115B10[];
void func_80036478(u8 *, u8, u32);
void *func_80108C70(void *, s32, s16, s16, s32);
/* Init: f54, f58 = 0; f64 = 0x40; f00 |= 6; func_8002F9C4(arg0, 0); f158 = 0x02000200; the word at 0x15C = 0x200; f15E = 0x4210; pos.y = func_80048E6C(arg0), f20 = pos.y << 16; f78 = address of D_80115B1C; f10 = address of D_80115B10; f44 = 0xA; f46, f48, f74, f308 = 0; copies pos to 0x310; halfword 0x318 = -0x30, 0x31A = -0x48; f31E = 0x48; f31C = 0; the word at 0x30C = 0x08880000; f30A = 0; func_80036478(arg0 + 0x328, 0, -0x60); func_80108C70(&sp18, f56, halfword 0x318, halfword 0x31A, f31C) and sp18 is stored at 0x310, then pos.x, pos.y, pos.z are added to the halfwords at 0x310, 0x312, 0x314. t = byte 8 of D_80098844[f02]; f09 = 0; f6E, fB0, fB2 = t. */
void func_801080F4(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_80115B1C);
    arg0->f10 = (s32)PS1_A(D_80115B10);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)&arg0->f30C = 0x08880000; /* PS1-layout */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60);
    func_80108C70(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318), *(s16 *)((u8 *)arg0 + 0x31A), (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x310) += (u16)arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x312) += (u16)arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}
