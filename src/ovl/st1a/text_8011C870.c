#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgqueue.h"
#include "ovl/st1a_decls.h"

void func_8011C870(StgRec *arg0) {
    s32 n;
    s32 i;
    StgFx *fx;
    u8 *o;
    u8 *s = (u8 *)arg0 + 0x440; /* PS1-layout: the s16 cursor at +0xCE (record offset 0x50E) */

    switch (arg0->f09) {
    case 0: /* stacked on default: with only three arms cc1 compiles a compare chain, not the original jump table */
    default:
        o = func_80031518();
        if (o != NULL) {
            ((ObjHdr *)o)->flag = 1;
            ((ObjHdr *)o)->kind = 0x33;
            o[3] = 0xFC; /* PS1-layout */
            *(s16 *)(o + 0x14) = 0xC8; /* PS1-layout */
            *(s16 *)(o + 0x16) = 0xC8; /* PS1-layout */
            *(s16 *)(o + 0x18) = 0xC8; /* PS1-layout */
            *(s16 *)(o + 0x1A) = 0x700; /* PS1-layout */
            o[0xB] = 0x20; /* PS1-layout; matching form: byte +0xB is stored before +0xA (forward order changes two lines) */
            o[0xA] = 0; /* PS1-layout */
        }
        func_8001A008(0x20C, 0, 0);
        func_8005D4E8();
        *(s16 *)(s + 0xCE) = 0; /* PS1-layout */
        arg0->f0B = 0x5A;
        arg0->f09 = arg0->f09 + 1;
        return;
    case 1:
        n = *(s16 *)(s + 0xCE) * 3; /* PS1-layout */
        for (i = n; i < n + 3; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f38 = *(StgPos *)((u8 *)arg0 + 0x180 + i * 8); /* PS1-layout: the walk runs past f180[10] (up to 15 positions) */
                fx->f38.x = (u16)(fx->f38.x - 0x80 + (rand() & 0xFF));
                fx->f38.y = (u16)(fx->f38.y - 0x80 + (rand() & 0xFF));
                fx->f38.z = (u16)(fx->f38.z - 0x80 + (rand() & 0xFF));
            }
        }
        *(s16 *)(s + 0xCE) = *(u16 *)(s + 0xCE) + 1; /* PS1-layout */
        if (*(s16 *)(s + 0xCE) >= 5) { /* PS1-layout */
            *(s16 *)(s + 0xCE) = 0; /* PS1-layout */
        }
        arg0->f0B = arg0->f0B - 1;
        if (arg0->f0B == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        if (arg0->f0B == 0xA) {
            func_8001DA8C(0x6C);
            return;
        }
        break;
    /* states 2..7 each advance alone; one stacked arm changes the register that holds arg0 (the duplicated arms are kept for the match) */
    case 2:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 3:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 4:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 5:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 6:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 7:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 8:
        break;
    }
}

void func_8011CAB4(StgRec *arg0) {
    u8 *temp_v0;
    u8 temp_v1;

    temp_v1 = arg0->state;
    if ((temp_v1 == 0) || (temp_v1 != 1)) { /* redundant == 0 test kept: it makes cc1 emit the original beqz/beq pair */
        temp_v0 = func_80031518();
        if (temp_v0 != NULL) {
            /* PS1-layout: initialize the allocated record at offsets 0, 2, 3, 0xA, 0xB, 0x14, 0x16, 0x18 and 0x1A. */
            temp_v0[0] = 1;
            temp_v0[2] = 0x33;
            temp_v0[3] = 0xFC;
            *(u16 *)&temp_v0[0x16] = 0x10;
            *(u16 *)&temp_v0[0x18] = 0x10;
            *(u16 *)&temp_v0[0x1A] = 0x500;
            *(u16 *)&temp_v0[0x14] = 0;
            temp_v0[0xB] = 0x1E;
            temp_v0[0xA] = 0;
        }
        arg0->f0B = 0x1E;
        arg0->state = arg0->state + 1;
        return;
    }
    arg0->f0B = arg0->f0B - 1;
    if (arg0->f0B == 0) {
        *(u16 *)((u8 *)arg0 + 0x4DE) = 0; /* PS1-layout */
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011CB80);

s32 func_8011E9E8(StgPos *);
extern s8 D_80132F10[];

void func_8011CE4C(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x440; /* PS1-layout: the sub-record at record offset 0x440 */
    StgFx *fx;
    s16 sp10[4];
    s32 r;

    switch (arg0->state) {
    case 0: /* stacked on default */
    default:
        *(StgPos *)s = ((PL_WORK *)D_800B51B0)->pos; /* PS1-layout */
        arg0->state = arg0->state + 1;
        return;
    case 1:
        r = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)s, arg0->f56 & 0xFFF, 0x80);
        if (r == 0) {
            *(u16 *)(s + 0x98) = 1; /* PS1-layout */
            s[0x9A] = 1; /* PS1-layout */
            s[0x9B] = 0; /* PS1-layout */
            if (!(rand() & 3)) {
                func_8001A050(0x1FC, &arg0->pos);
            }
            func_8001A050(0x1EB, &arg0->pos);
            arg0->state = arg0->state + 1;
            return;
        }
        arg0->f56 = arg0->f56 + r;
        return;
    case 2:
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56 & 0xFFF, 0x80);
        arg0->pos.y = arg0->pos.y + D_80132F10[arg0->fA4];
        arg0->f20 = (u32)arg0->pos.y << 16;
        if (arg0->fA7 < 0) {
            *(u16 *)(s + 0x98) = 1; /* PS1-layout */
            s[0x9A] = 2; /* PS1-layout */
            s[0x9B] = 0; /* PS1-layout */
            arg0->state = arg0->state + 1;
            return;
        }
        return;
    case 3:
        if (arg0->fA7 < 0) {
            func_8001A050(0x1EC, &arg0->pos);
            *(u16 *)(s + 0x98) = 1; /* PS1-layout */
            s[0x9A] = 3; /* PS1-layout */
            s[0x9B] = 0; /* PS1-layout */
            *(u16 *)(s + 0x9C) = 1; /* PS1-layout */
            *(u16 *)(s + 0xC8) = 0; /* PS1-layout */
            arg0->state = arg0->state + 1;
            return;
        }
        break;
    case 4:
        *(u16 *)(s + 0xC8) = *(u16 *)(s + 0xC8) + 1; /* PS1-layout */
        if (*(s16 *)(s + 0xC8) < 0xA) { /* PS1-layout */
            arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56 & 0xFFF, 0x20);
        }
        func_8002FEA4((u8 *)arg0, 0x400, 0, 0);
        if (func_8011E9E8(&arg0->pos) == 0) {
            func_8001A050(0x1ED, &arg0->pos);
            arg0->state = arg0->state + 1;
        }
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x1D;
            fx->f0E = 1;
            fx->f0D = 0;
            fx->f3 = 0x22;
            if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
                fx->f38 = *(StgPos *)((u8 *)arg0 + 0x1D8); /* PS1-layout */
            } else {
                fx->f38 = *(StgPos *)((u8 *)arg0 + 0x1F8); /* PS1-layout */
            }
            fx->f38.y = -0x1F;
            return;
        }
        break;
    case 5:
        *(u16 *)(s + 0x98) = 1; /* PS1-layout */
        s[0x9A] = 4; /* PS1-layout */
        s[0x9B] = 0; /* PS1-layout */
        *(u16 *)(s + 0x9C) = 0; /* PS1-layout */
        arg0->state = arg0->state + 1;
        return;
    case 6:
        arg0->pos.y = arg0->pos.y - 0xA;
        if (arg0->pos.y < -0x32) {
            arg0->pos.y = -0x33;
        }
        arg0->f20 = (u32)arg0->pos.y << 16;
        sp10[0] = arg0->pos.x * 2;
        sp10[1] = arg0->pos.y;
        sp10[2] = (arg0->pos.z * 2) - 0x400;
        r = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sp10, arg0->f56 & 0xFFF, 0x80);
        if ((arg0->fA7 < 0) && (r == 0) && (arg0->pos.y == -0x33)) {
            *(u16 *)(s + 0x98) = 1; /* PS1-layout */
            s[0x9A] = 0; /* PS1-layout */
            s[0x9B] = 0; /* PS1-layout */
            arg0->state = arg0->state + 1;
            return;
        }
        arg0->f56 = arg0->f56 + r;
        return;
    case 7:
        func_8002FEA4((u8 *)arg0, -0x1E0, 0, 0);
        if (func_8011EAC0((s16 *)&arg0->pos) != 0) {
            arg0->state = arg0->state + 1;
            return;
        }
        break;
    case 8:
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->f0B = 0;
        break;
    }
}

s32 func_8011EA54(s16 *);
extern s8 D_80132F20[28];

/* The sub-record at 0x440 of the record, as func_8011D240 uses it (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    StgPos pos;      /* 0x00 */
    u8 pad8[0x90];
    s16 f98;         /* 0x98 */
    u8 f9A;          /* 0x9A */
    u8 f9B;          /* 0x9B */
    s16 f9C;         /* 0x9C */
    u8 pad9E[0x6];
    s16 fA4;         /* 0xA4 */
    s16 fA6;         /* 0xA6 */
    StgPos fA8;      /* 0xA8 */
    VECTOR fB0;      /* 0xB0 */
    s16 fC0;         /* 0xC0 */
    u8 padC2[0x2];
    s16 fC4;         /* 0xC4 */
} StgChaseSub;
PS1_LAYOUT(StgChaseSub, 0xC8);

/* The shot object func_80031518 hands out, as func_8011D240 fills it (PS1-layout: offsets in the comments). */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad01;
    u8 f02;          /* 0x02 */
    u8 f03;          /* 0x03 */
    u8 pad04[0x84];
    s32 f88;         /* 0x88 */
    MATRIX f8C;      /* 0x8C */
    StgPos fAC;      /* 0xAC */
} StgChaseShot;
PS1_LAYOUT(StgChaseShot, 0xB4);

void func_8011D240(StgRec *arg0) {
    StgChaseSub *sub;
    SVECTOR v;
    StgChaseShot *o; /* the player record is read through ((PL_WORK *)D_800B51B0) at each use: a PL_WORK * local takes another saved register */
    s32 step;
    u16 py; /* matching form: an unsigned halfword local gives the lhu/sh/sll of the original (a signed one sign-extends) */
    s32 t;
    s32 k;
    s32 x; /* matching forms: x, y, z are word locals so the three halfword loads are lh, as in the original (a direct halfword copy compiles to lhu) */
    s32 y;
    s32 z;

    sub = (StgChaseSub *)((u8 *)arg0 + 0x440); /* PS1-layout */
    switch (arg0->state) {
    case 0:
    default:
        sub->fA4 = 0;
        sub->fA6 = 0;
        arg0->state = arg0->state + 1;
        return;
    case 1:
        sub->pos = ((PL_WORK *)D_800B51B0)->pos;
        arg0->state = arg0->state + 1;
        return;
    case 2:
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        if (step != 0) {
            arg0->f56 = arg0->f56 + step;
            return;
        }
        if (!(rand() & 3)) {
            func_8001A050(0x200, &arg0->pos);
        }
        sub->f98 = 1;
        sub->f9A = 0x11;
        sub->f9B = 0;
        arg0->state = arg0->state + 1;
        return;
    case 3:
        if (arg0->fA4 >= 0x10) {
            arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56 & 0xFFF, 0x80);
            if (arg0->fA4 == 0x10) {
                func_8001A050(0x1EE, &arg0->pos);
                v.vx = sub->pos.x - arg0->pos.x;
                v.vy = sub->pos.y - arg0->pos.y;
                v.vz = sub->pos.z - arg0->pos.z;
                SquareRoot0(v.vx * v.vx + v.vy * v.vy + v.vz * v.vz);
                sub->fA8 = arg0->pos;
                sub->fC0 = 0;
                sub->fC4 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x800);
                return;
            }
            sub->fC0 = sub->fC0 + 1;
            if (sub->fC0 >= 0x14) {
                sub->fA4 = sub->fA4 + 1;
                if (func_8011EAC0((s16 *)&arg0->pos) != 0) {
                    func_8001A050(0x1F0, &arg0->pos);
                    sub->f98 = 1;
                    sub->f9A = 0x12;
                    sub->f9B = 0;
                    func_800398F8(0x28, 0x64, 0xFA0, (s16 *)&arg0->pos);
                    sub->f9C = 2;
                    arg0->state = arg0->state + 1;
                } else if (sub->fA4 == 2) { /* the three arms repeat the same calls and stores: one shared copy compiles differently (kept apart for the match) */
                    func_8001A050(0x1EF, &arg0->pos);
                    sub->f98 = 1;
                    sub->f9A = 0x13;
                    sub->f9B = 0;
                    func_800398F8(0x28, 0x64, 0xFA0, (s16 *)&arg0->pos);
                    sub->f9C = 2;
                    arg0->state = 6;
                } else {
                    func_8001A050(0x1EF, &arg0->pos);
                    sub->f98 = 1;
                    sub->f9A = 0x13;
                    sub->f9B = 0;
                    func_800398F8(0x28, 0x64, 0xFA0, (s16 *)&arg0->pos);
                    sub->f9C = 2;
                    arg0->state = 5;
                }
            }
            t = sub->fC0;
            k = 0x14 - t;
            arg0->f1C = (u32)((sub->pos.x * t + sub->fA8.x * k) / 20) << 0x10;
            arg0->f24 = (u32)((sub->pos.z * t + sub->fA8.z * k) / 20) << 0x10;
            arg0->f20 = (t * 0x70000) * t - t * 0x8C0000 + 0xFFFF0000;
            x = *(s16 *)((u8 *)arg0 + 0x1E); /* PS1-layout: the high halfword of f1C */
            y = *(s16 *)((u8 *)arg0 + 0x22); /* PS1-layout: the high halfword of f20 */
            z = *(s16 *)((u8 *)arg0 + 0x26); /* PS1-layout: the high halfword of f24 */
            arg0->pos.x = x;
            arg0->pos.y = y;
            arg0->pos.z = z;
            return;
        }
        if (func_8011EA54((s16 *)&((PL_WORK *)D_800B51B0)->pos) != 0) {
            sub->pos = ((PL_WORK *)D_800B51B0)->pos;
        } else {
            sub->fB0.vx = -((PL_WORK *)D_800B51B0)->pos.x;
            sub->fB0.vy = ((PL_WORK *)D_800B51B0)->pos.y;
            sub->fB0.vz = 0x400 - ((PL_WORK *)D_800B51B0)->pos.z;
            VectorNormalS(&sub->fB0, &v);
            sub->pos.x = ((PL_WORK *)D_800B51B0)->pos.x + ((v.vx * 0x19) >> 10);
            sub->pos.y = ((PL_WORK *)D_800B51B0)->pos.y + ((v.vy * 0x19) >> 10);
            sub->pos.z = ((PL_WORK *)D_800B51B0)->pos.z + ((v.vz * 0x19) >> 10);
        }
        py = arg0->pos.y + D_80132F20[arg0->fA4];
        arg0->pos.y = py;
        arg0->f20 = (u32)py << 0x10;
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        return;
    case 4:
        if (arg0->fA4 < 0x18) {
            o = (StgChaseShot *)func_80031518();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x33;
                o->f03 = 0xFF;
                o->f88 = arg0->f88;
                o->fAC = *(StgPos *)((u8 *)arg0 + 0x1F8); /* PS1-layout */
                o->fAC.w = 0xF;
                o->f8C = *(MATRIX *)((u8 *)arg0 + 0x420); /* PS1-layout */
            }
        }
        if (func_8011F150(arg0, -5) != 0) {
            if (arg0->fA7 < 0) {
                sub->f98 = 1;
                sub->f9A = 0;
                sub->f9B = 0;
                sub->f9C = 0;
                arg0->state = 0xF;
            }
        }
        return;
    case 5:
        if (func_8011EA54((s16 *)&((PL_WORK *)D_800B51B0)->pos) != 0) {
            sub->pos = ((PL_WORK *)D_800B51B0)->pos;
        } else {
            sub->fB0.vx = -((PL_WORK *)D_800B51B0)->pos.x;
            sub->fB0.vy = ((PL_WORK *)D_800B51B0)->pos.y;
            sub->fB0.vz = 0x400 - ((PL_WORK *)D_800B51B0)->pos.z;
            VectorNormalS(&sub->fB0, &v);
            sub->pos.x = ((PL_WORK *)D_800B51B0)->pos.x + ((v.vx * 0x19) >> 10);
            sub->pos.y = ((PL_WORK *)D_800B51B0)->pos.y + ((v.vy * 0x19) >> 10);
            sub->pos.z = ((PL_WORK *)D_800B51B0)->pos.z + ((v.vz * 0x19) >> 10);
        }
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        func_8011F150(arg0, 0);
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9B = 0x10;
            sub->f9A = 0;
            arg0->state = 3;
        }
        return;
    case 6: /* the tail below repeats case 5's (a shared tail compiles differently, kept apart for the match) */
        sub->pos.y = -1;
        sub->pos.x = 0;
        sub->pos.z = 0x400;
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        func_8011F150(arg0, 0);
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9B = 0x10;
            sub->f9A = 0;
            arg0->state = 3;
        }
        return;
    case 7: /* empty arms keep the jump table at 16 entries */
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        break;
    case 15:
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->f0B = 0;
        break;
    }
}

void func_8011DA38(StgRec *arg0) {
    StgSub440 *sub;
    s32 step;
    StgEffObj *obj;
    StgPos *target;
    VECTOR dir;
    s16 y;
    u8 st;
    u8 a4;

    st = arg0->state;
    sub = (StgSub440 *)((u8 *)arg0 + 0x440); /* PS1-layout */
    switch (st) {
    case 0:
    default:
        sub->pos = ((PL_WORK *)D_800B51B0)->pos;
        arg0->state = arg0->state + 1;
        return;
    case 1:
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        if (step != 0) {
            arg0->f56 = arg0->f56 + step;
            return;
        }
        func_8001A050(0x1F1, &arg0->pos);
        sub->f98 = 1;
        sub->f9A = 5;
        sub->f9B = 0;
        arg0->state = arg0->state + 1;
        return;
    case 2:
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56 & 0xFFF, 0x80);
        y = arg0->pos.y + D_80132F3C[arg0->fA4];
        arg0->pos.y = y;
        arg0->f20 = (u32)(s32)y << 0x10;
        if (arg0->fA7 < 0) {
            func_8001A050(0x1FF, &arg0->pos);
            func_8001A050(0x1F2, &arg0->pos);
            sub->f98 = 1;
            sub->f9A = 6;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        return;
    case 3:
        if (arg0->fA4 == 2) {
            func_8001A050(0x1F3, &arg0->pos);
        }
        a4 = arg0->fA4;
        if (((u32)(a4 - 2) < 9U) && !(a4 & 1)) {
            obj = (StgEffObj *)func_80031518();
            if (obj != NULL) {
                target = (StgPos *)((u8 *)arg0 + 0x1D8); /* PS1-layout */
                obj->f00 = 1;
                obj->f02 = 0x32;
                obj->f03 = 3;
                dir.vx = target->x - arg0->pos.x;
                dir.vy = 0;
                dir.vz = target->z - arg0->pos.z;
                VectorNormalS(&dir, &obj->dir);
                obj->pos = *target;
                obj->pos.y = -2;
            }
        }
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 7;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 4:
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 0;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 5:
        if (func_8011F150(arg0, -5) != 0) {
            arg0->f09 = 1;
            arg0->state = 0;
            arg0->f0B = 0;
        }
        break;
    case 6:
    case 7:
    case 8:
        break;
    }
}

void func_8011DCD8(StgRec *arg0) {
    StgSub440 *sub;
    s32 step;
    StgEffObj *obj;
    u8 st;
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    st = arg0->state;
    sub = (StgSub440 *)((u8 *)arg0 + 0x440); /* PS1-layout */
    switch (st) {
    case 0:
    default:
        sub->pos = *(StgPos *)D_800B51C4;
        arg0->state = arg0->state + 1;
        return;
    case 1:
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        if (step != 0) {
            arg0->f56 = arg0->f56 + step;
            return;
        }
        sub->f98 = 1;
        sub->f9A = 0xF;
        sub->f9B = 0;
        arg0->state = arg0->state + 1;
        obj = (StgEffObj *)func_80031518();
        if (obj != NULL) {
            sub->fD8 = PS1_A(obj);
            obj->f00 = 1;
            obj->f02 = 0x33; /* store order kept for the match (it fixes which registers hold 1 and 0x33) */
            obj->f03 = 1;
            obj->fB8 = PS1_A(D_800B5558);
            obj->fD4 = PS1_A(arg0);
            return;
        }
        return;
    case 2:
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56 & 0xFFF, 0x80);
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 0x10;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 3:
        if (arg0->fA4 == 9) {
            func_8001A050(0x1FD, &arg0->pos);
            PS1_P(StgEffObj, sub->fD8)->fC = 1;
        }
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 0;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 4:
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->f0B = 0;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011DE9C);

void func_8011E9D0(StgRec *arg0) {
    arg0->f08 = 2;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011E9E8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011EA54);

s32 func_8011EAC0(s16 *arg0) {
    s32 dx = arg0[0];
    s32 dy = arg0[2] - 0x400;

    return (dx * dx + dy * dy) <= 0xC5C0F;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011EAFC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011ED6C);

s32 func_8011F150(StgRec *arg0, s32 arg1) {
    s16 temp_v0;
    s32 var_a2;

    temp_v0 = (u16)arg0->pos.y + arg1;
    arg0->pos.y = temp_v0;
    var_a2 = 0;
    if (temp_v0 < -0x32) {
        arg0->pos.y = -0x33;
        var_a2 = 1;
    }
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    return var_a2;
}

s32 func_8011F1AC(StgRec *arg0, s32 arg1) {
    s16 temp_v0;
    s32 var_a2;

    temp_v0 = (u16)arg0->pos.y + arg1;
    arg0->pos.y = temp_v0;
    var_a2 = 0;
    if (temp_v0 >= -1) {
        arg0->pos.y = -1;
        var_a2 = 1;
    }
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    return var_a2;
}

void func_8011F208(void) {
    StgEffObj *temp_v0;

    temp_v0 = (StgEffObj *)func_80031518();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 1;
        ((ObjHdr *)temp_v0)->kind = 0x32;
        temp_v0->f03 = 1;
        temp_v0->pos = *(StgPos *)D_800B51C4;
        temp_v0->pos.y = (u16)((u16)temp_v0->pos.y - 0x3E8);
    }
}

StgRec *func_8011F27C(void) {
    StgRec *r = (StgRec *)func_80031498();
    s16 v;

    if (r != NULL) {
        r->f00 = 1;
        r->f02 = 0x16;
        r->pos.y = -0x33;
        r->pos.z = 0x400;
        r->pos.x = 0;
        r->f04 = 0;
        r->f58 = 0;
        r->f56 = 0;
        r->f54 = 0;
        r->f48 = 0;
        r->f46 = 0;
        r->f44 = 0;
        r->f06 |= 0x20;
        ((StgMove *)r)->fix.x = (u32)r->pos.x << 16;
        ((StgMove *)r)->fix.y = (u32)r->pos.y << 16;
        ((StgMove *)r)->fix.z = (u32)r->pos.z << 16;
        ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
        func_8005D7C0();
        v = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[8] << 8; /* PS1-layout: entry of the table, byte +8 */
        r->f6E = v;
        r->fB0 = v;
        r->fB2 = v;
        func_8005D620((u8 *)r, 0, 0, 0x81, 0x806468);
        func_8005D4D4();
    } else {
        return NULL; /* the return in each arm (null arm first) keeps the early-out layout */
    }
    return r;
}

void func_8011F3E0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 temp_a1;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *) arg0, NULL);
        *(s32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout: a word store over f44 and f46 */
        *(s32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout: a word store over f48 and f4A */
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word store over f15C and f15E */
        arg0->f78 = 0;
        func_800322A8((u8 *) arg0, 0x14, 0);
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->f0E = 0;
        arg0->f0F = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
        return;
    case 1:
        temp_a1 = arg0->f44;
        if (temp_a1 != 0) {
            func_8002FEA4((u8 *) arg0, temp_a1, 0, 0);
        }
        if (arg0->f0C == 0) {
            func_80032488((u8 *) arg0);
            return;
        }
        func_800322A8((u8 *) arg0, (s32) arg0->f0D, 0);
        arg0->f0C = 0;
        return;
    }
}

void func_8011F4DC(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80133078[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011F578);

void func_8011F73C(StgRec *arg0) {
    s32 idx;
    s32 r;
    u8 flags;
    u8 cnt;

    flags = arg0->f0F;
    cnt = arg0->f0B - 1;
    arg0->f0B = cnt;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - cnt) % 6;
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_80133060[idx * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80133061[idx * 2]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_8013306C[idx * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8013306D[idx * 2]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if ((arg0->f0B != 0) && (arg0->pos.y < 0)) {
        arg0->f44 = arg0->f44 + arg0->f4C;
        arg0->f46 = arg0->f46 + arg0->f4E;
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C = arg0->f1C + (s32)((u32)(s32)arg0->f44 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        arg0->f20 = arg0->f20 + (s32)((u32)(s32)arg0->f46 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        arg0->f24 = arg0->f24 + (s32)((u32)(s32)arg0->f48 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)&arg0->pos);
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) & 0x02000000) { /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    r = func_80049C24((u8 *)arg0);
    if (r != 0) {
        arg0->f08 = arg0->f08 + 1;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(r, 0x28);
    }
}

void func_8011F9A4(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (arg0->f0F & 1) {
            func_8011FA10(arg0, fx);
            arg0->f00 = 0;
        } else {
            func_8011FA50(arg0, fx);
            arg0->f00 = 0;
        }
    } else {
        arg0->f00 = 0;
    }
    func_800318D8((u8 *)arg0);
}

void func_8011FA10(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8011FA50(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

void func_8011FA80(StgRec *arg0) {
    PS1_FN(StgFn, D_80133084[arg0->f08])(arg0);
}

void func_8011FABC(StgRec *arg0) {
    StgMove *m;
    u16 temp_a0;
    u16 temp_a1;
    u16 temp_v1;

    m = (StgMove *)arg0;
    temp_v1 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a1 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0E = 0x18;
    arg0->pos.x = temp_v1;
    *(s16 *)((u8 *)arg0 + 0x90) = temp_v1; /* PS1-layout */
    arg0->pos.y = temp_a0;
    *(s16 *)((u8 *)arg0 + 0x92) = temp_a0; /* PS1-layout */
    arg0->pos.z = temp_a1;
    *(s16 *)((u8 *)arg0 + 0x94) = temp_a1; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    arg0->fCC = ratan2(*D_800B51C4 - arg0->pos.x, *D_800B51C8 - arg0->pos.z);
}

void func_8011FB90(StgRec *arg0) {
    StgRec *anchor;
    StgFx *fx;
    s8 left;

    anchor = (StgRec *)func_80036294((s8)arg0->f0F);
    fx = (StgFx *)func_80031618();
    if (fx != 0) {
        fx->kind = 1;
        fx->f2 = 0x13;
        fx->f3 = 0;
        fx->f0C = arg0->f01;
        fx->f0D = arg0->f0D;
        fx->f28 = arg0->fCC;
        fx->f1C = *(u16 *)((u8 *)anchor + 0x188); /* PS1-layout */
        fx->f1E = *(u16 *)((u8 *)anchor + 0x18A); /* PS1-layout */
        fx->f20 = *(u16 *)((u8 *)anchor + 0x18C); /* PS1-layout */
        arg0->f0C = arg0->f0C + 1;
        left = arg0->f0E - 1;
        arg0->f0E = left;
        if (left == 0) {
            arg0->f08 = arg0->f08 + 1;
        }
    }
    arg0->f0D = arg0->f0D + 1;
}

void func_8011FC74(StgRec *arg0) {
    if (arg0->f0C == 0) {
        func_800318D8((u8 *)arg0);
    }
}

void func_8011FCA4(StgRec *arg0) {
    PS1_FN(StgFn, D_80133090[arg0->f08])(arg0);
}

void func_8011FCE0(StgRec *arg0) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    arg0->f88 = 0x3D08000E;
    arg0->f8C = 0x2C808080;
    arg0->f10 = 0;
    arg0->f78 = 0;
    arg0->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    mode = arg0->f03;
    *((u8 *)arg0 + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f0D = 0x14;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)arg0 + 0x98) = 0x30; /* PS1-layout */
        arg0->f8C = 0x2C8080FF;
        arg0->f0D = 0x28;
        /* fallthrough */
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0x78;
        arg0->f0E = 0;
        arg0->f44 = (u32)(-rsin(arg0->f64) * 9) >> 10;
        arg0->f46 = (pl->f3EA - arg0->pos.y) / ((func_80030254((u8 *)arg0, (StgRec *)pl) + 0x24) / 36);
        arg0->f48 = (u32)(-rcos(arg0->f64) * 9) >> 10;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        break;
    case 1:
        arg0->f08 = 2;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f56 = (u16)arg0->f64;
        break;
    case 2:
        arg0->f08 = 3;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f44 = (s32)((u32)(u8)arg0->f0C << 24) >> 20;
        arg0->f56 = (u16)arg0->f64;
        break;
    }
    if (func_80049C24((u8 *)arg0) != 0) {
        func_800318D8((u8 *)arg0);
    }
    arg0->f9C = 0;
    func_8001A050(0x1AF, &arg0->pos);
}

extern u8 D_801330A4[8];
extern u8 D_801330A5[7];

void func_8011FFAC(StgRec *arg0) {
    StgFx *fx;
    s8 cnt; /* narrow, as the original (lb, then sll 24 for the test): an s32 changes 14 lines and shrinks the function from 604 to 592 bytes */
    s32 s;
    s32 t;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B = arg0->f0B - 1; /* stored, then tested from the register: a cached local changes 11 lines and shrinks the function from 604 to 596 bytes */
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        t = arg0->state;
        if (t == 6) {
            s = 0;
        } else {
            s = t + 2;
        }
        arg0->state = s;
        *((u8 *)arg0 + 0x96) = D_801330A4[s & 0xFF]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_801330A5[arg0->state]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
        ((StgMove *)arg0)->fix.x += (u32)(s32)(arg0->f44 + arg0->f4C) << 16;
        ((StgMove *)arg0)->fix.y += (u32)(s32)arg0->f46 << 16;
        ((StgMove *)arg0)->fix.z += (u32)(s32)(arg0->f48 + arg0->f50) << 16;
        func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&((StgMove *)arg0)->pos);
        cnt = arg0->f0E;
        if (cnt != 0) {
            cnt = cnt - 1;
            arg0->f0E = cnt;
        }
        if (cnt == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
                fx->f1E = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
                fx->f20 = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
                arg0->f0E = 2;
            }
        }
        *(u16 *)((u8 *)arg0 + 0x90) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = ((StgMove *)arg0)->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = ((StgMove *)arg0)->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *((u8 *)arg0 + 0x96) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x40; /* PS1-layout */
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&((StgMove *)arg0)->pos, *(u16 *)((u8 *)arg0 + 0x98) /* PS1-layout */ + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C, arg0->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    arg0->f9C = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120208);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120420);

void func_80120638(u8 *arg0) {
    func_800318D8(arg0);
}

s32 func_80120658(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_8012067C(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

void func_801206A0(StgRec *r) {
    s32 h;
    s32 y;
    s32 t;
    s32 d;
    s32 lim;
    u8 *sub;
    s32 pad[2];

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f78 = PS1_A(D_801330AC);
    r->f74 = 1;
    r->f0C = 0;
    r->f44 = 0;
    r->f56 = rand() & 0xFFF;
    sub = (u8 *)r + 0xCC; /* PS1-layout: the sub-record starts at +0xCC */
    r->fB4 = 0x808080;
    r->fE4 = 0x02000000;
    func_80036478(sub, 1, -0x60);
    r->fEC = 0;
    r->fE8 = 0;
    r->fDC = rand() & 0xFFF;
    h = func_80048E6C((u8 *)r);
    lim = (s16)h - 0x82;
    y = r->pos.y;
    t = y;
    r->fDE = h;
    if (lim < y) {
        /* The two arms are identical on purpose: the split makes the compiler copy the y value into its own register. */
        if (t) {
            r->pos.y = h - 0x82;
            d = 0x82;
        } else {
            r->pos.y = h - 0x82;
            d = 0x82;
        }
    } else {
        d = t - h;
    }
    r->fE0 = d;
    /* PS1-layout: halfword 0x16 of the sub-record at +0xCC */
    ((s16 *)(sub + 0x16))[0] = -0x82;
    r->f08++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801207A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120950);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120C54);

void func_80120D40(StgRec *arg0) {
    u32 temp_v1;
    StgSubCC *temp_s1;

    temp_v1 = arg0->fE8;
    temp_s1 = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */
    if (temp_v1 != 0) {
        if (temp_v1 & 0x20000000) {
            arg0->f0C = 1;
            arg0->f09 = 2;
            arg0->f66 = func_8001E83C(0, 0, *(s16 *)&arg0->fF0, *(s16 *)&arg0->fF4); /* PS1-layout */
        }
        if (arg0->fE8 & 0x02000000) {
            arg0->f09 = 2;
        }
        temp_v1 = arg0->fE8;
        if ((temp_v1 & 0x08000000) && (temp_v1 & (~0U >> 8))) {
            arg0->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_801330B8[arg0->f09])(arg0);
    func_800341BC((u8 *)arg0 + 0x14 /* PS1-layout: the address of pos (+0x14) passed to func_800341BC as a byte pointer */, 0x20, 0, 0x8000, arg0->f01, (u8 *)temp_s1 + 0x1C /* PS1-layout: the address of +0x1C of the sub-record at +0xCC (fE8) passed to func_800341BC as a byte pointer */, 0x04080000, 0x800000, 0);
    temp_s1->f1C = 0;
}

void func_80120E50(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

void func_80120E70(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sp10[8];
    MATRIX *temp_s1;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_a1;
    s32 temp_e6;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_v0 = arg0->f1C;
    temp_v1 = (s32)arg0->f20;
    temp_a0 = (s32)arg0->f24;
    temp_a1 = (s32)arg0->f28;
    arg0->f34 = temp_v0;
    *(s32 *)((u8 *)arg0 + 0x38) = temp_v1; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = temp_a0; /* PS1-layout */
    arg0->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54); /* PS1-layout */
    PS1_FN(StgFn, D_801330C4[arg0->f08])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    temp_e6 = *(s16 *)((u8 *)arg0 + 0xE6); /* PS1-layout */
    arg0->f8C = 0x1000;
    arg0->f90 = 0;
    arg0->f94 = 0x1000;
    arg0->f98 = 0;
    arg0->f9C = 0x1000;
    arg0->fA0 = 0;
    *(s32 *)((u8 *)arg0 + 0xA4) = 0; /* PS1-layout */
    arg0->fA8 = 0;
    *(s32 *)((u8 *)arg0 + 0x100) = temp_e6; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0xFC) = temp_e6; /* PS1-layout */
    arg0->fF8 = temp_e6;
    ScaleMatrix(temp_s1, (VECTOR *)((u8 *)arg0 + 0xF8)); /* PS1-layout */
    sp10[0] = 0x1000;
    sp10[1] = 0;
    sp10[2] = 0x1000;
    sp10[3] = 0;
    sp10[4] = 0x1000;
    sp10[5] = 0;
    sp10[6] = 0;
    sp10[7] = 0;
    RotMatrix((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)sp10); /* PS1-layout */
    MulMatrix(temp_s1, (MATRIX *)sp10);
    if (*(u8 *)arg0 & 2) {
        func_8002CA10((u8 *)arg0 + 0xAC, 0x30, 0x200, arg0->f56); /* PS1-layout */
    }
}

void func_80120FEC(StgRec *arg0) {
    PS1_FN(StgFn, D_801330DC[arg0->f08])(arg0);
}

void func_80121028(StgRec *arg0) {
    s32 i;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0F = 0;
    arg0->f00 |= 0x46;
    func_80121164(arg0);
    arg0->fB4 = 0x02202020;
    func_8002F9C4((u8 *)arg0, NULL);
    for (i = 15; i >= 0; i--) {
        *(u32 *)((u8 *)arg0 + 0xCC + 4 * i) = 0; /* PS1-layout */
    }
    *(u32 *)&arg0->f78 = PS1_A(&D_801330D0);
    func_80121418(arg0);
}

void func_801210B8(StgRec *arg0) {
    s8 temp_v0; /* narrow copy of the speed byte: keeps the original's register copy */
    s32 ret;

    temp_v0 = *(s8 *)&arg0->f0F;
    arg0->f0F = (temp_v0 >= 0x40) ? 0x40 : temp_v0 + 8;
    if (*(s8 *)&arg0->f0E != 0) {
        func_800318D8((u8 *)arg0);
        return;
    }
    ret = func_80121710(arg0);
    if (ret != 0) {
        arg0->f0F = ret;
    }
    if (func_801218D0(arg0) != 0) {
        arg0->fB4 = 0x02404040;
    } else {
        arg0->fB4 = 0x02202020;
    }
    func_80121164(arg0);
    func_80121418(arg0);
}

void func_80121164(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    MATRIX *mat = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    u8 *obj;
    MATRIX base;
    VECTOR vec;
    SVECTOR rot;
    StgPos opos;
    s32 hx;
    s32 hy;
    s32 hz;

    obj = func_80036294(arg0->f0C);
    base = *(MATRIX *)(obj + 0x8C); /* PS1-layout */
    opos = *(StgPos *)(obj + 0x14); /* PS1-layout */
    *(s32 *)&mat->m[0][0] = 0x1000; /* a word over m[0][0] and m[0][1] (the plain field store f8C is scheduled 3 instructions later, 2 lines differ) */
    arg0->f90 = 0;
    arg0->f94 = 0x1000;
    arg0->f98 = 0;
    arg0->f9C = 0x1000;
    mat->t[0] = 0;
    mat->t[1] = 0;
    mat->t[2] = 0;
    rot.vx = 0x400;
    rot.vy = 0;
    rot.vz = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0xF) << 8;
    RotMatrixYXZ(&rot, mat);
    vec.vz = 0x1000;
    vec.vy = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mat, &vec);
    MulMatrix2(&base, mat);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mat, &rot, &vec);
    arg0->f44 = vec.vx * 15;
    arg0->f46 = vec.vy * 15;
    arg0->f48 = vec.vz * 15;
    m->fix.x = ((u32)(s32)opos.x << 16) + ((u32)(s32)arg0->f44 << 8);
    m->fix.y = ((u32)(s32)opos.y << 16) + ((u32)(s32)arg0->f46 << 8);
    m->fix.z = ((u32)(s32)opos.z << 16) + ((u32)(s32)arg0->f48 << 8);
    hx = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    hy = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    hz = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    m->pos.x = hx;
    *(u16 *)((u8 *)arg0 + 0xAC) = hx; /* PS1-layout */
    m->pos.y = hy;
    arg0->fAE = hy;
    m->pos.z = hz;
    arg0->fB0 = hz;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    /* vec is read again here, not cached in a local: caching vec.vx/vy/vz changes 10 to 16 lines and shrinks the function from 692 to 680-684 bytes */
    arg0->f44 = (u32)(vec.vx * 0x2F) >> 1;
    arg0->f46 = (u32)(vec.vy * 0x2F) >> 1;
    arg0->f48 = (u32)(vec.vz * 0x2F) >> 1; /* vec.vz read again: a cached local changes 16 lines, 692 -> 680 bytes */
    vec.vy = 0x1400;
    vec.vx = 0x1400;
    vec.vz = (u32)(s32)*(s8 *)&arg0->f0F << 6; /* a signed byte (lb) of the unsigned field */
    ScaleMatrix(mat, &vec);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121418);

s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);
u8 *func_80031618(void);

s32 func_80121710(StgRec *arg0) {
    StgFx *fx;
    StgPos32 step; /* a struct, as the original: it lives on the stack (sp+0x10, reloaded every iteration) */
    StgPos at;
    StgPos from;
    u8 i; /* narrow step count, as the original (andi 0xFF): a u32 or s32 changes 34-38 lines and shrinks the function from 448 to 440 bytes */
    s32 sx;
    s32 sy;
    s32 sz;

    PS1_RESIDUE(at.w); /* func_80049C54 copies eight bytes from each point, so the unwritten fourth halfword is read */
    PS1_RESIDUE(from.w);
    step.x = (s32)((u32)arg0->f44 << 8);
    step.y = (s32)((u32)arg0->f46 << 8);
    step.z = (s32)((u32)arg0->f48 << 8);
    for (i = 0; i < (s8)arg0->f0F; i++) {
        sx = step.x;
        sy = step.y;
        sz = step.z;
        at.x = (((StgMove *)arg0)->fix.x + sx * (u8)(i + 1)) >> 16;
        at.y = (((StgMove *)arg0)->fix.y + sy * (u8)(i + 1)) >> 16;
        at.z = (((StgMove *)arg0)->fix.z + sz * (u8)(i + 1)) >> 16;
        from.x = (((StgMove *)arg0)->fix.x + sx * i) >> 16;
        from.y = (((StgMove *)arg0)->fix.y + sy * i) >> 16;
        from.z = (((StgMove *)arg0)->fix.z + sz * i) >> 16;
        if (func_80049C54((u8 *)&at, (u8 *)&from, &D_801330D0, 0xFFFF) != 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x1E;
                fx->f3 = 1;
                fx->f1C = from.x;
                fx->f1E = from.y;
                fx->f20 = from.z;
            }
            return i + 1;
        }
    }
    return 0;
}

s32 func_801218D0(StgRec *arg0) {
    s8 n = arg0->f0F;
    u8 i; /* matching: a byte index (an s32 i changes 13 lines and the size, though the bound is below 0x100) */

    for (i = 0; i < n / 8; i++) {
        if (*(u32 *)((u8 *)arg0 + 0xCC + i * 8) /* PS1-layout */ & ((u32)0xFF << PSX_TAG_LEN_SHIFT)) {
            return 1;
        }
    }
    return 0;
}

void func_8012192C(StgRec *arg0) {
    PS1_FN(StgFn, D_8013310C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121968);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121C14);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121ED4);

void func_80122000(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, 0x40, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, 0x04000040, 0, 0x80);
    arg0->fC4 = 0;
}

void func_80122064(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f38.x = arg0->pos.x;
        fx->f38.y = arg0->pos.y;
        fx->f38.z = arg0->pos.z;
    }
}

void func_801220D0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgPos *ang;
    StgFx *fx;
    u16 temp_a0;
    u16 temp_v0;
    u16 temp_v1;

    if (func_80048EA4((u8 *)&m->pos, 0, 0, 0xFFFF) < -0x11) {
        func_800318D8((u8 *)arg0);
        return;
    }
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    ang = (StgPos *)((u8 *)arg0 + 0x44); /* PS1-layout */
    m->fix.x = m->fix.x + (s32)((u32)ang->x << 0xC);
    m->fix.y = m->fix.y + (s32)((u32)ang->y << 0xC);
    m->fix.z = m->fix.z + (s32)((u32)ang->z << 0xC);
    temp_v0 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_v1 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    m->pos.x = temp_v0;
    *(s16 *)((u8 *)arg0 + 0xAC) = temp_v0; /* PS1-layout */
    m->pos.y = temp_v1;
    arg0->fAE = temp_v1;
    m->pos.z = temp_a0;
    arg0->fB0 = temp_a0;
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x1D;
        fx->f0D = 0;
        if (arg0->f03 == 2) {
            fx->f0E = 0;
        } else {
            fx->f0E = 1;
        }
        fx->f3 = 2;
        fx->f38.x = (u16)m->pos.x;
        fx->f38.y = (u16)m->pos.y;
        fx->f38.z = (u16)m->pos.z;
    }
}

void func_8012222C(StgRec *arg0) {
    PS1_FN(StgFn, D_80133134[arg0->f08])(arg0);
}

/* The 8-byte record func_80036B00 (src/main/game_800358F0.c) fills: four halfwords, the same type as its definition. */
typedef struct {
    s16 w0;
    s16 w2;
    s16 w4;
    u16 w6;
} CopyRec;
PS1_LAYOUT(CopyRec, 8);
void func_80036B00(CopyRec *arg0);
extern u8 D_8013311C[];
void func_80122CC8(StgRec *arg0);

void func_80122268(StgRec *arg0) {
    StgPos *src;
    StgPos *dst;
    s32 mode;
    s32 pad[10]; /* unused frame-size local: the original reserves 0x40 bytes of frame, the C alone gives 0x18 */

    mode = arg0->f03;
    if (mode == 0xFF) {
        arg0->f08 = 7;
        arg0->f0B = 0x80;
        arg0->fB4 = 0x02808080;
        arg0->f00 |= 0x26;
        return;
    }
    if (mode == 0xFE) {
        arg0->f08 = 8;
        arg0->state = 0;
        arg0->f0B = 0x10;
        return;
    }
    if (mode == 0xFD) {
        arg0->f08 = 9;
        return;
    }
    if (mode == 0xFC) {
        func_80036B00((CopyRec *)&((StgMove *)arg0)->pos2);
        arg0->f08 = 0xA;
        return;
    }
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f78 = PS1_A(D_8013311C);
    arg0->f00 |= 6;
    *(Bytes8 *)((u8 *)arg0 + 0xCC) = *(Bytes8 *)((u8 *)arg0 + 0x44); /* PS1-layout */
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
    src = (StgPos *)((u8 *)PS1_P(u8, arg0->fD4) + 0x1F8); /* PS1-layout */
    ((StgMove *)arg0)->pos = *src;
    dst = (StgPos *)((u8 *)arg0 + 0xAC); /* PS1-layout */
    dst->x = ((StgMove *)arg0)->pos.x;
    dst->y = ((StgMove *)arg0)->pos.y;
    dst->z = ((StgMove *)arg0)->pos.z;
    arg0->f1C = (u32)(s32)(((StgMove *)arg0)->pos.x) << 16;
    arg0->f20 = (u32)(s32)(((StgMove *)arg0)->pos.y) << 16;
    arg0->f24 = (u32)(s32)(((StgMove *)arg0)->pos.z) << 16;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->fB4 = 0x02808080;
    arg0->fB2 = 0;
    arg0->f08 = arg0->f08 + 1;
    arg0->f0B = arg0->f0B + 1;
    func_80122CC8(arg0);
    func_8001A050(0x1F4, &((StgMove *)arg0)->pos);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122448);

void func_801226A8(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_801226BC(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_801226D0(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

extern s16 D_8013312C;
extern s16 D_80133130;
void func_80122BC8(StgRec *arg0);
void func_80122CC8(StgRec *arg0);

void func_801226E4(StgRec *arg0) {
    SVECTOR sp18;
    SVECTOR sp20;
    VECTOR sp28;
    s32 r;
    u8 *o;
    u8 t; /* narrow: widening it to u32 or s32 changes 10-12 lines and shrinks the function from 832 to 824 bytes */
    s32 spd;

    r = func_80037694((u8 *)arg0, 0);
    if (r != 0 && (r != 0x7FFF || (arg0->fC4 & (0xFFu << 24)))) {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
        arg0->f08 = arg0->f08 + 1;
    }
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    if (!(arg0->state & 7)) {
        o = func_80031518();
        if (o != NULL) {
            ((ObjHdr *)o)->flag = 1;
            ((ObjHdr *)o)->kind = 0x33;
            o[3] = 0xFE; /* PS1-layout */
            *(StgPos *)(o + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
        }
    }
    t = arg0->state + 1;
    arg0->state = t;
    /* the position-update tail is written in both arms (the t < 0xA arm and the t < 0x3C arm): a shared tail keeps t live across the calls (s2) */
    if (t < 0xA) {
        /* the target record is read three times: caching it in a local changes 20-24 lines and shrinks the function from 832 to 812 bytes */
        sp28.vx = PS1_P(StgPos, arg0->fB8)->x - arg0->pos.x;
        sp28.vy = PS1_P(StgPos, arg0->fB8)->y - arg0->pos.y;
        sp28.vz = PS1_P(StgPos, arg0->fB8)->z - arg0->pos.z;
        if ((u32)(sp28.vx + 0x687E) > 0xD0FCU || (u32)(sp28.vy + 0x687E) > 0xD0FCU || (u32)(sp28.vz + 0x687E) > 0xD0FCU) {
            sp28.vx = sp28.vx >> 2;
            sp28.vy = sp28.vy >> 2;
            sp28.vz = sp28.vz >> 2;
        }
        VectorNormalS(&sp28, &sp20);
        func_80033F04(&sp18, &sp20, (SVECTOR *)((u8 *)arg0 + 0xCC) /* PS1-layout */, 0x165, 0x0FF069DA);
        *(SVECTOR *)((u8 *)arg0 + 0xCC) = sp18; /* PS1-layout */
        spd = arg0->f6E; /* one local for the speed and the stepped speed: it takes the register the original uses */
        arg0->f44 = (sp18.vx * spd) >> 4;
        arg0->f46 = (sp18.vy * spd) >> 4;
        /* PS1-layout: a plain halfword store, not the struct member: with the member cc1 schedules the two D_ loads above this store */
        *(s16 *)((u8 *)arg0 + 0x48) = (sp18.vz * spd) >> 4;
        spd = arg0->f6E; /* read again after the stores (the original reloads it) */
        spd += D_8013312C;
        if (spd >= D_80133130) {
            arg0->f6E = D_80133130;
        } else {
            arg0->f6E = spd;
        }
        arg0->f1C = arg0->f1C + ((u32)(s32)arg0->f44 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        arg0->f20 = arg0->f20 + ((u32)(s32)arg0->f46 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        arg0->f24 = arg0->f24 + ((u32)(s32)arg0->f48 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        ((StgMove *)arg0)->pos.x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
        ((StgMove *)arg0)->pos.y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
        arg0->fAE = ((StgMove *)arg0)->pos.y;
        ((StgMove *)arg0)->pos.z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
        arg0->fB0 = ((StgMove *)arg0)->pos.z;
    } else if (t < 0x3C) {
        arg0->f1C = arg0->f1C + ((u32)(s32)arg0->f44 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        arg0->f20 = arg0->f20 + ((u32)(s32)arg0->f46 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        arg0->f24 = arg0->f24 + ((u32)(s32)arg0->f48 << 8); /* reread, not cached: caching changes 12-13 lines, 832 -> 840 B */
        ((StgMove *)arg0)->pos.x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
        ((StgMove *)arg0)->pos.y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
        arg0->fAE = ((StgMove *)arg0)->pos.y;
        ((StgMove *)arg0)->pos.z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
        arg0->fB0 = ((StgMove *)arg0)->pos.z;
    } else {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
        arg0->f08 = arg0->f08 + 1;
    }
    arg0->f0B = arg0->f0B + 1;
    func_80122CC8(arg0);
    func_80122BC8(arg0);
}

extern s16 D_80133160[5];

void func_80122A24(StgRec *arg0) {
    StgEffObj *o;
    s32 i;
    s32 ang;
    s32 n;
    u32 t;
    u32 g;
    s32 pad[4]; /* matching form: unused locals, the original frame is 0x10 bytes larger than the C needs */

    if (arg0->f09 == 0) {
        arg0->state = 0x10;
        arg0->f09++;
        if (arg0->pos.y >= -0x1E) {
            func_8001A050(0x1F6, &arg0->pos);
            n = 3;
            ang = ratan2(*D_800B51C4 - arg0->pos.x, *D_800B51C8 - arg0->pos.z);
            if (D_800C1B6B >= 2) {
                n = 5;
            }
            for (i = 0; i < n; i++) {
                o = (StgEffObj *)func_80031518();
                if (o != NULL) {
                    o->f00 = 1;
                    o->f02 = 0x32;
                    o->f03 = 3;
                    o->dir.vx = rsin(ang + D_80133160[i]);
                    o->dir.vy = 0;
                    o->dir.vz = rcos(ang + D_80133160[i]);
                    o->pos = arg0->pos;
                }
            }
        }
    } else {
        arg0->state--;
        if (arg0->state == 0) {
            func_800318D8((u8 *)arg0);
        }
    }
    t = (u32)arg0->state << 3;
    g = (t << 8) | 0x02000000; /* matching form: a separate statement keeps (t << 8) | 0x02000000 paired; written inline cc1 reassociates it as (t | 0x02000000) | (t << 8) */
    arg0->fB4 = t | g | (t << 16);
}

void func_80122BC8(StgRec *arg0) {
    /* One call per arm (cc1 merges the tails back): a shared flags local compiles to different argument scheduling. */
    if (D_800C1B6B >= 2) {
        func_800341BC((u8 *)&arg0->pos, arg0->fB2 / 2, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, 0x040A0060, 0, 0x80);
    } else {
        func_800341BC((u8 *)&arg0->pos, arg0->fB2 / 2, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, 0x040A0040, 0, 0x80);
    }
    arg0->fC4 = 0;
}

void func_80122C5C(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f38.x = arg0->pos.x;
        fx->f38.y = arg0->pos.y;
        fx->f38.z = arg0->pos.z;
    }
}

void func_80122CC8(StgRec *arg0) {
    SVECTOR sv;
    VECTOR v;
    MATRIX *m;
    s32 scale;
    s32 x;
    s32 z;

    m = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    x = arg0->f44; /* both operands loaded into locals first: schedules the loads ahead of the f0B load */
    z = arg0->f48;
    sv.vx = (u32)arg0->f0B << 7;
    sv.vy = ratan2(x, z) + 0x800;
    sv.vz = 0;
    RotMatrixYXZ(&sv, m);
    scale = arg0->fB2; /* one load shared by the three components, as a local */
    v.vz = scale;
    v.vy = scale;
    v.vx = scale;
    ScaleMatrix(m, &v);
}

void func_80122D44(StgRec *arg0) {
    s32 t;
    u8 v;

    v = arg0->f0B - 0x20;
    t = v & 0xFF;
    arg0->f0B = v;
    if (t <= 0) {
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->fB4 = 0x02000000 | ((u32)t << 16) | ((u32)t << 8) | t;
}

void func_80122DA4(StgRec *arg0) {
    arg0->f0B = (u8)(arg0->f0B + 8);
    arg0->state = (u8)(arg0->state + 8);
    if (arg0->f0B >= 0xF0) {
        func_800318D8((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122DEC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122FA0);

extern u32 D_80133170[];

void func_80123154(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    PS1_FN(StgFn, D_80133170[arg0->f08])(arg0);
    arg0->fD0 = 0;
}

extern u8 D_8013318C[];

void func_80123260(StgRec *part);

void func_801231A0(StgRec *arg0) {
    s32 owner88;

    arg0->fF0 = PS1_A(func_80036294(arg0->f0C));
    *(s32 *)((u8 *)arg0 + 0x54) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x58) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f00 = arg0->f00 | 0x26;
    /* read here and stored last: reading it in the final store changes the schedule (38 differing lines) */
    owner88 = *(s32 *)(PS1_P(u8, arg0->fF0) + 0x88); /* PS1-layout */
    arg0->fB2 = arg0->f0D;
    arg0->fBC = 0x50;
    arg0->fF4 = 0x1000;
    arg0->fF8 = 0x1000;
    *(s32 *)((u8 *)arg0 + 0xFC) = 0x1000; /* PS1-layout */
    arg0->f6E = 0x400;
    arg0->f78 = PS1_A(D_8013318C);
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    arg0->fD0 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    arg0->f88 = owner88;
    func_80123260(arg0);
}

extern u32 D_8013317C[];

/* The block at 0xBC of the record (flags, a counter at +0xA) up to the angle at +0x48; the owner record's address sits at +0x34 (0xF0). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[8];
    s16 cnt;        /* 0x0A */
    u8 pad0C[0x28];
    u32 owner;      /* 0x34 */
    u8 pad38[0x10];
    s16 angle;      /* 0x48 */
} StgBlockBC;
PS1_LAYOUT(StgBlockBC, 0x4C);

/* Per-frame step of a part of a multi-part stage object (the owner's address is in the block at +0xBC, `blk->owner`; the part's index in the owner's tables is f0D).
 * It saves last frame's position, fixed position and rotation, rolls a random value into fBE and, while block flag 0x40 is set, copies the owner's entry f0D of
 * the table at +0x180 into the part's position (with flag 0x10 all three coordinates and the colour: a 5-5-5 halfword widened to 8 bits per channel, tagged 0x2E in
 * the top byte when the owner's f0F bit 1 and the colour's top bit are set; without it only x and z). Owner flags then pick the state f09: f0F bit 4 gives 1 (and drops the
 * part by 0x400 with a turn angle from the owner's entry 6), f0F bit 0x40 gives 2, and f0E bit 1 (parts below 7) or bit 0 (parts from 8 up) gives 3; each resets the state
 * counter. It runs the state handler D_8013317C[f09], with flag 0x40 copies two 16-byte entries of the owner's row (f0D << 5) + 0x240 to +0x8C and +0x9C, mirrors the position to
 * +0xAC, returns to state 0 when flag bit 0 is set and counts the block counter down. The object is unidentified, so it keeps its address name. */
void func_80123260(StgRec *part) {
    StgBlockBC *blk;
    StgRec *own;
    u8 *src;
    u16 col;
    u32 rgb;
    s16 ang;

    ((StgMove *)part)->pos2 = ((StgMove *)part)->pos;
    ((StgMove *)part)->fix2 = ((StgMove *)part)->fix;
    ((StgMove *)part)->rot2 = ((StgMove *)part)->rot;
    blk = (StgBlockBC *)((u8 *)part + 0xBC); /* PS1-layout */
    part->fBE = rand();
    if (blk->flags & 0x40) {
        if (blk->flags & 0x10) {
            part->pos = *(StgPos *)&PS1_P(StgRec, part->fF0)->f180[part->f0D];
            ((StgMove *)part)->fix.x = (u32)part->pos.x << 16;
            ((StgMove *)part)->fix.y = (u32)part->pos.y << 16;
            ((StgMove *)part)->fix.z = (u32)part->pos.z << 16;
            if (!(PS1_P(StgRec, part->fF0)->f00 & 2)) {
                part->f00 = part->f00 & 0xFD;
            } else {
                part->f00 = part->f00 | 2;
                own = PS1_P(StgRec, part->fF0);
                col = own->f180[0].pad;
                rgb = (u32)(col & 0x1F) << 3; /* built up in steps: one expression allocates the first term differently */
                rgb |= (u32)(col & 0x3E0) << 6;
                rgb |= (u32)(col & 0x7C00) << 9;
                if ((own->f0F & 2) && (col & 0x8000)) {
                    part->fB4 = rgb | 0x2E000000;
                } else {
                    part->fB4 = rgb;
                }
            }
        } else {
            part->pos.x = PS1_P(StgRec, part->fF0)->f180[part->f0D].vx;
            part->pos.z = PS1_P(StgRec, part->fF0)->f180[part->f0D].vz;
            ((StgMove *)part)->fix.x = (u32)part->pos.x << 16;
            ((StgMove *)part)->fix.z = (u32)part->pos.z << 16;
        }
    }
    if (PS1_P(StgRec, blk->owner)->f0F & 4) {
        part->f09 = 1;
        ((StgStateHw *)part)->state_f0B = 0;
        blk->flags = blk->flags & 0xFFEF;
        part->pos.y = *(u16 *)&part->pos.y - 0x400; /* read unsigned (lhu), as the original does */
        ((StgMove *)part)->fix.y = (u32)part->pos.y << 16;
        ang = PS1_P(StgRec, blk->owner)->f180[6].vy;
        blk->angle = (ang - 0x400 < 0) ? 0x400 - ang : ang - 0x400;
    }
    if (PS1_P(StgRec, blk->owner)->f0F & 0x40) {
        part->f09 = 2;
        ((StgStateHw *)part)->state_f0B = 0;
        blk->flags = blk->flags & 0xFFEF;
    }
    if ((PS1_P(StgRec, blk->owner)->f0E & 2) && (part->f0D < 7)) {
        part->f09 = 3;
        ((StgStateHw *)part)->state_f0B = 0;
        blk->flags = blk->flags & 0xFFAF;
    }
    if ((PS1_P(StgRec, blk->owner)->f0E & 1) && (part->f0D >= 8)) {
        part->f09 = 3;
        ((StgStateHw *)part)->state_f0B = 0;
        blk->flags = blk->flags & 0xFFAF;
    }
    PS1_FN(StgFn, D_8013317C[part->f09])(part);
    if (blk->flags & 0x40) {
        src = PS1_P(u8, ((u32)(s32)part->f0D << 5) + blk->owner) + 0x240; /* PS1-layout */
        *(StgPos32 *)((u8 *)part + 0x8C) = *(StgPos32 *)src; /* PS1-layout */
        *(StgPos32 *)((u8 *)part + 0x9C) = *(StgPos32 *)(src + 0x10); /* PS1-layout */
    }
    *(StgPos *)((u8 *)part + 0xAC) = part->pos; /* PS1-layout */
    part->fB2 = (s8)(u8)part->f0D; /* the original reads the byte unsigned (lbu) and sign-extends it again */
    if (blk->flags & 1) {
        part->f09 = 0;
        ((StgStateHw *)part)->state_f0B = 0;
        blk->flags = blk->flags & 0xFFFE;
    }
    if (blk->cnt != 0) {
        blk->cnt = blk->cnt - 1;
    }
}

void func_8012367C(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

void func_8012369C(StgRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801236A4);

void func_80123A64(StgRec *arg0) {
    StgSubBC *s1 = (StgSubBC *)((u8 *)arg0 + 0xBC); /* PS1-layout */
    u32 y;
    s32 idx; /* the row offset is a local so the pointer and the offset load into the original's registers */
    s32 floor;

    switch (arg0->state) {
    case 0:
        arg0->state++;
        floor = func_80048E6C((u8 *)PS1_P(StgRec, arg0->fF0)) + 0x20; /* the +0x20 is added before the subtraction; the u8 * is the callee's record argument, not a layout view (PS1-layout) */
        /* fF0 is read from the record at each use: caching it in a local shrinks the function from 412 to 408 bytes and changes 38 lines */
        arg0->f4E = (PS1_P(StgRec, arg0->fF0)->pos.y - floor) / 8;
        *(s16 *)&arg0->fC0 = 8;
        /* fallthrough */
    case 1:
        if ((s16)s1->f4 != 0) {
            arg0->pos.y -= arg0->f4E;
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            s1->f4 = s1->f4 - 1;
            return;
        }
        if (*(s8 *)&PS1_P(StgRec, s1->f34)->f0F & 0x80) {
            arg0->state++;
            s1->f4 = 8;
            return;
        }
        return;
    case 2:
        if (*(s16 *)&arg0->fC0 != 0) {
            /* f4E is read again here (a local would shrink the function from 412 to 404 bytes and change 11 lines) */
            arg0->pos.y += arg0->f4E;
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            /* decremented in place: a cached local would grow the function from 412 to 420 bytes and change 24 lines */
            (*(s16 *)&arg0->fC0)--;
            return;
        }
        idx = arg0->f0D * 8;
        y = *(u16 *)((u8 *)PS1_P(StgRec, arg0->fF0) + idx + 0x182); /* PS1-layout */
        arg0->pos.y = y;
        arg0->fBC = arg0->fBC | 0x11;
        arg0->f20 = y << 16;
        PS1_P(StgRec, arg0->fF0)->f0F = PS1_P(StgRec, arg0->fF0)->f0F | 0x10;
        break;
    }
}
