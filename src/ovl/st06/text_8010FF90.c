#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
void func_8010FF90(StgRec *arg0) {
    StgGrp328 *grp;
    StgPos sp10;
    s32 temp_s2;
    s32 temp_v0;
    u8 *temp_s0;

    grp = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (arg0->f0B == 0) {
        arg0->f0B = 1;
        switch (arg0->state) {
        case 0:
            arg0->fAC = 7;
            arg0->f330 = 0x44;
            return;
        case 1:
            arg0->fAC = 8;
            arg0->f330 = 0xE;
            func_8001A050(0xED, &arg0->pos);
            return;
        case 3:
            arg0->fAC = 9;
            arg0->f330 = 0x1E;
            return;
        case 4:
            arg0->fAC = 0xA;
            arg0->f330 = 0x14;
            return;
        }
    } else {
        arg0->f330 = (s16)(arg0->f330 - 1);
        switch (arg0->state) {
        case 0:
            if (grp->f08 == 0) {
                arg0->f44 = 0;
                arg0->f0B = 0;
                arg0->state = arg0->state + 1;
                return;
            }
            arg0->f44 = -0x90;
            func_8002FEA4((u8 *)arg0, -0x90, 0, 0);
            if (func_80049C24((u8 *)arg0) != 0) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            break;
        case 1:
            if (grp->f08 == 0) {
                arg0->state = arg0->state + 1;
                grp->f08 = 0xF;
            }
            break;
        case 2:
            if (grp->f08 == 0) {
                arg0->f0B = 0;
                arg0->f44 = 0;
                arg0->state = arg0->state + 2;
                return;
            }
            arg0->f44 = 0x400;
            func_8002FEA4((u8 *)arg0, 0x400, 0, 0);
            temp_v0 = func_80049C24((u8 *)arg0);
            if (temp_v0 != 0) {
                temp_s2 = func_80037BB4(temp_v0);
                if (*D_800C4C48 == 0) {
                    func_80037738(temp_v0, 0xF);
                    if (temp_s2 != 0) {
                        sp10 = *(StgPos *)&arg0->f180[0];
                        sp10.x = sp10.x - (rsin(arg0->f56) >> 5);
                        sp10.z = sp10.z - (rcos(arg0->f56) >> 5);
                        func_80110734(&sp10);
                    }
                }
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                temp_s0 = (u8 *)&arg0->pos;
                arg0->f44 = -0x80;
                arg0->f0B = 0;
                arg0->state = arg0->state + 1;
                func_800398F8(0x10, 0x400, 0x2000, (s16 *)temp_s0);
                func_8001A050(0xEE, (StgPos *)temp_s0);
                return;
            }
            break;
        case 3:
            if (grp->f08 == 0) {
                arg0->f0B = 0;
                arg0->state = arg0->state + 1;
            }
            if (arg0->f44 < 0) {
                arg0->f44 = (s16)(arg0->f44 + 0x10);
            } else {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                arg0->f44 = 0;
            }
            func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
            return;
        case 4:
            if (grp->f08 == 0) {
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
                grp->f04 |= 0x801;
            }
            break;
        }
    }
}

/* fAC = 0. While f330 is non-zero: decrements it and f56 (+0x56) += the signed byte at +0x365 * 0x10 (no mask); once it is 0
 * ORs 0x801 into f04 of the group at +0x328. */
void func_80110398(StgRec *arg0) {
    s32 var_a1;
    u8 *sub;

    var_a1 = 0;
    sub = (u8 *)arg0 + 0x328; /* PS1-layout */
    arg0->fAC = 0;
    if (arg0->f330 != 0) {
        arg0->f330 = (s16)(arg0->f330 - 1);
        arg0->f56 = (s16)((u16)arg0->f56 + (*(s8 *)((u8 *)arg0 + 0x365) * 0x10)); /* PS1-layout */
    } else {
        var_a1 = 1;
    }
    if (var_a1 & 0xFF) { /* matching: the mask on the flag; testing var_a1 directly changes two lines and shrinks the function by 4 bytes */
        *(u16 *)(sub + 4) |= 0x801; /* PS1-layout */
    }
}

/* State 0: state = 1, fAC = 1, f366 = 0x200, the halfword at +0x368 = -0x301, f36A = 0x1400. Later calls: turn f56 (+0x56)
 * towards the target at +0x366 by func_80031BEC(pos, +0x366, f56, 0x10) (mask 0xFFF) and, once that returns 0, OR 1 into f32C. */
void func_80110400(StgRec *arg0) {
    s32 temp_v0;

    if (arg0->state == 0) {
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f366 = 0x200;
        *(s16 *)&arg0->f368 = -0x301; /* PS1-layout */
        arg0->f36A = 0x1400;
        return;
    }
    temp_v0 = func_80031BEC((SVECTOR *)&((StgMove *)arg0)->pos, (SVECTOR *)((u8 *)arg0 + 0x366), /* PS1-layout */ arg0->f56, 0x10);
    arg0->f56 = (s16)(((u16)arg0->f56 + temp_v0) & 0xFFF);
    if (((u32)temp_v0 << 16) == 0) {
        arg0->f32C |= 1;
    }
}

/* Copies pos, f1C, f20, f24, f56 and f44 from the record whose address is the word at +0x328 (read through PS1_P); then
 * f46 = 0, fAC = 0, clears mask 8 of f32C. */
void func_80110498(StgRec *arg0) {
    StgRec *src;
    s16 f44;

    src = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x328)); /* PS1-layout */
    arg0->pos.x = src->pos.x;
    arg0->pos.y = src->pos.y;
    arg0->pos.z = src->pos.z;
    arg0->f1C = src->f1C;
    arg0->f20 = src->f20;
    arg0->f24 = src->f24;
    arg0->f56 = src->f56;
    f44 = src->f44; /* read early, stored last, as the original orders it */
    arg0->f46 = 0;
    arg0->fAC = 0;
    arg0->f32C &= 0xFFF7;
    arg0->f44 = f44;
}

/* Switch on f0B (+0x0B). 0: fAC = 2, f330 = 5, f46 = 0, ORs 8 into f32C, next f0B. 1: fAC = 2; counts f330 down while it is non-zero, else f46 += 0x30;
 * then always func_8002FEA4(record, f44, f46, 0); when func_80048E6C(record) is below pos.y: pos.y = it, f20 = pos.y << 16, fAC = 3,
 * f46 = f44 = 0, next f0B, func_800398F8(0x10, 0x400, 0x2000, &pos) and func_8001A050(0xEF, &pos). 2: fAC = 3; when fA7 is -1:
 * f08 = 3 if mask 0x10 of f0C is set (f330 untouched), else f08 = 1 and f330 = 0xF; f09 = 0; the halfword over state and f0B = 0. */
void func_80110514(StgRec *arg0) {
    s16 h; /* narrow: widening it to s32 changes 10 lines and shrinks the function from 400 to 392 bytes */
    u8 *pos;

    switch (arg0->f0B) {
    case 0:
        arg0->fAC = 2;
        arg0->f330 = 5;
        arg0->f46 = 0;
        arg0->f32C |= 8;
        arg0->f0B++;
        return;
    case 1:
        arg0->fAC = 2;
        if (arg0->f330 != 0) {
            arg0->f330 = arg0->f330 - 1;
        } else {
            arg0->f46 = arg0->f46 + 0x30;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
        h = func_80048E6C((u8 *)arg0);
        if (h < arg0->pos.y) {
            pos = (u8 *)&arg0->pos;
            arg0->f20 = (u32)h << 16;
            arg0->pos.y = h;
            arg0->fAC = 3;
            arg0->f46 = 0;
            arg0->f44 = 0;
            arg0->f0B = arg0->f0B + 1;
            func_800398F8(0x10, 0x400, 0x2000, (s16 *)pos);
            func_8001A050(0xEF, (StgPos *)pos);
        }
        return;
    case 2:
        arg0->fAC = 3;
        if (arg0->fA7 == -1) {
            if (arg0->f0C & 0x10) {
                arg0->f08 = 3;
                arg0->f09 = 0;
            } else {
                arg0->f08 = 1;
                arg0->f09 = 0;
                arg0->f330 = 0xF;
            }
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        }
        break;
    }
}

/* fAC = 0xC, f46 += 0x30, func_8002FEA4(record, f44, f46, 0); when func_80048E6C(record) is below pos.y: f46 = f44 = 0, f08 = 2,
 * f09 = 0, state and f0B = 0, func_800398F8(0x10, 0x400, 0x2000, &pos). */
void func_801106A4(StgRec *arg0) {
    s16 f46; /* narrow: the original sign-extends the sum (sll/sra 16) for the call; an s32 local changes 5 lines and shrinks the function from 144 to 136 B */

    arg0->fAC = 0xC;
    f46 = arg0->f46 + 0x30;
    arg0->f46 = f46;
    func_8002FEA4((u8 *)arg0, arg0->f44, f46, 0);
    if (func_80048E6C((u8 *)arg0) < arg0->pos.y) {
        arg0->f46 = 0;
        arg0->f44 = 0;
        arg0->f08 = 2;
        arg0->f09 = 0;
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: state and f0B cleared by one halfword store */
        func_800398F8(0x10, 0x400, 0x2000, (s16 *)&arg0->pos);
    }
}

/* Takes an (x, y, z) vector. When func_80031618() returns a record: kind = 5, f2 = 0x80, f3 = 0x42, f38 = the vector. */
void func_80110734(StgPos *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = (u16)arg0->x;
        fx->f38.y = (u16)arg0->y;
        fx->f38.z = (u16)arg0->z;
    }
}

/* Chooses the next mode f09 from the flags in f04 of the group at +0x328: f330 = 0, then a switch on f09. From 3: mask 0x400
 * (cleared) gives f09 = 4 with state and f0B = 0. From 0, 1, 4, 5, 6 (and 3 when 0x400 is clear): mask 0x200 (cleared) gives f09 = 3;
 * mask 0x1000 (cleared, 0x100 ORed in) gives f09 = 5, f03 = 0, group f3D = -1, group f08 = f06 % 0x70 + 0x10; otherwise, when f03
 * is 0, mask 0x800 (cleared with 0x100) or, after state = (byte of f06) & 7, state below 6 and mask 0x40 (0x100 cleared) give f09 = 1 with
 * group f08 = 0x78, else 0x100 is ORed in and f09 = 2 with group f08 = f06 % 0x3F + 0x10; when f03 is non-zero f09 becomes 6 (from
 * f09 == 0, 0x100 ORed in) or 1 (group f08 = 0x4000, 0x100 cleared), state and f0B = 0 in both. From 2: state = byte of f06 % 6, 0x100 cleared,
 * f09 = 1, group f08 = 0x78. The group's f3D is set to 1, -1 or 0 from the masks of state in each arm. */
void func_801107A0(void *h) {
    StgRec *arg0 = (StgRec *)h;
    StgSub328 *sub;

    sub = (StgSub328 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    arg0->f330 = 0;
    switch (arg0->f09) {
    case 3:
        if (sub->f04 & 0x400) {
            sub->f04 &= 0xFBFF;
            arg0->f09 = 4;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
            return;
        }
        goto flag_tests;
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    flag_tests:
        if (sub->f04 & 0x200) {
            sub->f04 &= 0xFDFF;
            arg0->f09 = 3;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
            return;
        }
        if (sub->f04 & 0x1000) {
            sub->f04 = (sub->f04 & 0xEFFF) | 0x100;
            sub->f3D = -1;
            arg0->f09 = 5;
            arg0->f03 = 0;
            sub->f08 = (u32)sub->f06 % 0x70 + 0x10;
            return;
        }
        if (arg0->f03 == 0) {
            if (sub->f04 & 0x800) {
                sub->f04 &= 0xF6FF;
                arg0->f09 = 1;
                sub->f08 = 0x78;
                sub->f3D = 0;
                return;
            }
            arg0->state = *(u8 *)&sub->f06 & 7;
            if (arg0->state < 6U && (sub->f04 & 0x40)) {
                sub->f04 &= 0xFEFF;
                arg0->f09 = 1;
                sub->f08 = 0x78;
                if (arg0->state & 2) {
                    sub->f3D = 1;
                } else if (arg0->state & 4) {
                    sub->f3D = -1;
                } else {
                    sub->f3D = 0;
                }
                return;
            }
            sub->f04 |= 0x100;
            arg0->f09 = 2;
            sub->f08 = (u32)sub->f06 % 0x3F + 0x10;
            if (arg0->state & 1) {
                sub->f3D = 1;
            } else {
                sub->f3D = -1;
            }
            return;
        }
        if (arg0->f09 == 0) {
            arg0->f09 = 6;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
            sub->f3D = 1;
            sub->f04 |= 0x100;
            return;
        }
        arg0->f09 = 1;
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
        sub->f08 = 0x4000;
        sub->f3D = 0;
        sub->f04 &= 0xFEFF;
        return;
    case 2:
        arg0->state = *(u8 *)&sub->f06 % 6;
        sub->f04 &= 0xFEFF;
        arg0->f09 = 1;
        sub->f08 = 0x78;
        if (arg0->state & 2) {
            sub->f3D = 1;
        } else if (arg0->state & 4) {
            sub->f3D = -1;
        } else {
            sub->f3D = 0;
        }
        return;
    }
}

/* Returns 1. f334 = byte +0x0A of the entry D_80098844[f02] (read through PS1_P); copies 8 bytes of f180[0] to +0x338;
 * func_800341BC(+0x338, 0x80, 0, 0x8000, f01, +0x340, f334 | 0x4880000, 0x800000, 0). */
s32 func_80110A54(StgRec *arg0) {
    Bytes8 *d = (Bytes8 *)((u8 *)arg0 + 0x338); /* PS1-layout */

    arg0->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
    *d = *(Bytes8 *)&arg0->f180[0];
    func_800341BC((u8 *)d, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x340 /* PS1-layout */, (u16)arg0->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

/* Applies the hit word at f340 (low 24 bits: the amount, bits 0x18000000: the kinds that count) to the value at f6E, keeping the old value in fB2.
 * A hit that lands sets f15E to 0x7FFF and plays sound 0xA0 at the record's position; once f6E is no longer positive the record clears the 0x2 flag and sets
 * the 0x4 flag of the halfword at f32C, sets f08 to 2 and f09 to 1 and clears the halfword over state and f0B. Always returns 1. */
s32 func_80110AF0(StgRec *arg0) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the group at 0x328 */
    u32 hit = arg0->f340;
    u32 damage = hit & ((1u << 24) - 1); /* the low 24 bits (the otmask lint forbids the literal) */

    arg0->fB2 = arg0->f6E;
    if (damage != 0 && (hit & 0x18000000)) {
        arg0->f15E = 0x7FFF;
        arg0->f6E -= damage;
        func_8001A050(0xA0, &arg0->pos);
    }
    if (arg0->f6E <= 0) {
        group->f04 = (group->f04 & 0xFFFD) | 4;
        arg0->f08 = 2;
        arg0->f09 = 1;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
    }
    return 1;
}

/* Per-frame handler. Copies fAC to fAD, 8 bytes from pos to +0x2C, 16 bytes from +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C;
 * f15E = 0x4210, f32E = rand(), the word at +0x360 = SquareRoot0(f80); calls the handler D_8012524C[f08] (f08 at +0x08). When fAC
 * differs from fAD calls func_800322A8(record, fAC, 0); else func_80032488(record) when mask 0x10 of f32C is set, else
 * func_800322A8(record, fAD, fA4). When mask 8 of f04 of the group at +0x328 is set calls func_80111D54(record). Ends with
 * func_8002CA10(record + 0x14, 0x100, 0x200, 0). */
void func_80110BA4(ObjHdr *h) {
    StgGrp328 *temp_s1;
    u8 temp_v1;
    u8 var_a1;

    ((StgRec *)h)->fAD = ((StgRec *)h)->fAC;
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->f15E = 0x4210;
    ((StgRec *)h)->f32E = rand();
    *(u32 *)((u8 *)((StgRec *)h) + 0x360) = SquareRoot0(((StgRec *)h)->f80); /* PS1-layout: a word over f360 and f362 */
    PS1_FN(StgFn, D_8012524C[((StgRec *)h)->f08])((StgRec *)h);
    temp_v1 = ((StgRec *)h)->fAD;
    var_a1 = ((StgRec *)h)->fAC;
    temp_s1 = (StgGrp328 *)((u8 *)h + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (temp_v1 != var_a1) {
        func_800322A8((u8 *)h, var_a1, 0);
    } else if (((StgRec *)h)->f32C & 0x10) {
        func_80032488(h);
    } else {
        func_800322A8((u8 *)h, temp_v1, ((StgRec *)h)->fA4);
    }
    if ((u16)temp_s1->f04 & 8) {
        func_80111D54((StgRec *)h);
    }
    func_8002CA10((u8 *)h + 0x14, 0x100, 0x200, 0); /* PS1-layout */
}

extern u8 D_8012526C[];
extern u8 D_80125278[];

/* Initialises the record: f54, f58, the word at +0x64, +0x330, +0x334, f340, f344, f354, f36C and +0x36B = 0, ORs 2 into f00,
 * func_8002F9C4(record, &f03), f158 = 0x02000200, the word at +0x15C = 0x200, f32C = 0x5E, the word at +0x364 = &D_80125278 + f03 * 0x50,
 * f36A = f32E & 1. f6E = byte 8 of the entry D_80098844[f02] * 0x10; fB0 and fB2 = f6E; f78 = &D_8012526C. f08 = 3 when mask 0x10
 * of f0C is set, else 1; f09, state and f0B = 0. Ends with func_800322A8(record, 4, 0) and f15E = 0x4210. */
void func_80110CFC(StgRec *arg0) {
    s32 hp;

    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    arg0->f32C = 0x5E;
    *(u32 *)((u8 *)arg0 + 0x330) = 0; /* PS1-layout: a word over f330 and f332 */
    *(u32 *)((u8 *)arg0 + 0x334) = 0; /* PS1-layout */
    arg0->f340 = 0;
    arg0->f344 = 0;
    *(u32 *)&arg0->f354 = 0;
    *(u8 *)&arg0->f36C = 0;
    *(u8 *)((u8 *)arg0 + 0x36B) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x364) = PS1_A(D_80125278) + arg0->f03 * 0x50; /* PS1-layout: a pointer word over f364 and f366 */
    *(u8 *)&arg0->f36A = arg0->f32E & 1;
    hp = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] * 0x10;
    arg0->f78 = PS1_A(D_8012526C);
    arg0->f6E = hp;
    arg0->fB0 = hp;
    arg0->fB2 = hp;
    if (arg0->f0C & 0x10) {
        arg0->f08 = 3;
    } else {
        arg0->f08 = 1;
    }
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    func_800322A8((u8 *)arg0, 4, 0);
    arg0->f15E = 0x4210;
}

/* Mode handler. When mask 2 of f32C is set calls func_80111DF0(record); calls the handler D_8012525C[f09]. Unless mask 0x200 of f32C
 * is set or f09 is 3: calls func_80111A30(record) when mask 0x80 of f32C is set and the word at +0x360 is below 0x800, else
 * func_80111AFC(record). When mask 1 of f04 of the group at +0x328 is set: func_80111CF8(record), f0B = 0, clears that mask.
 * Always sets the group's f18 = 0. */
void func_80110E20(StgRec *arg0) {
    u16 temp_a0;
    StgGrp328 *temp_s1;

    temp_s1 = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (arg0->f32C & 2) {
        func_80111DF0(arg0);
    }
    PS1_FN(StgFn, D_8012525C[arg0->f09])(arg0);
    temp_a0 = arg0->f32C;
    if (!(temp_a0 & 0x200) && (arg0->f09 != 3)) {
        if ((temp_a0 & 0x80) && (*(u32 *)((u8 *)arg0 + 0x360) < 0x800U)) { /* PS1-layout: a word over f360 and f362 */
            func_80111A30(arg0);
        } else {
            func_80111AFC(arg0);
        }
    }
    if ((u16)temp_s1->f04 & 1) {
        func_80111CF8(arg0);
        arg0->f0B = 0;
        temp_s1->f04 &= 0xFFFE;
    }
    temp_s1->f18 = 0;
}

void func_80047148(void *, void *);
void func_80111BE0(StgPos *);

/* Switch on f09. 0: f330 = 3, func_80111BE0(&f180[0]), next f09. 1: f330 -= 1, func_80111BE0 on f180[3 - f330] and on f180[6 - f330]; at
 * f330 == 0 next f09. 2: when func_80031418() returns a record d: f00 = 1, f02 = 0, f03 = 1, f04 = 1, f08..f0F = 0, pos = f180[0] with
 * y - 0xC0, f1C/f20/f24 = f180[0] << 16, rot copied from this record; regardless of the result: func_80047148(record, f180[0] with y - 0x80) and ORs 1
 * into f0C. */
void func_80110F18(StgRec *arg0) {
    StgPos sp10;
    StgRec *d;
    u16 n; /* narrow: widening it to u32 or s32 changes 1 line (the register of the decremented value) */

    switch (arg0->f09) {
    case 0:
        arg0->f330 = 3;
        func_80111BE0((StgPos *)&arg0->f180[0]);
        arg0->f09 = arg0->f09 + 1;
        return;
    case 1:
        n = arg0->f330 - 1;
        arg0->f330 = n;
        func_80111BE0((StgPos *)&arg0->f180[3 - (s16)n]);
        func_80111BE0((StgPos *)&arg0->f180[6 - arg0->f330]);
        if (arg0->f330 == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        return;
    case 2:
        d = (StgRec *)func_80031418();
        if (d != NULL) {
            d->f00 = 1;
            d->f02 = 0;
            d->f03 = 1;
            d->f04 = 1;
            *(u32 *)((u8 *)d + 0x8) = 0; /* PS1-layout: a word over f08, f09, state and f0B */
            *(u32 *)((u8 *)d + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
            d->pos.x = arg0->f180[0].vx;
            d->pos.y = arg0->f180[0].vy - 0xC0;
            d->pos.z = arg0->f180[0].vz;
            d->f1C = (u32)(s32)arg0->f180[0].vx << 16;
            d->f20 = (u32)(s32)arg0->f180[0].vy << 16;
            d->f24 = (u32)(s32)arg0->f180[0].vz << 16;
            ((StgMove *)d)->rot = ((StgMove *)arg0)->rot;
        }
        sp10.x = arg0->f180[0].vx;
        sp10.y = arg0->f180[0].vy - 0x80;
        sp10.z = arg0->f180[0].vz;
        PS1_RESIDUE(sp10.w); /* func_80047148 reads the whole 8-byte vector; the fourth halfword is stack residue on the PS1 */
        func_80047148(arg0, &sp10);
        arg0->f0C = arg0->f0C | 1;
        break;
    }
}

/* Switch on f0D (+0x0D); h = the halfword f0A of the group at +0x328. 0: when state is 0: state = 1, fAC = 0xA; else f44 = 0x100,
 * func_8002FEA4(record, 0x100, 0, 0), f56 += 1; clears mask 2 of f00 when h == 0x258. 1: fAC = 0, f44 = 0xC0, func_8002FEA4(record,
 * 0xC0, 0, 0); clears mask 2 of f00 when f332 is 0 or 0x578; ORs 2 into f00 when h == 0x3E8. 2: fAC = 0xA, f44 = 0xC0,
 * func_8002FEA4(record, 0xC0, 0, 0); clears mask 2 of f00 when f332 == 0x44C. Always increments h. */
void func_801110D8(StgRec *arg0) {
    StgGrp328 *temp_s1;

    temp_s1 = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (arg0->f0D) {
    case 0:
        if (arg0->state == 0) {
            arg0->state++;
            arg0->fAC = 0xA;
        } else {
            arg0->f44 = 0x100;
            func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
            arg0->f56++;
        }
        if ((s16)temp_s1->f0A == 0x258) {
            arg0->f00 &= 0xFD;
        }
        break;
    case 1:
        arg0->fAC = 0;
        arg0->f44 = 0xC0;
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        if ((arg0->f332 == 0) || (arg0->f332 == 0x578)) {
            arg0->f00 &= 0xFD;
        }
        if ((s16)temp_s1->f0A == 0x3E8) {
            arg0->f00 |= 2;
        }
        break;
    case 2:
        arg0->fAC = 0xA;
        arg0->f44 = 0xC0;
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        if (arg0->f332 == 0x44C) {
            arg0->f00 &= 0xFD;
        }
        break;
    }
    temp_s1->f0A = (u16)(temp_s1->f0A + 1);
}

/* ORs 1 into f32C. */
void func_80111250(StgRec *arg0) {
    arg0->f32C |= 1;
}

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);

/* Switch on f0B. 0: when fAC (read unsigned) is not 5: fAC = 5, func_8001A050(0xE9, &pos), return; when fA7 is -1: fAC = 0xA, f0B = 1.
 * 1: copies 8 bytes from +0x180 to +0xC4 and Player_work pos to its fC4, then func_80030418(record, Player_work, {2, 9, 4}, out);
 * when mask 0x01 of the result is set f56 -= 0x10 + 4 * (signed byte f0D), else when mask 0x02 is clear f56 += 0x10 + 4 * (signed byte f0D);
 * f44 = 0x200, f56 &= 0xFFF, func_8002FEA4(record, 0x200, 0, 0). Group at +0x328: counts f08 down, else f08 = (f06 & 0xF) + 0x18 and
 * func_80111C4C(record) when the word at group +0x38 is below 0x400, state is 0 and *D_800C4C48 is 0. When mask 0x100 of the group's
 * f04 is set ORs 1 into it. */
void func_80111264(StgRec *arg0) {
    StgGrp328 *grp;
    s32 sp10[4];
    s16 sp20[3];
    s32 hit;
    s16 yaw; /* narrow, and the -0x10 / +0x10 is applied in its own step: widening it changes 2 lines; one expression folds the constant after the f0D term */

    grp = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (arg0->f0B) {
    case 0:
        if ((u8)arg0->fAC != 5) { /* lbu: the asm reads the byte unsigned */
            arg0->fAC = 5;
            func_8001A050(0xE9, &arg0->pos);
            return;
        }
        if (arg0->fA7 == -1) {
            arg0->fAC = 0xA;
            arg0->f0B = 1;
        }
        return;
    case 1:
        *(StgPos *)((u8 *)arg0 + 0xC4) = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
        ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
        sp20[0] = 2;
        sp20[1] = 9;
        sp20[2] = 4;
        hit = func_80030418((u8 *)arg0, D_800B51B0, sp20, sp10);
        if (hit & 1) {
            yaw = arg0->f56 - 0x10;
            yaw = yaw - ((s32)((u32)(u8)arg0->f0D << 24) >> 22); /* f0D read here and in the other arm: caching it in a local changes 19 lines and shrinks the function from 520 to 512 bytes */
            arg0->f56 = yaw;
        } else if (!(hit & 2)) {
            yaw = arg0->f56 + 0x10;
            yaw = yaw + ((s32)((u32)(u8)arg0->f0D << 24) >> 22); /* f0D read again, as in the other arm (see there) */
            arg0->f56 = yaw;
        }
        arg0->f44 = 0x200;
        arg0->f56 = arg0->f56 & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x200, 0, 0);
        if (grp->f08 != 0) {
            grp->f08 = grp->f08 - 1;
        } else {
            grp->f08 = (grp->f06 & 0xF) + 0x18;
            if (*(u32 *)((u8 *)grp + 0x38) /* PS1-layout: a word over f38 and f3A of the group */ < 0x400 && arg0->state == 0 && *D_800C4C48 == 0) {
                func_80111C4C(arg0);
            }
        }
        if (grp->f04 & 0x100) {
            grp->f04 = grp->f04 | 1;
        }
        break;
    }
}
