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
void func_800322A8(u8 *, s32, s32);
void func_8010E068(u8 *);
void func_8010944C(u8 *arg0);
void func_80031988(u8 *arg0);
void func_800319F4(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_8003187C(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;
void func_80100288(void);
extern s32 D_800989FC;
void func_80100460(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114A28[];
extern u8 D_800989F8[];
void func_80100470(void);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
void func_801004C4(StgRec *h);
void func_80100554(StgRec *h);
void func_801005E4(StgRec *h);
void func_80100674(StgRec *arg0);
void func_8010067C(StgRec *arg0);
void func_80100684(StgRec *arg0);
extern u32 D_80114A68[];
void func_8010068C(ObjHdr *h);
void func_80100E38(StgRec *h);
extern u32 D_80114A80[];
void func_80100FE0(StgRec *arg0);
void func_8010253C(u8 *arg0);
void func_801027AC(StgRec *h);
extern u32 D_80114AA8[];
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void func_801029F4(StgRec *h);
void func_80102A84(StgRec *h);
void func_80102B08(StgRec *arg0);
extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void func_80102D5C(u8 *arg0);
s32 rsin(s32);
s32 rcos(s32);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void func_80102E10(u8 *arg0);
void func_80102EC0(u8 *arg0);
void func_80105B78(u8 *arg0);
/* PS1-layout: the group at +0x328 counts its halfword at +4 down through phases 0-5 (wait, wait on a descriptor byte, turn towards the player
 * with func_80031BEC while moving by 0x300 and following the ground, then switch to the next mode when the record leaves the ground or is blocked). */
extern u32 D_80098844;
void func_80105FB0(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 a;
    s32 b;
    s32 h;
    s32 step;
    u16 t;

    if (*(u32 *)(s + 0x14) & 0x02000000) { /* PS1-layout */
        *(s16 *)(s + 8) = 0; /* PS1-layout */
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f64 = 0;
        *(u16 *)(s + 4) = 5; /* PS1-layout */
        *(s16 *)(s + 8) /* PS1-layout */ = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) /* PS1-layout */ * 16 + 0xA];
    case 1:
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 2;
            *(u16 *)(s + 4) = 5; /* PS1-layout */
        } else {
            return;
        }
    case 2:
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) <= 0) {
            arg0->state = 3;
            func_8001A050(0xB4, &arg0->pos);
            if (*(u16 *)s & 0x20) {
                *(u16 *)(s + 4) = arg0->f0D; /* PS1-layout */
                *(u16 *)s &= 0xFFDF;
            } else {
                *(u16 *)(s + 4) = 0x2D; /* PS1-layout */
            }
        }
        return;
    case 3:
        if (*(s16 *)(s + 4) < 4) { /* PS1-layout */
            arg0->state = 4;
            arg0->f64 = 0x100;
        }
    case 4:
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 5;
            arg0->fAC = arg0->fAC + 1;
            *(u16 *)(s + 4) = 0xA; /* PS1-layout */
            *(s16 *)(s + 8) = 0; /* PS1-layout */
        } else {
            if (*(u32 *)(s + 0x14) & 0x02000000) { /* PS1-layout */
                arg0->f09 = 6;
                ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout */
                return;
            }
            step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, arg0->f64);
            *(s16 *)(s + 0x44) = step; /* PS1-layout */
            arg0->f56 = (arg0->f56 + step) & 0xFFF;
            func_8002FEA4((u8 *)arg0, 0x300, 0, 0);
            *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0); /* PS1-layout */
            h = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix.y = (u32)h << 16;
            a = ((StgMove *)arg0)->pos.y;
            b = ((StgMove *)arg0)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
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
            return;
        }
    case 5:
        if (arg0->f03 & 0x20) {
            func_80031824((u8 *)arg0);
        }
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            *(s16 *)(s + 0x34) = 0x1E; /* PS1-layout */
            *(u16 *)s |= 1;
        }
        return;
    }
}

void func_8010738C(StgRec *arg0);
/* PS1-layout: the group at +0x328 counts the halfword at +4 down through phases 0-4 (walk up by -0x70 per step, wait, call func_8010738C, walk by the
 * tick times -0x20, then at the end set a flag and read the byte at +0xC of the row of D_80098844 (by the byte +2) selected by the halfword at +6); each walk step
 * moves the record, takes the ground height into y and resets the position from pos2/fix2 when it is more than 0x20 away from it. */
void func_801062D4(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 a;
    s32 b;
    s32 h;
    u16 t;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x15;
        *(u16 *)(s + 4) = 0xD; /* PS1-layout */
        *(s16 *)(s + 8) = 0; /* PS1-layout */
        func_8001A050(0xB1, &((StgMove *)arg0)->pos);
    case 1:
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 2;
            if (*(s16 *)(s + 6) != 0) { /* PS1-layout */
                *(u16 *)(s + 4) = 0; /* PS1-layout */
            } else {
                *(u16 *)(s + 4) = 0x10; /* PS1-layout */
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
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) <= 0) {
            arg0->state = 3;
            arg0->fAC = arg0->fAC + 1;
            *(u16 *)(s + 4) = 0xB; /* PS1-layout */
            func_8010738C(arg0);
        }
        return;
    case 3:
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s16)t < 0) {
            arg0->state = 4;
            *(u16 *)(s + 4) = 6; /* PS1-layout */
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
        t = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            b = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xC]; /* PS1-layout */
            *(u16 *)s |= 1;
            *(s16 *)(s + 0x34) = b; /* PS1-layout */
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80106560);

void func_80106868(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80106968);

extern u8 D_80114C64[];
extern u8 D_80114C58[];
s32 func_8004B414(u8 *);
void func_80106BA0(StgRec *arg0) {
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
            tab = D_80114C64;
            *(u32 *)(s + 0x3C) = PS1_A(tab);
            b = *tab;
            *(s16 *)(s + 2) = 7;
            *(u16 *)(s + 4) = b;
            *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xB];
        } else {
            arg0->f44 = 0x10;
            *(u32 *)(s + 0x3C) = PS1_A(D_80114C58);
            *(u16 *)(s + 4) = D_80114C58[0];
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
void func_80106E6C(StgRec *arg0) {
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
void func_80107110(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_801072C0);

u8 *func_80031518(void);
void func_8010738C(StgRec *arg0) {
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

extern StgPos D_80114C74;
s32 func_801074C4(StgRec *arg0) {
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
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_80114C74, (SVECTOR *)(s + 0x1C));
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80107788);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80107AF0);

s32 func_801083E4(StgRec *arg0);
extern u32 D_80114C88[];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

void func_80107EB8(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->f328 & 2) {
        func_801083E4(arg0);
    }
    PS1_FN(StgFn, D_80114C88[arg0->f09])(arg0);
    temp_v0 = arg0->f332;
    if (temp_v0 != 0) {
        arg0->f332 = (s16)(temp_v0 - 1);
    }
    if (!(arg0->f328 & 8)) {
        func_80051B68((u8 *)arg0, 3, -1, 0U);
    }
}

void func_80107F58(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    if (!(arg0->f0F & 0x40)) {
        func_80031988(PS1_P(u8, *(u32 *)&arg0->f378));
        func_80031988(PS1_P(u8, *(u32 *)&arg0->f37C));
        if (!(arg0->f0F & 2)) {
            func_80031824(PS1_P(u8, *(u32 *)&arg0->f374));
            func_80031988(PS1_P(u8, *(u32 *)&arg0->f380));
            func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x384)));
        }
    }
}

void func_80107FE4(StgRec *arg0) {
    s16 temp_v0;

    arg0->f330 = 0;
    *(u16 *)((u8 *)arg0 + 0x36E) = (u16) ((*(u16 *)((u8 *)arg0 + 0x36E) + 0x40) & 0xFFF); /* PS1-layout */
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_8010802C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_801081D0);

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
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80108498);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80108670);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80108808);

void func_8010911C(u8 *arg0) {
    func_80031824(arg0);
}

extern s8 Game_stage[];
void func_80032488(void *rec);
void func_8010913C(StgRec *arg0) {
    u8 *temp_s1;

    void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

    temp_s1 = (u8 *)arg0 + 0x64; /* PS1-layout */
    if (((u32)arg0->f80 <= 0x80000U) || (*(u16 *)Game_stage == 0x21D)) {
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_801091F8);

void func_801095C0(u8 *);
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
        func_801095C0((u8 *)arg0);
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

void func_8010944C(u8 *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_801094D4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109538);

void func_80109590(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_801095C0);

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_8010965C(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109768);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109878);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_801098C8);

s32 func_80031DCC(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4, s32 arg5);
extern u8 D_800B51CC[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
void func_80109B00(u8 *);
void func_80109C28(u8 *);
void func_80109990(StgRec *arg0) {
    if ((func_80031DCC((u8 *)arg0 + 0x1C /* PS1-layout */, arg0->f56, 0x400, D_800B51CC, D_800B5206[0], 0x400) == 0) || (arg0->f1DE == 0)) {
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
        func_80109B00((u8 *)arg0);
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
        func_80109C28((u8 *)arg0);
        return;
    }
    func_8010965C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109B00);

void func_80109BF4(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109C28);

extern u32 D_80114D14[];

void func_80109D7C(StgRec *arg0) {
    PS1_FN(StgFn, D_80114D14[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109DB8);

void func_80109E60(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_80109E7C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_80109EA4(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109EDC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_80109F78);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_8010A040);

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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80105FB0", func_8010A238);

void func_8010A41C(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

void func_8010A464(StgRec *arg0) {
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
