/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "psyq/libgpu.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "stgturn.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "stgmove.h"
#include "bearing.h"
#include "stage_id.h"
s32 func_8003648C(void *, u8 *);
void func_80109E1C(StgRec *arg0);
void func_8010F888(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800322A8(u8 *, s32, s32);
void func_8010E594(s32 arg0, StgRec *r, s32 arg2);
void func_8002F9C4(u8 *, u8 *);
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
void func_80108B04(StgRec *arg0);
void func_80109AEC(u8 *arg0);
void func_80109F60(StgRec *arg0);
void func_8010A5C4(StgRec *arg0);
extern u32 D_80115B98[];
void func_8010A74C(StgRec *arg0);
void func_8010A830(StgRec *arg0);
void func_8010A84C(StgRec *arg0);
void func_8010A874(StgRec *arg0);
void func_8010ADEC(StgRec *arg0);
void func_8010B450(StgRec *arg0);
extern u32 D_80115BD4[];
void func_8010B6D8(ObjHdr *arg0);
extern u32 D_80115C10[];
void func_8010C02C(StgRec *arg0);
void func_8010C39C(StgRec *);
void func_8010C41C(StgRec *);
void func_8010C35C(StgRec *arg0);
void func_8010C504(StgRec *arg0);
void func_8010C5B4(StgRec *arg0);
typedef struct {
    u8 pad0[4];
    u16 f4;
    u16 f6;
    u16 f8;
    s16 fA;
    u8 padC[0x2C];
    s16 f38;
    s16 f3A;
    s16 f3C;
} StgGrp14;
PS1_LAYOUT(StgGrp14, 0x3E);
STATIC_ASSERT(STG_OFF(StgGrp14, fA) == 0xA, stggrp14_off_fA);
STATIC_ASSERT(STG_OFF(StgGrp14, f38) == 0x38, stggrp14_off_f38);
STATIC_ASSERT(STG_OFF(StgGrp14, f3A) == 0x3A, stggrp14_off_f3A);
STATIC_ASSERT(STG_OFF(StgGrp14, f3C) == 0x3C, stggrp14_off_f3C);

s32 func_8010DCCC(StgRec *arg0);

void func_8002FEA4(u8 *, s32, s32, s32);
/* Wander state machine, run each frame: state 0/1 count a timer (g->f8) down, then pick a turn rate (g->f3C: 0 or
 * +-0x20 by g->f6 & 0xF) or, for 0xF, stop and play animation 2 (states 2-4); turns f56, moves via func_8002FEA4,
 * and on a collision (func_8010DCCC) snaps back to the previous position and stops. Pins y and sets g->f4 bit 0. */
void func_8010CB98(StgRec *rec) {
    StgGrp14 *g = (StgGrp14 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 */
    StgMove *m;

    switch (rec->f0B) {
    case 0:
        rec->f0B = 1;
        /* f6 is read again below (not cached): a local holding it changes the load order and the frame (536 -> 532 B) */
        g->f8 = g->f6 % 60 + 0x1E;
        break;
    case 1:
        g->f8--;
        /* (s16): the asm tests the decremented halfword sign-extended (sll 16), not masked (andi 0xFFFF) */
        if ((s16)g->f8 == 0) {
            s32 turn_sel;

            turn_sel = g->f6 & 0xF;
            rec->f44 = 0x180;
            if (turn_sel < 7) {
                g->f3C = 0;
                rec->f0B = 0;
            } else if (turn_sel < 0xB) {
                g->f3C = 0x20;
                rec->f0B = 0;
            } else if (turn_sel < 0xF) {
                g->f3C = -0x20;
                rec->f0B = 0;
            } else {
                g->f3C = 0;
                rec->f44 = 0;
                rec->f0B = 2;
            }
        }
        break;
    case 2:
        rec->f0B = 3;
        rec->fAC = 2;
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f0B = 4;
        }
        break;
    case 4:
        rec->f56 -= 0x800;
        rec->f0B = 1;
        rec->f44 = 0x180;
        rec->fAC = 1;
        g->f8 = 2;
        break;
    }
    rec->f56 = (rec->f56 + g->f3C) & 0xFFF;
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    /* (s16): the asm tests the callee's result as a halfword (sll 16) */
    if ((s16)func_8010DCCC(rec)) {
        m = (StgMove *)rec; /* PS1-layout */
        m->pos = m->pos2;
        m->fix = m->fix2;
        g->f3C = 0;
        rec->f44 = 0;
        rec->f0B = 2;
    }
    rec->pos.y = -0x200;
    rec->f20 = 0xFE000000;
    if (g->f4 & 0x20) {
        g->f4 |= 1;
    }
}

/* Per-frame group sequence: uses the actor position and group countdowns to select
 * and interpolate its heading; requests animation/state changes and updates
 * the group record. The actor kind and group flag meanings remain unknown. */
#ifdef NON_MATCHING
void func_8010CDB0(StgRec *rec) {
    StgGrp14 *group = (StgGrp14 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 */
    s32 direction;

    switch (rec->f0B) {
    case 0:
        rec->fAC = 1;
        if (rec->pos.x < -0x200) {
            if (rec->pos.x < -0x800) {
                rec->f0B = 5;
                direction = 0xC00;
            } else {
                direction = 0x400;
                rec->f0B = 1;
            }
        } else if (rec->pos.x > 0x400) {
            rec->f0B = 5;
            direction = 0x400;
        } else {
            direction = 0xC00;
            rec->f0B = 1;
        }
        group->f3A = direction;
        group->f38 = rec->f56;
        group->fA = 0x1E;
        group->f8 = 0x1E;
        if (group->f3A - group->f38 >= 0x800) {
            group->f38 = group->f38 + 0x1000;
        } else if (group->f38 - group->f3A >= 0x800) {
            group->f3A = group->f3A + 0x1000;
        }
        break;
    case 1:
        group->f8--;
        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
        if ((s16)group->f8 == 0) {
            rec->f56 = (u16)group->f3A & 0xFFF;
            rec->f44 = 0x200;
            rec->f0B = 2;
        }
        break;
    case 2:
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->pos.x < -0x200) {
            if (rec->pos.x < -0xA00) {
                rec->fAC = 2;
                rec->f0B = 3;
            }
        } else if (rec->pos.x > 0x600) {
            rec->fAC = 2;
            rec->f0B = 3;
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f0B = 4;
        }
        break;
    case 4:
        rec->fAC = 1;
        rec->f0B = 6;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        break;
    case 5:
        group->f8--;
        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
        if ((s16)group->f8 == 0) {
            rec->f56 = (u16)group->f3A & 0xFFF;
            rec->f44 = 0x200;
            rec->f0B = 6;
        }
        break;
    case 6:
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->pos.x < -0x200) {
            if (rec->pos.x >= -0x7FF) {
                rec->fAC = 8;
                rec->f0B = 7;
            }
        } else if (rec->pos.x < 0x400) {
            rec->fAC = 8;
            rec->f0B = 7;
        }
        break;
    case 7:
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->fA7 == -1) {
            rec->fAC = 9;
            rec->f0B = 8;
        }
        break;
    case 8:
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->fA7 == -1) {
            rec->fAC = 0xA;
            rec->f0B = 9;
            rec->f46 = 0;
        }
        break;
    case 9:
        rec->f46 = rec->f46 + 0x40;
        func_8002FEA4((u8 *)rec, rec->f44, rec->f46, 0);
        if (rec->pos.y >= -1) {
            rec->pos.x = -0x200;
            rec->pos.y = -1;
            rec->fAC = 0xB;
            rec->f0B = 0xA;
            rec->f46 = 0;
            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
            rec->f1C = rec->pos.x * 0x10000;
            rec->f20 = rec->pos.y * 0x10000;
        }
        break;
    case 10:
        rec->f44 = rec->f44 - 0x20;
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->f44 == 0) {
            rec->fAC = 0;
            group->f4 |= 1;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010CDB0);
#endif


/* Switch on f0B (other values return). Case 0: fAC = 0xC, f0B = 1. Case 1: when fA7 == -1: f44 =
 * 0x200, f46 = -0x400, the halfword at +0x330 = 0x10, fAC = 0xD, f0B = 2, func_8001A050(0x194,
 * &pos). Case 2: the halfword at +0x330 -= 1, func_8002FEA4(rec, f44, f46, 0), f46 = (u16)f46 +
 * 0x40; when the halfword at +0x330 (as s16) == 0: fAC = 0xE, f0B = 3. Case 3: f46 = 0,
 * func_8002FEA4(rec, f44, 0, 0); when fA7 == -1: f44 = 0x180, fAC = 0xF, f46 = 0, f0B = 4. Case 4:
 * func_8002FEA4(rec, f44, 0, 0); when fA7 == -1: func_80036470 on the record at +0x350, fAC = 1,
 * mask 0x0001 set in f32C. */
void func_8010D1E4(StgRec *rec) {
    /* PS1-layout: sub is the record at +0x328; +4 is the flags f32C, +8 the timer f330, +0x28 the record at 0x350 */
    u8 *sub = (u8 *)rec + 0x328;

    switch (rec->f0B) {
    case 0:
        rec->fAC = 0xC;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->f44 = 0x200;
            rec->f46 = -0x400;
            *(u16 *)(sub + 8) = 0x10; /* PS1-layout */
            rec->fAC = 0xD;
            rec->f0B = 2;
            func_8001A050(0x194, &rec->pos);
            return;
        }
    default:
        return;
    case 2:
        *(u16 *)(sub + 8) = *(u16 *)(sub + 8) - 1; /* PS1-layout */
        func_8002FEA4((u8 *)rec, rec->f44, rec->f46, 0);
        rec->f46 = (u16)rec->f46 + 0x40;
        if (*(s16 *)(sub + 8) == 0) { /* PS1-layout */
            rec->fAC = 0xE;
            rec->f0B = 3;
            return;
        }
        break;
    case 3:
        rec->f46 = 0;
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->fA7 == -1) {
            rec->f44 = 0x180;
            rec->fAC = 0xF;
            rec->f46 = 0;
            rec->f0B = 4;
            return;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        if (rec->fA7 == -1) {
            func_80036470(sub + 0x28); /* PS1-layout */
            rec->fAC = 1;
            *(u16 *)(sub + 4) = *(u16 *)(sub + 4) | 1; /* PS1-layout */
        }
        break;
    }
}

s32 func_80031198(SVECTOR *, SVECTOR *);

/* Switch on f0B, with the player work (D_800B51B0). Case 0: pos is copied to +0x370 and from there
 * to +0x368; f360 = f56 (as u16); when mask 0x80 of f32C is set and f366 < 3, f362 =
 * func_80031198(the copy at +0x370, &player pos); else f362 = 0xC00 (0x400 when mask 0x0001 of the
 * halfword at +0x32E is set) and the halfword at +0x370 = -0x200. Then if f362 - f360 >= 0x800,
 * f360 += 0x1000, else if f360 - f362 >= 0x800, f362 += 0x1000. Then f330 = f332 = 0x1E, fAC =
 * 0x10, f0B = 1. Case 1: when fA7 == -1: fAC = 0x11, f46 = -0x400, f0B = 2, func_8001A050(0x194,
 * &pos). Case 2: when f46 >= 0 (s16), fAC = 0x12; always f330 -= 1, f46 += 0x40,
 * func_8002FEA4(rec, 0, f46, 0), then pos.x and f56 are interpolated with weights f330 and f332 -
 * f330 (pos.x between (s16)f368 and (s16)f370, f56 between f360 and f362, divided by f332); when
 * f330 == 0: pos = the copy at +0x370, fAC = 0x13, f0B = 3, f1C, f20 and f24 = pos x, y, z << 16,
 * f56 = (u16)f362 & 0xFFF. Case 3: when fA7 == -1: mask 0x0001 set in f32C. */
void func_8010D374(StgRec *rec) {
    u8 *g = (u8 *)rec + 0x328; /* PS1-layout: the group at 0x328 */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f0B) {
    case 0:
        *(StgPos *)((u8 *)rec + 0x370) = rec->pos; /* PS1-layout */
        *(StgPos *)((u8 *)rec + 0x368) = *(StgPos *)((u8 *)rec + 0x370); /* PS1-layout */
        rec->f360 = *(u16 *)&rec->f56; /* the angle copied unsigned (lhu) */
        if ((rec->f32C & 0x80) && rec->f366 < 3) {
            rec->f362 = func_80031198((SVECTOR *)((u8 *)rec + 0x370) /* PS1-layout */, (SVECTOR *)&pl->pos);
        } else {
            s16 v = 0xC00;

            if (*(u16 *)(g + 6) & 1) { /* PS1-layout */
                v = 0x400;
            }
            *(s16 *)(g + 0x3A) = v; /* PS1-layout */
            *(s16 *)(g + 0x48) = -0x200; /* PS1-layout */
        }
        {
            s16 a = *(s16 *)(g + 0x3A); /* PS1-layout */
            s16 b = *(s16 *)(g + 0x38); /* PS1-layout */

            if (a - b >= 0x800) {
                *(s16 *)(g + 0x38) = b + 0x1000; /* PS1-layout */
            } else if (b - a >= 0x800) {
                *(s16 *)(g + 0x3A) = a + 0x1000; /* PS1-layout */
            }
        }
        *(s16 *)(g + 0xA) = 0x1E; /* PS1-layout */
        *(s16 *)(g + 8) = 0x1E; /* PS1-layout */
        rec->fAC = 0x10;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->fAC = 0x11;
            rec->f46 = -0x400;
            rec->f0B = 2;
            func_8001A050(0x194, &rec->pos);
        }
        return;
    case 2:
        if (rec->f46 >= 0) {
            rec->fAC = 0x12;
        }
        rec->f330 = rec->f330 - 1;
        rec->f46 = rec->f46 + 0x40;
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        rec->pos.x = (rec->f330 * (s16)rec->f368 + (rec->f332 - rec->f330) * (s16)rec->f370) / rec->f332;
        rec->f56 = (rec->f330 * rec->f360 + (rec->f332 - rec->f330) * rec->f362) / rec->f332;
        if (rec->f330 == 0) {
            rec->pos = *(StgPos *)((u8 *)rec + 0x370); /* PS1-layout */
            rec->fAC = 0x13;
            rec->f0B = 3;
            rec->f1C = (u32)(s32)rec->pos.x << 16;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            rec->f24 = (u32)(s32)rec->pos.z << 16;
            rec->f56 = (u16)rec->f362 & 0xFFF;
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        break;
    }
}

s32 func_8010DA30(StgRec *, s32, s32);
void func_8010D8FC(StgRec *arg0);

/* Switch on f0B. Case 0: fAC = 5, f0B = 1. Case 1: when fA7 == -1: f330 = 0x3C, fAC = 6, f0B =
 * 2. Case 2: func_8010DA30(rec, 2, 0x10); when the low four bits (mask 0x000F) of f330 are
 * clear, func_8010D8FC(rec); then f330 -= 1 and, when it reaches 0: fAC = 7, f0B = 3. Case 3:
 * when fA7 == -1: mask 0x0001 set in f32C. */
void func_8010D6C0(StgRec *rec) {
    switch (rec->f0B) {
    case 0:
        rec->fAC = 5;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->f330 = 0x3C;
            rec->fAC = 6;
            rec->f0B = 2;
            return;
        }
        return;
    case 2:
        func_8010DA30(rec, 2, 0x10);
        if (!((u16)rec->f330 & 0xF)) {
            func_8010D8FC(rec);
        }
        rec->f330 = (u16)rec->f330 - 1;
        if (rec->f330 == 0) {
            rec->fAC = 7;
            rec->f0B = 3;
            return;
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        break;
    }
}

/* Switch on f0B: case 0 sets fAC = 3 and f0B = 1; case 1 sets mask 0x0001 in f32C when fA7 == -1.
 * Other values do nothing. */
void func_8010D7D8(StgRec *rec) {
    switch (rec->f0B) {
    case 0:
        rec->fAC = 3;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        return;
    }
}

/* Switch on f0B: case 0 sets fAC = 4 and f0B = 1; case 1 sets mask 0x0001 in f32C when fA7 == -1.
 * Other values do nothing. */
void func_8010D834(StgRec *rec) {
    switch (rec->f0B) {
    case 0:
        rec->fAC = 4;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        return;
    }
}

/* fx = func_80031618(); when it is not NULL: kind = 5, f2 = 0x80, f3 = 0x42, f38 x, y, z = the
 * (u16) x, y, z of at. */
void func_8010D890(StgPos *at) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = (u16)at->x;
        fx->f38.y = (u16)at->y;
        fx->f38.z = (u16)at->z;
    }
}

u8 *func_80031518(void);

/* p = func_80031518(); when it is not NULL: byte 0 = 5, byte 2 = 0x28, byte 3 = 0, the StgPos at
 * +0x14 = the StgPos at record +0x188, the halfwords at +0x64 and +0x66 = (u16) rot.x and rot.y.
 * Always, after that: func_8001A050(0x193, &pos). */
void func_8010D8FC(StgRec *rec) {
    u8 *slot;

    slot = func_80031518();
    if (slot != NULL) {
        slot[0] = 5; /* PS1-layout */
        slot[2] = 0x28; /* PS1-layout */
        slot[3] = 0; /* PS1-layout */
        *(StgPos *)&slot[0x14] = *(StgPos *)((u8 *)rec + 0x188) /* PS1-layout */;
        *(u16 *)&slot[0x64] = ((StgMove *)rec)->rot.x; /* PS1-layout */
        *(u16 *)&slot[0x66] = ((StgMove *)rec)->rot.y; /* PS1-layout */
    }
    func_8001A050(0x193, &((StgMove *)rec)->pos);
}

/* fx = func_80031618(); when it is not NULL: kind = 5, f2 = 0x17, f3 = 0, f0C = arg, f38.x = 0 when
 * bit 1 of arg is set (else -0x400), f38.y = pos.y - 0x80, f38.z = pos.z. Always, after that:
 * func_8001A050(0x195 when bit 0 of arg is set, else 0x192, &pos). The asm body runs on into
 * func_8010D9F8 (its first word stores f38.z), so on the PS1 side both symbols stay asm. */
#ifdef NON_MATCHING
void func_8010D984(StgRec *rec, s32 arg) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x17;
        fx->f3 = 0;
        fx->f0C = arg;
        if (arg & 2) {
            fx->f38.x = 0;
        } else {
            fx->f38.x = -0x400;
        }
        fx->f38.y = (u16)rec->pos.y - 0x80;
        fx->f38.z = rec->pos.z;
    }
    func_8001A050((arg & 1) ? 0x195 : 0x192, &rec->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010D984);
#endif

#ifdef NON_MATCHING
/* Not a function: the PS1 symbol is the tail of func_8010D984 (whose C above covers it), code that runs on that
 * function's s0/s1 and pops its frame. Its only callers are the 16 calls func_8010D9F8(0, k, 1, &p) in func_80102F6C
 * (text_801011D4.c), a stale copy of st0e code meant for st0e's spark ring at the same address. 1.0 is the unchanged game, so the
 * PC build stops here with the missing-function report (pc_hooks.h, pc_hook_stale_tail). */
void func_8010D9F8(s32 zero, s32 kind, s32 count, void *pos) {
    PC_HOOK(stale_tail, "st14:func_8010D9F8");
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010D9F8);
#endif

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);

/* Returns r. pl->fC4 = the StgPos at player +0x3A8 and the StgPos at record +0xC4 = f180[0];
 * sp20 = {probe_range, 9, 4} (s16); r = func_80030418(rec, player work, sp20, sp10). When mask 0x2 of r
 * is clear: f56 = f56 - turn_step if mask 0x1 of r is set, else f56 + turn_step, then & 0xFFF. When mask
 * 0x2 is set, f56 is left alone. */
s32 func_8010DA30(StgRec *rec, s32 probe_range, s32 turn_step) {
    s32 probe_result[4];
    s16 probe_args[3];
    s32 r;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    pl->fC4 = *(StgPos *)((u8 *)pl + 0x3A8); /* PS1-layout: no named PL_WORK member at +0x3A8 */
    *(StgPos *)((u8 *)rec + 0xC4) = *(StgPos *)&rec->f180[0]; /* PS1-layout */
    probe_args[1] = 9;
    probe_args[0] = probe_range;
    probe_args[2] = 4;
    r = func_80030418((u8 *)rec, D_800B51B0, probe_args, probe_result);
    if (!(r & 2)) {
        if (r & 1) {
            rec->f56 = rec->f56 - turn_step;
        } else {
            rec->f56 = rec->f56 + turn_step;
        }
        rec->f56 = rec->f56 & 0xFFF;
    }
    return r;
}

/* Dispatches on f09 with the flags in f32C. When mask 0x200 of f32C is set: it is cleared, f09 =
 * 7, return. Else switch on f09. Case 0: mask 0x0004 of f32C cleared; when the old f32C has mask
 * 0x100 and the halfword at +0x366 (s16) < 3: mask 0x0004 set and f09 = 5 if (u32)f80 > 0x40000,
 * else 6 if the low nibble (mask 0x000F) of the halfword at +0x32E is < 0xD, else 5; otherwise f09
 * = 4; then mask 0x0100 cleared in f32C. Case 1: f09 = 2. Case 2: mask 0x0080 set in f32C, f09 =
 * 4. Case 3: f09 = 1. Case 4: when mask 0x0080 is set and the halfword at +0x366 < 3, mask 0x0004
 * is set and f09 is chosen as in case 0 (5, 6 or 5); otherwise the halfword at +0x366 = 0 and f09
 * = 3; then mask 0x0080 is cleared in f32C. Cases 5 and 6: the halfword at +0x366 += 1, then like
 * case 7: f09 = 0. */
void func_8010DB28(StgRec *rec) {
    u8 *g = (u8 *)rec + 0x328; /* PS1-layout: the group at 0x328; +4 flags, +6 halfword, +0x3E counter */
    u32 flags;
    u32 temp;

    flags = rec->f32C;
    if (flags & 0x200) {
        rec->f32C = flags & 0xFDFF;
        rec->f09 = 7;
        return;
    }
    switch (rec->f09) {
    case 0:
        temp = *(u16 *)(g + 4); /* PS1-layout */
        flags = temp & 0xFFFB;
        *(u16 *)(g + 4) = flags; /* PS1-layout */
        if ((temp & 0x100) && *(s16 *)(g + 0x3E) < 3) { /* PS1-layout */
            *(u16 *)(g + 4) = flags | 4; /* PS1-layout */
            if ((u32)rec->f80 > 0x40000) { /* f80 is read here and again in case 4 on purpose: caching it in one local changes 13 lines (formlint) */
                rec->f09 = 5;
            } else if ((*(u16 *)(g + 6) & 0xF) < 0xD) { /* PS1-layout */
                rec->f09 = 6;
            } else {
                rec->f09 = 5;
            }
        } else {
            rec->f09 = 4;
        }
        *(u16 *)(g + 4) = *(u16 *)(g + 4) & 0xFEFF; /* PS1-layout */
        return;
    case 1:
        rec->f09 = 2;
        return;
    case 2:
        *(u16 *)(g + 4) = *(u16 *)(g + 4) | 0x80; /* PS1-layout */
        rec->f09 = 4;
        return;
    case 3:
        rec->f09 = 1;
        return;
    case 4:
        flags = *(u16 *)(g + 4); /* PS1-layout */
        if (flags & 0x80) {
            if (*(s16 *)(g + 0x3E) < 3) { /* PS1-layout */
                *(u16 *)(g + 4) = flags | 4; /* PS1-layout */
                if ((u32)rec->f80 > 0x40000) {
                    rec->f09 = 5;
                } else if ((*(u16 *)(g + 6) & 0xF) < 0xD) { /* PS1-layout */
                    rec->f09 = 6;
                } else {
                    rec->f09 = 5;
                }
            } else {
                goto clear_counter; /* the counter is cleared with or without the flag: a shared tail */
            }
        } else {
clear_counter:
            *(u16 *)(g + 0x3E) = 0; /* PS1-layout */
            rec->f09 = 3;
        }
        *(u16 *)(g + 4) = *(u16 *)(g + 4) & 0xFF7F; /* PS1-layout */
        return;
    case 5:
    case 6:
        *(u16 *)(g + 0x3E) = *(u16 *)(g + 0x3E) + 1; /* PS1-layout */
        /* fallthrough */
    case 7:
        rec->f09 = 0;
        /* fallthrough */
    default:
        return;
    }
}

s32 func_80048EA4(u8 *, s32 *, s32, u32);

/* Returns 1 or 0. p = pos with p.z -= 0x100 when (u16)(f56 - 0x400) >= 0x800, else p.z += 0x100.
 * Returns 1 when (s16)func_80048EA4(&p, NULL, 0, f01) differs from (s16)func_80048EA4(&pos, NULL,
 * 0, f01), or when t > 0xC00 (compared as u16), with t = (u16)(pos.x + 0x1100) when pos.x <
 * -0x200, else (u16)(pos.x - 0x100). Otherwise 0. */
s32 func_8010DCCC(StgRec *rec) {
    StgPos p = rec->pos;
    s32 ret = 0;
    /* narrow u16 local: a u32/s32 local changes 17 differing lines and shrinks the function from 260 to 252 bytes */
    u16 t;
    /* narrow s16 local: s32 changes 15 lines and shrinks the function from 260 to 256 bytes */
    s16 x;
    /* narrow s16 local: s32 changes 4 lines and shrinks the function from 260 to 252 bytes */
    s16 h;

    if ((u16)(rec->f56 - 0x400) >= 0x800) {
        p.z = p.z - 0x100;
    } else {
        p.z = p.z + 0x100;
    }
    h = func_80048EA4((u8 *)&p, NULL, 0, rec->f01);
    /* (s16) kept: without it 6 lines change and the function shrinks from 260 to 248 bytes (the original truncates both heights) */
    if (h != (s16)func_80048EA4((u8 *)&rec->pos, NULL, 0, rec->f01)) {
        ret = 1;
    }
    x = rec->pos.x;
    if (x < -0x200) {
        t = x + 0x1100;
    } else {
        t = x - 0x100;
    }
    if (t > 0xC00) {
        ret = 1;
    }
    return ret;
}

extern u32 D_80098844;

/* The call is written in each arm: one shared call (flags in a local) takes the argument registers differently. */
s32 func_8010DDD0(StgRec *r) {
    if ((*(u32 *)((u8 *)r + 8) /* PS1-layout */ & 0xFF00FF00) == 0x01000600) {
        r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB]; /* PS1-layout: model record byte */
        *(StgPos *)((u8 *)r + 0x338) /* PS1-layout */ = *(StgPos *)&r->f180[8];
        func_800341BC((u8 *)r + 0x338 /* PS1-layout */, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x05880000, 0x800000, 0);
    } else {
        r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA]; /* PS1-layout: model record byte */
        *(StgPos *)((u8 *)r + 0x338) /* PS1-layout */ = *(StgPos *)&r->f180[0];
        func_800341BC((u8 *)r + 0x338 /* PS1-layout */, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x04880000, 0x800000, 0);
    }
    return 1;
}

/* Always returns 1. step = the low 24 bits (mask 0x00FFFFFF) of the word f340; fB2 = f6E. When
 * step != 0 and mask 0x18000000 of f340 is set: f15E = 0x7FFF, f6E -= step, func_8001A050(0xA0,
 * &pos). Then step = fB2 - f6E; when it is nonzero: if f6E <= 0 (s16): when (u16)(pos.x + 0x400) <
 * 0x401, func_8010D890(&pos), f08 = 2, f09 = 0, the halfword at +0xA = 0 and return 1; otherwise
 * f6E = 1. Then, when mask 0x0004 of f32C is set: the halfword at +0x336 += step and, when it is
 * >= (as s16) 4 * byte 9 of the record at D_80098844[f02], it is reset to 0 and mask 0x0201 is set
 * in f32C. */
s32 func_8010DEF8(StgRec *rec) {
    u32 flags = rec->f340; /* a flag word here (the field is an object address elsewhere) */
    s32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout: the group at 0x328, which the compiler reaches through a register */
    u16 n;

    rec->fB2 = rec->f6E;
    if (step != 0 && (flags & 0x18000000)) {
        rec->f15E = 0x7FFF;
        rec->f6E = rec->f6E - step;
        func_8001A050(0xA0, &rec->pos);
    }
    step = rec->fB2 - rec->f6E; /* the same register serves as the step count and then the change */
    if (step != 0) {
        if (rec->f6E <= 0) {
            if ((u16)(rec->pos.x + 0x400) < 0x401) {
                func_8010D890(&rec->pos);
                rec->f08 = 2;
                rec->f09 = 0;
                *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                return 1;
            }
            rec->f6E = 1;
        }
        if (*(u16 *)(grp + 4) & 4) { /* PS1-layout */
            n = *(u16 *)(grp + 0xE) + step; /* PS1-layout */
            *(u16 *)(grp + 0xE) = n; /* PS1-layout */
            if ((s16)n >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9] * 4) { /* PS1-layout: model record byte */
                *(u16 *)(grp + 0xE) = 0; /* PS1-layout */
                *(u16 *)(grp + 4) |= 0x201; /* PS1-layout */
            }
        }
    }
    return 1;
}

void func_80032488(void *);
void func_8010E5DC(void *, void *);
extern u32 D_80115C58[];

/* Per-frame step of a stage object: runs the handler D_80115C58[f09], calls func_80032488 when the signed
 * byte f0D is 0, then calls func_8010E5DC with the record and the block at +0x500. */
/* Equivalence test (kept): src/pc/functest/st14_func_8010E03C.c (handler dispatch, the signed flag, callback mutations, all calls). */
/* FAKEMATCH(D7): the raw +0x500 sub-record pointer is formed at the top and passed once after the handler call and func_80032488 (D7, refused 2026-11-02 / 11-11) */
void func_8010E03C(ObjHdr *object) {
    u8 *update_block = (u8 *)object + 0x500; /* PS1-layout */

    PS1_FN(StgFn, D_80115C58[((u8 *)object)[9]])((StgRec *)object); /* PS1-layout */
    if (*(s8 *)&((u8 *)object)[0xD] == 0) { /* PS1-layout */
        func_80032488(object);
    }
    func_8010E5DC(object, update_block);
}

/* The device `sub = (...)rec + 0x500` (taken at entry and held across two calls for one use) is needed for the bytes: the plain form (address at its use) is 236 B against 252 B, so this copy stays FUNCTIONAL (the devicelint ruling, keeping the device C). */
#ifdef NON_MATCHING
/* Title-controller init: sets the flag bits and the facing (f56: 0xC00 or 0x800 by f03), loads the words at +0x158/+0x15C, writes the 0x4210 brightness halfword into each of the 0x18 entries from +0x186
 * (stride 8), sets bit 15 of the halfword at +0x22E, clears the bytes at +0x10B and +0x117, sets the four slot bytes to -1 (+0x143, +0x147, +0x14B, +0x14F) and steps to the next state.
 * The same function as st0e's func_80100BAC (identical asm: tools/families.py). */
void func_8010E0B0(StgRec *rec) {
    StgTabRec *sub = (StgTabRec *)((u8 *)rec + 0x500); /* PS1-layout */
    u32 i;

    rec->f00 |= 2;
    rec->f54 = 0;
    if (rec->f03 == 0) {
        rec->f56 = 0xC00;
    } else {
        rec->f56 = 0x800;
    }
    rec->f158 = 0x02000200;
    rec->f58 = 0;
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: one word over f15C and f15E */
    rec->f15E = 0;
    for (i = 0; i < 0x18; i++) {
        *(s16 *)((u8 *)rec + 0x186 + i * 8) = 0x4210; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x22E) |= 0x8000; /* PS1-layout */
    func_8002F9C4((u8 *)rec, NULL);
    func_800322A8((u8 *)rec, 0, 0);
    func_8010E594((s32)PS1_A(rec), (void *)sub, 0);
    rec->f10B = 0;
    rec->f117 = 0;
    rec->f143 = -1;
    rec->f147 = -1;
    rec->f14B = -1;
    rec->f14F = -1;
    rec->state = 0;
    rec->f0D++;
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010E0B0);
#endif

/* When state == 0: func_800322A8(rec, 2, 0), f0D = 0, state += 1. Every call: pos.x += 3 if f03 ==
 * 0, else pos.z += 3; then pos2, fix2 and rot2 are copied from pos, fix and rot. */
void func_8010E1AC(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 2, 0);
        rec->f0D = 0;
        rec->state++;
    }
    if (rec->f03 == 0) {
        m->pos.x += 3;
    } else {
        m->pos.z += 3;
    }
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
}

extern s32 D_800C4C58;

/* When state == 0: func_800322A8(rec, 0x10, 0), state += 1. Every call, when D_800C4C58 == 0x4B:
 * func_8010E594(rec, the sub-record at +0x500, 1). */
void func_8010E28C(StgRec *rec) {
    StgRec *subrecord = (StgRec *)((u8 *)rec + 0x500); /* PS1-layout */

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0x10, 0);
        rec->state++;
    }
    if (D_800C4C58 == 0x4B) {
        func_8010E594((s32)PS1_A(rec), (void *)subrecord, 1);
    }
}

/* When state == 0: func_800322A8(rec, 0x11, 0), the bytes at +0x10B and +0x117 = -1, the bytes at
 * +0x143 and +0x147 = 0, state += 1. Then switch on D_800C4C58, with sub = the record at +0x500.
 * Case 0xBF: func_8010E594(rec, sub, 2). Case 0xC9: func_8010E594(rec, sub, 3). Case 0xCD:
 * func_8010E594(rec, sub, 4), then the bytes at +0x14B and +0x14F = 0. Other values do nothing. */
void func_8010E304(StgRec *r) {
    StgRec *sub;

    sub = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x11, 0);
        r->f10B = -1;
        r->f117 = -1;
        r->f143 = 0;
        r->f147 = 0;
        r->state += 1;
    }
    switch (D_800C4C58) {
    case 0xBF:
        func_8010E594((s32)PS1_A(r), sub, 2);
        return;
    case 0xC9:
        func_8010E594((s32)PS1_A(r), sub, 3);
        return;
    case 0xCD:
        func_8010E594((s32)PS1_A(r), sub, 4);
        r->f14B = 0;
        r->f14F = 0;
        return;
    }
}

/* When state == 0: func_800322A8(rec, 0x12, 0), func_8010E594(rec, the sub-record at +0x500, 5),
 * state += 1. */
void func_8010E3EC(StgRec *rec) {
    StgRec *r = (StgRec *)((u8 *)rec + 0x500); /* PS1-layout */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0x12, 0);
        func_8010E594((s32)PS1_A(rec), r, 5);
        rec->state += 1;
    }
}

extern u8 D_800C4C48[]; /* main's scene record */

/* Initializes the record's heading f56, animation 0x14 (func_800322A8) and six status bytes on its
 * first pass, and resets its +0x500 sub-record through func_8010E594 with table index 8. On every
 * pass the scene word at +0x10 may re-reset the sub-record with index 6, 7 or 8. */
void func_8010E454(StgRec *r) {
    StgRec *sub;
    u8 *scene = D_800C4C48; /* the scene address is held in a register from the start, as the original does; reading D_800C4C48 + 0x10 directly folds to a lone lw */

    sub = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (r->state == 0) {
        if (r->f03 == 0) {
            r->f56 = 0x100;
        } else {
            r->f56 = 0x400;
        }
        func_800322A8((u8 *)r, 0x14, 0);
        r->f117 = 0;
        r->f10B = 0;
        r->f14B = -1;
        r->f147 = -1;
        r->f143 = -1;
        r->f14F = -1;
        func_8010E594((s32)PS1_A(r), (void *)sub, 8);
        r->state += 1;
    }
    switch (*(s32 *)(scene + 0x10) /* PS1-layout */) {
    case 0xA0:
    case 0x1E:
        func_8010E594((s32)PS1_A(r), (void *)sub, 6);
        return;
    case 0x7C:
    case 0x46:
        func_8010E594((s32)PS1_A(r), (void *)sub, 7);
        return;
    case 0x5A:
    case 0x8C:
        func_8010E594((s32)PS1_A(r), (void *)sub, 8);
        return;
    }
}

extern s32 D_80115D54[];
extern s32 D_80115D78[];

/* Resets the sub-record r: the halfwords at +0, +4, +6 and +0xA = 0, the halfwords at +2 and +8 =
 * -1, the word at +0xC = D_80115D54[table_index], the word at +0x10 = D_80115D78[table_index]. the first parameter is unused. */
void func_8010E594(s32 unused, StgRec *r, s32 table_index) {
    *(u16 *)((u8 *)r + 0x04) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x00) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x0A) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x06) = 0; /* PS1-layout */
    *(s16 *)((u8 *)r + 0x08) = -1; /* PS1-layout */
    *(s16 *)((u8 *)r + 0x02) = -1; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x0C) = D_80115D54[table_index]; /* PS1-layout */
    r->f10 = D_80115D78[table_index];
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);

typedef struct {
    s16 f0;
    s16 f2;
    s16 f4;
    s16 f6;
    s16 f8;
    s16 fA;
    u32 fC;
    u32 f10;
} StgSelPair;
PS1_LAYOUT(StgSelPair, 0x14);

/* Steps two (s16) tables of the record r (a StgSelPair), table words at +0xC and +0x10. For each:
 * when the entry after the current index is not 0x3FFF, the index (+4 / +0xA) is reset to 0 if
 * that entry is 0x7FFF, else incremented; the current entry (+0 / +6) is then loaded; when it
 * differs from the previous one (+2 / +8), func_8002D320(the word at obj + 0x88, 0x110010 /
 * 0x130012, func_8002D404(entry, 0x2A, 0x33, 6)) is called; the previous entry is then set to the
 * current one. */
void func_8010E5DC(void *obj, void *sel) {
    StgSelPair *r = sel;

    if (PS1_P(s16, r->fC)[r->f4 + 1] != 0x3FFF) {
        if (PS1_P(s16, r->fC)[r->f4 + 1] == 0x7FFF) {
            r->f4 = 0;
        } else {
            r->f4 = r->f4 + 1;
        }
    }
    r->f0 = PS1_P(s16, r->fC)[r->f4];
    if (r->f0 != r->f2) {
        func_8002D320(*(u32 *)((u8 *)obj + 0x88) /* PS1-layout */, 0x110010, func_8002D404(r->f0, 0x2A, 0x33, 6));
    }
    r->f2 = r->f0;
    if (PS1_P(s16, r->f10)[r->fA + 1] != 0x3FFF) {
        if (PS1_P(s16, r->f10)[r->fA + 1] == 0x7FFF) {
            r->fA = 0;
        } else {
            r->fA = r->fA + 1;
        }
    }
    r->f6 = PS1_P(s16, r->f10)[r->fA];
    if (r->f6 != r->f8) {
        func_8002D320(*(u32 *)((u8 *)obj + 0x88) /* PS1-layout */, 0x130012, func_8002D404(r->f6, 0x2A, 0x33, 6));
    }
    r->f8 = r->f6;
}

void func_8003346C(u8 *);
void func_80033A28(u8 *);
extern u32 D_80115D9C[];

/* Calls D_80115D9C[f09](rec); then pos2, fix2 and rot2 = pos, fix and rot. When f0D == 0:
 * func_80032488(rec); else func_80033A28(rec) and func_8003346C(rec). */
void func_8010E728(ObjHdr *h) {
    PS1_FN(StgFn, D_80115D9C[((StgRec *)h)->f09])((StgRec *)h);
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    if (((StgRec *)h)->f0D == 0) {
        func_80032488(h);
    } else {
        func_80033A28((u8 *)h);
        func_8003346C((u8 *)h);
    }
}

/* When state == 0: mask 0x02 set in f00, func_8002F9C4(rec, &f03), f158 = 0x02000200, f15C = 0x200
 * (with f15E as one word) and then f15E = 0x4210, f56 = 0x800, func_800322A8(rec, 0, 0), f0D += 1,
 * f0E += 1, state += 1. */
void func_8010E800(StgRec *rec) {
    if (rec->state == 0) {
        rec->f00 |= 2;
        func_8002F9C4((u8 *)rec, &rec->f03);
        rec->f158 = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set again below */
        rec->f15E = 0x4210;
        rec->f56 = 0x800;
        func_800322A8((u8 *)rec, 0, 0);
        rec->f0D++;
        rec->f0E++;
        rec->state++;
    }
}

/* When (s8)f0E == 0: pos.y -= 6. */
void func_8010E8A0(StgRec *r) {
    if ((s8)r->f0E == 0) {
        r->pos.y -= 6;
    }
}


/* When state == 0: func_800322A8(rec, 1, 0), f0D = 0, state += 1. Every call, when the byte at
 * +0xA4 == 0x56: f0D += 1. */
void func_8010E8C8(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 1, 0);
        rec->f0D = 0;
        rec->state = (u8)(rec->state + 1);
    }
    if (*((u8 *)rec + 0xA4) == 0x56) { /* PS1-layout */
        rec->f0D = (s8)(rec->f0D + 1);
    }
}

/* When (s8)f0E == 0: pos.y += 3. */
void func_8010E934(StgRec *r) {
    if ((s8)r->f0E == 0) {
        r->pos.y += 3;
    }
}

/* With t = the byte at +0xA4: pos.y += 5 if t < 0x5E, else pos.y -= 1 if t < 0x6F. Then with
 * t reread: pos.z += 0xB if t < 0x67, else pos.z -= 0x10 if t < 0x6F. */
void func_8010E95C(StgRec *rec) {
    u8 t;

    t = *(u8 *)((u8 *)rec + 0xA4) /* PS1-layout */;
    if (t < 0x5E) {
        rec->pos.y += 5;
    } else if (t < 0x6F) {
        rec->pos.y -= 1;
    }
    t = *(u8 *)((u8 *)rec + 0xA4) /* PS1-layout */;
    if (t < 0x67) {
        rec->pos.z += 0xB;
    } else if (t < 0x6F) {
        rec->pos.z -= 0x10;
    }
}

extern u32 D_80115DB0[];

/* Runs the state handler of a stage record: calls the function that the table D_80115DB0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010E9DC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115DB0[obj->f08])(obj);
}

void func_8005D4D4(void);
s32 func_80048E6C(u8 *);
extern u32 D_8009884C;
extern u8 D_80115DBC[];

/* Initialiser. Sets the halfwords at +0x158, +0x15A and f15C to 0x200, f15E = 0x4210, f54 = 0, f56
 * = 0x800, f58 = 0, f44, f46, f48, f4C, f4E and f50 zero, mask 0x02 set in f00; h =
 * func_80048E6C(rec), f20 = h, pos.y = h >> 16; func_8002F9C4(rec, 0); func_8005D4D4(); f78 = the
 * address of D_80115DBC; v = byte +8 of the record whose address is the word at D_8009884C + f02 *
 * 4; fB2 = f74 = 0; the word at +0x4E0 = 0; f570 and the halfword at +0x572 = 0; fB0 = f6E = v <<
 * 4. In the sub-record at +0x4E0: six rounds clearing two words at +0x3C + i * 8 and +0x40 + i * 8
 * and one word at +0x6C + i * 4, the halfword at +0x88 = 0x72, f04 = -0x100, f08 = -0x1700, the
 * halfword at +0x8A = 0, f06 = -1. Finally func_800322A8(rec, 0, 0), f08 = 1, f09 = 0, state = 0,
 * f0B = 0. */
void func_8010EA18(StgRec *rec) {
    StgTabRec *t;
    s32 h;
    s32 v;
    u32 i;
    u8 *p;

    *(u16 *)&rec->f158 = 0x200;
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    rec->f15E = 0x4210;
    rec->f54 = 0;
    rec->f56 = 0x800;
    rec->f58 = 0;
    rec->f48 = 0;
    rec->f46 = 0;
    rec->f44 = 0;
    rec->f50 = 0;
    rec->f4E = 0;
    rec->f4C = 0;
    rec->f00 |= 2;
    h = func_80048E6C((u8 *)rec);
    rec->f20 = h;
    rec->pos.y = h >> 0x10;
    func_8002F9C4((u8 *)rec, 0);
    t = (StgTabRec *)((u8 *)rec + 0x4E0); /* PS1-layout */
    func_8005D4D4();
    i = 0; /* set before the f78 store: the original's counter register is loaded here */
    rec->f78 = (s32)PS1_A(D_80115DBC);
    v = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[8]; /* PS1-layout: entry of the table, byte +8 */
    p = (u8 *)t;
    rec->fB2 = 0;
    rec->f74 = 0;
    *(u32 *)t = 0; /* PS1-layout */
    rec->f570 = 0;
    *(s16 *)((u8 *)rec + 0x572) = 0; /* PS1-layout */
    rec->fB0 = (u32)v << 4;
    rec->f6E = (u32)v << 4;
    do {
        *(u32 *)((u8 *)t + 0x3C + i * 8) = 0; /* PS1-layout */
        *(u32 *)((u8 *)t + 0x40 + i * 8) = 0; /* PS1-layout */
        *(u32 *)(p + 0x6C) = 0; /* PS1-layout */
        p += 4;
        i += 1;
    } while (i < 6);
    *(s16 *)((u8 *)t + 0x88) = 0x72; /* PS1-layout */
    t->f04 = -0x100;
    t->f08 = -0x1700;
    *(s16 *)((u8 *)t + 0x8A) = 0; /* PS1-layout */
    t->f06 = -1;
    func_800322A8((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

s32 func_800302E4(u8 *, u8 *);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8010ED0C(StgRec *);
void func_8010EE98(StgRec *);
void func_8010EFF8(StgRec *);
extern u32 D_80115DC8[];
extern u32 D_80115DE4[];

/* The area at +0x4E0 of this boss record as its per-frame code uses it (PS1-layout). */
typedef struct {
    u8 pad0[4];
    StgPos target_pos;   /* 0x04, the position handed to func_800302E4 */
    u8 pad0C[0x78];
    s32 distance;        /* 0x84, func_800302E4's result */
    u16 timer;           /* 0x88 */
    u16 count;           /* 0x8A */
    u16 threshold_hits;  /* 0x8C, how many of D_80115DE4's six thresholds f80 reached this frame */
    u8 pad8E[6];
    u32 gate;            /* 0x94 */
} St14Area4E0;
PS1_LAYOUT(St14Area4E0, 0x98);
STATIC_ASSERT(STG_OFF(St14Area4E0, distance) == 0x84, area4e0_distance);
STATIC_ASSERT(STG_OFF(St14Area4E0, threshold_hits) == 0x8C, area4e0_threshold_hits);

/* Per frame. Copies pos, fix and rot to their previous-frame slots, counts how many of D_80115DE4's six
 * thresholds f80 reached and stores the distance from pos to the target, then runs the state handler
 * D_80115DC8[f09]. Unless f08 == 2: changes or steps the animation, runs func_8010EFF8 and func_8010EE98,
 * and when mask 0x02 of f00 is set calls func_8002C8CC(rec, 0x138, 0x200, 0). */
void func_8010EB70(StgRec *rec) {
    St14Area4E0 *body = (St14Area4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    u32 i;
    u8 anim; /* NEEDED (formlint): the field is an unsigned byte (lbu); s32 or u32 gives 1 differing line. */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->fAD = rec->fAC;
    rec->f75 = rec->f74;
    func_8010ED0C(rec);
    body->threshold_hits = 0;
    for (i = 0; i < 6; i++) {
        if ((u32)rec->f80 >= D_80115DE4[i]) {
            body->threshold_hits = body->threshold_hits + 1;
        }
    }
    body->distance = func_800302E4((u8 *)&rec->pos, (u8 *)&body->target_pos);
    PS1_FN(StgFn, D_80115DC8[rec->f09])(rec);
    if (rec->f08 != 2) {
        anim = rec->fAC;
        if (anim != rec->fAD) {
            func_800322A8((u8 *)rec, anim, 0);
        } else {
            func_80032488(rec);
        }
        func_8010EFF8(rec);
        func_8010EE98(rec);
        if (rec->f00 & 2) {
            func_8002C8CC((u8 *)rec, 0x138, 0x200, 0);
        }
    }
}

s32 func_80053A08(s32, s32);

/* sub = rec + 0x4E0. The halfword at +0x56E = 0. When the halfword at scratchpad +2 has its low
 * two bits clear and fB2 != 0: fB2 -= 1. a = the OR of (word at sub + 0x3C + i * 8) & 0xFFFFFF for
 * i = 1..5. When a != 0: func_8001A050(0xA3, &pos). Else a = (word at sub + 0x3C) & 0xFFFFFF, and
 * when a != 0: if the halfword at sub + 0x90 != 0, func_8001A050(0xA3, &pos); else f6E -= a, fB2 =
 * (u16)fB2 + a, func_8001A050(0xA0, &pos), f15E = 0x7FFF, and then: when f6E <= 0, f6E = 0 and the
 * halfword at sub + 0x8E = -1; otherwise, when the halfword at sub + 0x92 == 0 and fB0 / 4 * 3 >=
 * f6E, func_80053A08(0, 0xF) and that halfword = 1, and when fB2 >= 0x10 * byte +9 of the record
 * whose address is the word at D_8009884C + f02 * 4, the halfword at sub + 0x8E = 1.
 * FUNCTIONAL: byte-identical C, but the fake-match tier may not keep cast stores over narrower fields (D14/D16/cast-read): its halfword stores at +0x56E/+0x572 (sub + 0x8E/0x92) and word reads in pad502 through byte-offset casts. The
 * early raw +0x4E0 address is the D7 device as well. PS1 build is INCLUDE_ASM (m7-retry34afix, review of m7-retry34a). */
#ifdef NON_MATCHING
void func_8010ED0C(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *sub;
    s32 a2;
    s32 i;
    s16 t; /* NEEDED (formlint): local `t`: s16 -> s32: 13 differing lines, size 396 -> 392 B */
    u32 tick;

    sub = (u8 *)r + 0x4E0 /* PS1-layout */;
    tick = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3; /* read into a local first so the store below fills the branch delay slot, as in the original */
    r->f56E = 0;
    if (!tick) {
        t = r->fB2;
        if (t != 0) {
            r->fB2 = (s16)(t - 1);
        }
    }
    a2 = 0;
    for (i = 1; i < 6; i++) {
        a2 |= *(u32 *)(sub + i * 8 + 0x3C) /* PS1-layout */ & ((1u << 24) - 1);
    }
    if (a2 != 0) {
        func_8001A050(0xA3, (StgPos *)((u8 *)r + 0x14) /* PS1-layout */);
    } else {
        a2 = *(u32 *)(sub + 0x3C) & ((1u << 24) - 1); /* PS1-layout */
        if (a2 != 0) {
            if (*(s16 *)(sub + 0x90) != 0) { /* PS1-layout */
                func_8001A050(0xA3, (StgPos *)((u8 *)r + 0x14) /* PS1-layout */);
            } else {
                r->f6E = (s16)(r->f6E - a2);
                r->fB2 = (s16)((u16)r->fB2 + a2);
                func_8001A050(0xA0, (StgPos *)((u8 *)r + 0x14) /* PS1-layout */);
                r->f15E = 0x7FFF;
                if (r->f6E <= 0) {
                    r->f6E = 0;
                    *(s16 *)(sub + 0x8E) = -1; /* PS1-layout */
                } else {
                    if (*(s16 *)(sub + 0x92) == 0 && r->fB0 / 4 * 3 >= r->f6E) { /* PS1-layout */
                        func_80053A08(0, 0xF);
                        *(s16 *)(sub + 0x92) = 1; /* PS1-layout */
                    }
                    if (r->fB2 >= PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[9] /* PS1-layout */ * 0x10) {
                        *(s16 *)(sub + 0x8E) = 1; /* PS1-layout */
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010ED0C);
#endif

extern s8 D_80115DFC[6];
extern s16 D_80115E04[6];

/* sub = rec + 0x4E0. D_80115E04[5] = 0x48 when the word at +0x560 is 0, else 0xC0. For each of 6
 * entries i: the word at sub + 0x3C + i * 8 = 0; the StgPos at sub + 0xC + i * 8 =
 * f180[D_80115DFC[i]]; func_800341BC(that StgPos, D_80115E04[i], 0, 0x8000, f01, sub + 0x3C + i *
 * 8, (the word at sub + 0x6C + i * 4) | 0x04080000, 0, 0 for i == 0 and 0x80 otherwise).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010EE98(StgRec *record) {
    /* device: early address held across calls (D7), refused */
    u8 *rec = (u8 *)record + 0x4E0; /* PS1-layout: the six 8-byte entries from +0x4E0 (positions at +0xC, near-object records at +0x3C), the words at +0x6C */
    u8 *p;
    u32 i;
    s32 idx;

    if (*(u32 *)((u8 *)record + 0x560) /* PS1-layout */ == 0) {
        D_80115E04[5] = 0x48;
    } else {
        D_80115E04[5] = 0xC0;
    }
    i = 0;
    do {
        p = rec + i * 8;
        *(u32 *)(p + 0x3C) /* PS1-layout */ = 0;
        idx = D_80115DFC[i];
        *(StgPos *)(p + 0xC) /* PS1-layout */ = *(StgPos *)&record->f180[idx];
        /* PS1-layout: rec + 0xC (position), rec + 0x3C (near-object record) and the word table at rec + 0x6C, as in the declaration of rec */
        if (i == 0) { /* entry 0 is its own arm (offsets folded, last argument 0), kept for the match */
            func_800341BC(rec + 0xC, D_80115E04[0], 0, 0x8000, record->f01, rec + 0x3C, *(u32 *)(rec + 0x6C) | 0x04080000, 0, 0);
        } else {
            /* PS1-layout: entry i's position (rec + 0xC + i * 8), near-object record (rec + 0x3C + i * 8) and word (rec + 0x6C + i * 4) */
            func_800341BC(rec + (i * 8 + 0xC), D_80115E04[i], 0, 0x8000, record->f01, rec + (i * 8 + 0x3C), ((u32 *)(rec + 0x6C))[i] | 0x04080000, 0, 0x80);
        }
        i += 1;
    } while (i < 6U);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010EE98);
#endif

/* flags = the word at +0x4E0 = 0. When func_8004B414(rec) has any of mask 0xF00: flags |= 1. When
 * (s8)f74 == 0: h = func_80048E6C(rec); if h != pos2.y, then only when (s8)pad75[0] == 0: pos =
 * pos2, fix = fix2, flags |= 4; if h == pos2.y: pos.y = h and fix2.y = h << 16. Then, still inside
 * the f74 test, flags |= 2.
 * FUNCTIONAL: byte-identical C, but the fake-match tier may not keep cast stores over narrower fields (D14/D16/cast-read): its word stores at +0x4E0 into the byte array f4E0 through a cast pointer. The
 * early raw +0x4E0 address is the D7 device as well. PS1 build is INCLUDE_ASM (m7-retry34afix, review of m7-retry34a). */
#ifdef NON_MATCHING
void func_8010EFF8(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u32 *flags = (u32 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    s32 h;

    *flags = 0;
    if (func_8004B414((u8 *)rec) & 0xF00) {
        *flags |= 1;
    }
    if (*(s8 *)&rec->f74 == 0) {
        h = func_80048E6C((u8 *)rec);
        if (h != ((StgMove *)rec)->pos2.y) {
            if (*(s8 *)&rec->f75 == 0) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                *flags |= 4;
            }
        } else {
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix2.y = (u32)h << 16;
        }
        *flags |= 2;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010EFF8);
#endif

/* Calls func_8010F888(rec). */
void func_8010F0F0(StgRec *rec) {
    func_8010F888(rec);
}

#include "distbyte.h"
s32 func_8010F934(StgRec *arg0);
void func_8010F8B8(StgRec *arg0);
void func_8010F8E4(StgRec *arg0);
void func_8010F900(StgRec *arg0);

/* When func_8010F934(rec) == 0 (else nothing happens): f56 = ((u16)f56 + func_80031BEC(&pos, the
 * player pos, f56, 0x10)) & 0xFFF. When the word at +0x564 >= 0x600: func_8010F900(rec) and
 * return. When f56A == 0 and (u32)f80 <= 0x15F90: func_8010F8E4(rec) and return; when f56A != 0,
 * f56A -= 1. With sub = rec + 0x4E0 and m the halfword at sub + 0x88: when m == 0,
 * func_8010F8B8(rec) and return if f6E != 0, else the halfword = 0x72; when m != 0 it is
 * decremented. When fA4 is 0xC or 0x2A: func_800398F8(0x1E, 0x64, 0xFA0, &pos) and
 * func_8001A050(0x198, &pos). Last, func_8002FEA4(rec, f44, f46, f48).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010F110(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *sub = (u8 *)rec + 0x4E0; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 n;
    u16 m;
    u8 k;
    s32 hit;

    if (func_8010F934(rec) == 0) {
        rec->f56 = ((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x10)) & 0xFFF;
        if (*(u32 *)((u8 *)rec + 0x564) >= 0x600) { /* PS1-layout */
            func_8010F900(rec);
            return;
        }
        n = rec->f56A;
        if (n == 0) {
            if (rec->f80 <= 0x15F90U) {
                func_8010F8E4(rec);
                return;
            }
        } else {
            rec->f56A = n - 1;
        }
        m = *(u16 *)(sub + 0x88); /* PS1-layout */
        if (m == 0) {
            if (rec->f6E != 0) {
                func_8010F8B8(rec);
                return;
            }
            *(u16 *)(sub + 0x88) = 0x72; /* PS1-layout */
        } else {
            *(u16 *)(sub + 0x88) = m - 1; /* PS1-layout */
        }
        k = rec->fA4; /* the two-value test as a flag: the original computes (k == 0xC), then overrides it for 0x2A */
        hit = k == 0xC;
        if (k == 0x2A) {
            hit = 1;
        }
        if (hit) {
            func_800398F8(0x1E, 0x64, 0xFA0, (s16 *)&rec->pos);
            func_8001A050(0x198, &rec->pos);
        }
        func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010F110);
#endif

/* When fA7 != 0: func_8010F888(rec) and return. Then on fA4: 0x12 sets f44 = 0x400; 0x15 calls
 * func_8001A050(0x19C, &pos), sets f44 = (the halfword at +0x56C + 1) * 0x140 and the words at
 * +0x54C and +0x550 to byte +0xA of the record whose address is the word at D_8009884C + f02 *
 * 4, | 0x01000000; 0x20 calls func_8001A050(0x19D, &pos) and func_800398F8(0x1E, 0x64, 0x1388,
 * &pos). With sub = rec + 0x4E0, when fA4 == 0x28 or any of the 6 words at sub + 0x3C + i * 8
 * has mask 0x02000000: f44 = 0 and the words at sub + 0x6C and sub + 0x70 = 0. When f44 != 0:
 * f56 = (f56 + func_80031BEC(&pos, the player pos, f56, 0x30)) & 0xFFF, then func_8002FEA4(rec,
 * f44, f46, f48).
 * FUNCTIONAL: byte-identical C, but the fake-match tier may not keep cast stores over narrower fields (D14/D16/cast-read): its word stores at +0x54C/+0x550 into pad502 through byte-offset casts (the st05 func_8011DE74 form). The
 * early raw +0x4E0 address is the D7 device as well. PS1 build is INCLUDE_ASM (m7-retry34afix, review of m7-retry34a). */
#ifdef NON_MATCHING
void func_8010F268(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    PL_WORK *pl;
    u8 *sub = (u8 *)rec + 0x4E0; /* PS1-layout */
    s32 i;
    s32 hit;

    pl = (PL_WORK *)D_800B51B0; /* assigned here, not at the declaration: moves the lui after the first load (matching form) */
    if (rec->fA7 != 0) {
        func_8010F888(rec);
        return;
    }
    if (rec->fA4 == 0x12) {
        rec->f44 = 0x400;
    }
    if (rec->fA4 == 0x15) {
        func_8001A050(0x19C, &rec->pos);
        rec->f44 = (rec->f56C + 1) * 0x140;
        /* NEEDED (formlint): rec->f02 is read twice below; one cached local of its own type: 13 differing lines, size 444 -> 440 B */
        *(u32 *)((u8 *)rec + 0x54C) /* PS1-layout */ = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[0xA] /* PS1-layout */ | 0x01000000;
        *(u32 *)((u8 *)rec + 0x550) /* PS1-layout */ = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[0xA] /* PS1-layout */ | 0x01000000;
    }
    if (rec->fA4 == 0x20) {
        func_8001A050(0x19D, &rec->pos);
        func_800398F8(0x1E, 0x64, 0x1388, (s16 *)&rec->pos);
    }
    hit = 0;
    for (i = 0; i < 6; i++) {
        hit |= *(u32 *)(sub + 0x3C + i * 8) /* PS1-layout */ & 0x02000000;
    }
    if (rec->fA4 == 0x28 || hit != 0) {
        rec->f44 = 0;
        *(u32 *)(sub + 0x6C) /* PS1-layout */ = 0;
        *(u32 *)(sub + 0x70) /* PS1-layout */ = 0;
    }
    if (rec->f44 != 0) {
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x30)) & 0xFFF;
        func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010F268);
#endif

/* When func_8010F934(rec) == 0: f56 = (f56 + 8) & 0xFFF. When fA4 == 0xD: func_8001A050(0x199,
 * &pos) and the word at +0x560 = byte +0xB of the record whose address is the word at D_8009884C +
 * f02 * 4, | 0x01000000. When fA7 != 0: the word at +0x560 = 0 and func_8010F888(rec). */
void func_8010F424(StgRec *rec) {
    if (func_8010F934(rec) == 0) {
        rec->f56 = (rec->f56 + 8) & 0xFFF;
        if (rec->fA4 == 0xD) {
            func_8001A050(0x199, &rec->pos);
            *(u32 *)((u8 *)rec + 0x560) /* PS1-layout */ = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[0xB] /* PS1-layout */ | 0x01000000;
        }
        if (rec->fA7 != 0) {
            *(u32 *)((u8 *)rec + 0x560) /* PS1-layout */ = 0;
            func_8010F888(rec);
        }
    }
}

/* When fA7 != 0: func_8010F888(rec). */
void func_8010F4C4(StgRec *rec) {
    if (rec->fA7 != 0) {
        func_8010F888(rec);
    }
}

void func_80047148(void *, void *);
void func_8005D4E8(void);
void func_8005D6E8(void *);

/* When fA7 != 0: fx = func_80031618(); when it is not NULL: kind = 5, f2 = 0x80, f3 = 0, f38 =
 * pos, f0D = 2. Then, whether or not fx was NULL: func_80047148(rec, &pos), func_8005D4E8(),
 * func_8005D6E8(rec), f08 = 2, f09 = 0, state = 0, f00 &= 0xFD. */
void func_8010F4F4(StgRec *rec) {
    StgFx *fx;

    if (rec->fA7 != 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0;
            fx->f38 = rec->pos;
            fx->f0D = 2;
        }
        func_80047148(rec, &rec->pos);
        func_8005D4E8();
        func_8005D6E8(rec);
        rec->f08 = 2;
        rec->f09 = 0;
        rec->state = 0;
        rec->f00 = rec->f00 & 0xFD;
    }
}

extern u32 D_80115E10[];

/* Runs the state handler of a stage record: calls the function that the table D_80115E10 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010F5AC(StgRec *obj) {
    PS1_FN(StgFn, D_80115E10[obj->state])(obj);
}

void func_8010F9AC(StgRec *r);

/* func_8010F9AC(rec). When fA7 != 0: fAC = 7, f44 = 0x300, f46 = -0x480, f4E = 0x48, f74 = 1,
 * func_8001A050(0x19A, &pos), state += 1. */
void func_8010F5E8(StgRec *rec) {
    func_8010F9AC(rec);
    if (rec->fA7 != 0) {
        rec->fAC = 7;
        rec->f44 = 0x300;
        rec->f46 = -0x480;
        rec->f4E = 0x48;
        rec->f74 = 1;
        func_8001A050(0x19A, &rec->pos);
        rec->state += 1;
    }
}

/* func_8010F9AC(rec); func_8002FEA4(rec, f44, f46, f48); f46 = (u16)f46 + (u16)f4E. When fA7 != 0:
 * fAC = 8, state += 1. */
void func_8010F660(StgRec *rec) {
    func_8010F9AC(rec);
    func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
    rec->f46 = (u16) rec->f46 + (u16) rec->f4E;
    if (rec->fA7 != 0) {
        rec->fAC = 8;
        rec->state += 1;
    }
}

/* func_8010F9AC(rec). When (s8)f74 == 0: fAC = 9, the word at +0x574 = 0, f568 = 0, f56A = 3,
 * func_8001A050(0x19B, &pos); fx = func_80031618(); when it is not NULL: kind = 5, f2 = 0x80, f3 =
 * 6, f38 = pos, f0C, f0D and f0E = 0, f0F = 1, and the word at +0x574 = the address of fx; then
 * state += 1 and return. When f74 != 0: func_8002FEA4(rec, f44, f46, f48) and f46 = (u16)f46 +
 * (u16)f4E. */
void func_8010F6C8(StgRec *rec) {
    StgFx *fx;

    func_8010F9AC(rec);
    if (*(s8 *)&rec->f74 == 0) {
        rec->fAC = 9;
        *(u32 *)((u8 *)rec + 0x574) = 0; /* PS1-layout */
        rec->f568 = 0;
        rec->f56A = 3;
        func_8001A050(0x19B, &rec->pos);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 6;
            fx->f38 = rec->pos;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0E = 0;
            fx->f0F = 1;
            *(u32 *)((u8 *)rec + 0x574) = PS1_A(fx); /* PS1-layout */
        }
        rec->state += 1;
        return;
    }
    func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
    rec->f46 = (u16) rec->f46 + (u16) rec->f4E;
}

extern s16 D_80115E20[];
extern u16 D_80115E28[];

STATIC_ASSERT(STG_OFF(St14Area4E0, timer) == 0x88, area4e0_timer);
STATIC_ASSERT(STG_OFF(St14Area4E0, count) == 0x8A, area4e0_count);
STATIC_ASSERT(STG_OFF(St14Area4E0, gate) == 0x94, area4e0_gate);
/* Steps a table-driven effect countdown, then enters the next state when the
 * external gate is clear and fA7 is set. D_80115E20 supplies the signed effect
 * argument; D_80115E28 supplies unsigned timer reloads. Their wider role is unknown. */
void Stg_countdown_gate_step(StgRec *rec) {
    St14Area4E0 *countdown = (St14Area4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */

    if (countdown->timer == 0) {
        u16 count = countdown->count; /* Truncate before indexing: u32/s32 differs 5 lines, 200 vs 204 B. */
        if (count != 0) {
            count = count - 1;
            countdown->count = count;
            func_800398F8(0x1E, 0x64, D_80115E20[count], (s16 *)&rec->pos);
        }
        countdown->timer = D_80115E28[countdown->count];
    } else {
        countdown->timer = countdown->timer - 1;
    }
    if (*PS1_P(s8, countdown->gate) /* PS1-layout */ == 0 && rec->fA7 != 0) {
        func_8010F888(rec);
    }
}

/* Sets fAC = 1, f44 = 0x68, f46 = 0, f4E = 0, f568 = 0x72, f570 = 0, f09 = 1, state = 0. */
void func_8010F888(StgRec *rec) {
    rec->fAC = 1;
    rec->f44 = 0x68;
    rec->f46 = 0;
    rec->f4E = 0;
    rec->f568 = 0x72;
    rec->f570 = 0;
    rec->f09 = 1;
    rec->state = 0;
}

/* Sets fAC = 2, f48, f46, f44, f50, f4E and f4C = 0, f09 = 2, state = 0. */
void func_8010F8B8(StgRec *rec) {
    rec->fAC = 2;
    rec->f48 = 0;
    rec->f46 = 0;
    rec->f44 = 0;
    rec->f50 = 0;
    rec->f4E = 0;
    rec->f4C = 0;
    rec->f09 = 2;
    rec->state = 0;
}

/* Sets fAC = 3, f56A = 0x39, f09 = 3, state = 0. */
void func_8010F8E4(StgRec *rec) {
    rec->fAC = 3;
    rec->f56A = 0x39;
    rec->f09 = 3;
    rec->state = 0;
}

/* Sets fAC = 6, f570 = 1, f48, f46, f44, f50, f4E and f4C = 0, f09 = 6, state = 0. */
void func_8010F900(StgRec *rec) {
    rec->fAC = 6;
    rec->f570 = 1;
    rec->f48 = 0;
    rec->f46 = 0;
    rec->f44 = 0;
    rec->f50 = 0;
    rec->f4E = 0;
    rec->f4C = 0;
    rec->f09 = 6;
    rec->state = 0;
}

/* Returns 0 when the halfword at +0x56E is 0. Otherwise, with sub = rec + 0x4E0: fB2 = 0, the 6
 * words at sub + 0x6C + i * 4 = 0, the halfword at sub + 0x90 = 1; when the halfword at sub + 0x8E
 * is > 0 (s16): fAC = 5, f09 = 4; else fAC = 4, f09 = 5; state = 0; returns 1. */
s32 func_8010F934(StgRec *rec) {
    /* PS1-layout: sub is the record at +0x4E0; +0x6C is a word array of 6, +0x8E and +0x90 halfwords */
    u8 *sub = (u8 *)rec + 0x4E0;
    u32 i;

    if (rec->f56E == 0) {
        return 0;
    }
    rec->fB2 = 0;
    for (i = 0; i < 6; i++) {
        *(s32 *)(sub + 0x6C + i * 4) = 0; /* PS1-layout */
    }
    *(s16 *)(sub + 0x90) = 1; /* PS1-layout */
    if (*(s16 *)(sub + 0x8E) > 0) { /* PS1-layout */
        rec->fAC = 5;
        rec->f09 = 4;
    } else {
        rec->fAC = 4;
        rec->f09 = 5;
    }
    rec->state = 0;
    return 1;
}

s32 func_80031BEC(SVECTOR *a, SVECTOR *b, s16 base, s32 lim);

/* turn = func_80031BEC(&pos, the position at +0x4E4, f56, 0x80); f56 = (f56 + turn) & 0xFFF. */
void func_8010F9AC(StgRec *r) {
    s32 turn;

    turn = func_80031BEC((SVECTOR *)((u8 *)r + 0x14) /* PS1-layout */, (SVECTOR *)((u8 *)r + 0x4E4) /* PS1-layout */, r->f56, 0x80);
    r->f56 = (r->f56 + turn) & 0xFFF;
}

void func_8001D854(u8);
void func_8003187C(u8 *);
extern u8 D_80098788;

/* When f09 == 0: when D_80098788 == 0, func_8001D854(0x10) and f09 += 1. When f09 != 0: when
 * D_80098788 == 0, func_8001DA8C(0x50), func_8001A008(0x27, 0, 0), func_8003187C(rec). */
void func_8010F9F8(StgRec *rec) {
    if (rec->f09 == 0) {
        if (D_80098788 == 0) {
            func_8001D854(0x10);
            rec->f09 = rec->f09 + 1;
        }
    } else if (D_80098788 == 0) {
        func_8001DA8C(0x50);
        func_8001A008(0x27, 0, 0);
        func_8003187C((u8 *)rec);
    }
}

void func_80051BAC(u8 *rec);
extern u32 D_80115E60[];

/* Calls D_80115E60[f08](rec). When f03 has mask 0x01 clear: f0F += 1. When (s8)f0F == 6: f0F = 0.
 * A local pos is built from the halfwords at +0x90, +0x92 and +0x94 (its w is never written). When
 * f03 has mask 0x01 clear: func_800341BC(&pos, 0x20, 0, 0x4000 if state != 0 else 0x8000, f01, rec
 * + 0x9C, 0x08000000, 0, 0x80), then func_80051BAC(rec). Always last: func_8002C8CC(rec, 0x3C,
 * 0x200, 0). */
void func_8010FA90(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgPos pos; /* w is never written: the source is read as 8 bytes (stack residue on the PS1, PS1_RESIDUE below) */

    PS1_FN(StgFn, D_80115E60[r->f08])(r);
    if (!(r->f03 & 1)) {
        r->f0F = r->f0F + 1;
    }
    if (*(s8 *)&r->f0F == 6) {
        r->f0F = 0;
    }
    pos.x = *(u16 *)&r->f90;
    pos.y = *(u16 *)((u8 *)r + 0x92) /* PS1-layout */;
    pos.z = *(u16 *)&r->f94;
    PS1_RESIDUE(pos.w);
    if (!(r->f03 & 1)) {
        /* Matching form: the call is duplicated per arm, differing in the 0x4000 / 0x8000 argument; one call with a conditional argument changes codegen. */
        if (r->state != 0) {
            func_800341BC((u8 *)&pos, 0x20, 0, 0x4000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        } else {
            func_800341BC((u8 *)&pos, 0x20, 0, 0x8000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        }
        func_80051BAC((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x3C, 0x200, 0);
}

extern u16 D_80115E48[];
extern u16 D_80115E4A[];
extern u16 D_80115E30[];
extern u16 D_80115E32[];
s32 func_80110510(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_80115E48 with flag 0x80 of byte +3, else D_80115E30), and starts the motion: func_80110510 may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's func_8010F47C (identical asm: tools/families.py). */
void func_8010FBB8(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_8010F8E8, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->f44 = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->f46 = -rec->fA0 << 8;
    rec->f48 = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->f4C = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->f4E = 0x200;
    rec->f8C = 0x2C808080;
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x34) = rec->f1C - ((u32)rec->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x38) = rec->f20; /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x3C) = rec->f24 - ((u32)rec->f48 << 10); /* PS1-layout */
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)rec + 0x96) = D_80115E48[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E4A[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_80115E30[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E32[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)func_80110510(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    rec->f0E &= 0xFB;
    rec->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *arg0);
void func_801108A0(StgRec *arg0, StgFx *arg1);

/* When f9C has mask 0x20000000: f44 = (-rsin(player yaw) * 0x20) >> 4, f46 = -0x1000, f48 =
 * (-rcos(player yaw) * 0x20) >> 4, state = 1, f9C = 0. Else when state != 0 and f9C has any of
 * mask 0x1C000000, or state == 0 and f9C has any of mask 0x1A000000, the kill sequence runs
 * and returns: f9C = 0; fx = func_80031618(), and when it is not NULL func_801108A0(rec, fx); f00 =
 * 0; func_800318D8(rec). Without a kill, f9C = 0. When f03 has no mask 0x01: the same kill
 * sequence (and return) when f7C != 0; when f03 has mask 0x01, f7C = 0. Then: the fix words at +0x1C are copied to
 * +0x34 and pos
 * to +0x2C, f8C = 0x2C808080, the bytes at +0x96 and +0x97 = D_80115E48 and D_80115E4A when f03
 * has mask 0x80, else D_80115E30 and D_80115E32, indexed by (s8)f0F * 2. Stg_integrate_clamped_velocity(rec),
 * func_80030150 on (+0x34, +0x2C) and on (+0x1C, +0x14). When func_80110510(rec) is nonzero (the
 * result << 0x10): f08 = 3, f0D = 0. When (u8)f0C >= 0x96: f08 = 3, f0D = 0; else f0C +=
 * 1. Last: the halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y - 0x10, pos.z, and the byte at +0x76
 * = 0. */
/* FUNCTIONAL: the body stores halfwords into the s32 fields f90/f94 through casts at +0x90/+0x92/+0x94 (UB-class cast stores over other fields, as st00 func_8010F674, re-tiered m7-fakematch3fix) and copies the positions through StgPos32/StgPos views over the u32 fields +0x2C..+0x43; re-tiered m7-fakematch4; equivalence test src/pc/functest/st14_func_8010FDB0.c. */
#ifdef NON_MATCHING
void func_8010FDB0(StgRec *rec) {
    s16 *yaw;
    /* unused frame slot shared with the sibling functions func_801061B4 (in this unit): the same 56 B frame, registers saved at sp+40/44/48, unused local area sp+16..39, sp+52..55 */
    s32 unused_frame[6]; /* unused: the original frame is 0x18 bytes larger (matching form) */

    if (rec->f9C & 0x20000000) {
        yaw = &((PL_WORK *)D_800B51B0)->rot.y; /* a pointer to the yaw: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        rec->f44 = (-rsin(*yaw) * 0x20) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (-rcos(*yaw) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            /* the kill sequence is written out in each arm; cc1 cross-jumps the copies */
            rec->f9C = 0;
            {
                u8 *fx = func_80031618();
                if (fx != NULL) {
                    func_801108A0(rec, (StgFx *)fx);
                }
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        {
            u8 *fx = func_80031618();
            if (fx != NULL) {
                func_801108A0(rec, (StgFx *)fx);
            }
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
            rec->f9C = 0;
            {
                u8 *fx = func_80031618();
                if (fx != NULL) {
                    func_801108A0(rec, (StgFx *)fx);
                }
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    *(StgPos32 *)((u8 *)rec + 0x34) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0x2C) = rec->pos; /* PS1-layout */
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 23 lines (628 -> 604 B) */
        *((u8 *)rec + 0x96) = D_80115E48[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E4A[(s8)rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_80115E30[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E32[(s8)rec->f0F * 2]; /* PS1-layout */
    }
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((func_80110510(rec) << 0x10) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = rec->f0C + 1;
    }
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *((u8 *)rec + 0x76) = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010FDB0);
#endif

/* x, y, z = the halfwords at +0x1E, +0x22, +0x26 (zero-extended). f88 = 0x3D48000E, f8C =
 * 0x2C808080, pos = (x, y, z) and the halfwords at +0x90, +0x92, +0x94 = x, y, z. The bytes at
 * +0x96 and +0x97 = D_80115E48 and D_80115E4A when f03 has mask 0x80, else D_80115E30 and
 * D_80115E32, indexed by (s8)f0F * 2. The halfword at +0x98 = 0x20. fx = func_80031618(), and when
 * it is not NULL func_801108A0(rec, fx). Then f00 = 0 and func_800318D8(rec). */
void func_80110024(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;
    u8 *fx;
    /* unused frame slot shared with the sibling functions func_8010A138, func_8010FBB8, func_801103C4 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original frame is 0x10 bytes larger (matching form) */

    x = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)rec + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)rec + 0x26); /* PS1-layout */
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->pos.x = x;
    *(u16 *)((u8 *)rec + 0x90) = x; /* PS1-layout */
    rec->pos.y = y;
    *(u16 *)((u8 *)rec + 0x92) = y; /* PS1-layout */
    rec->pos.z = z;
    *(u16 *)((u8 *)rec + 0x94) = z; /* PS1-layout */
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        *((u8 *)rec + 0x96) = D_80115E48[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E4A[(s8)rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_80115E30[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E32[(s8)rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    fx = func_80031618();
    if (fx != NULL) {
        func_801108A0(rec, (StgFx *)fx);
    }
    rec->f00 = 0;
    func_800318D8((u8 *)rec);
}

extern s16 D_800B5206[];
/* State 1 of the record's other handler row (see func_8010F674, of which this is the variant without the +0x7C and flag-1 test): the flags +0x9C decide.
 * Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48 = -sin/-cos * 32 >> 4, +0x46 = -0x1000, states +8 and +0xA = 1, +0x4E = 0x200).
 * Else any hit flag (0x1C000000 in state 1, 0x1A000000 in state 0) ends the record: effect func_801108A0, byte +0 = 0 and func_800318D8. Otherwise
 * the shape bytes +0x96/+0x97 come from the frame tables (as in func_8010F47C) while the speeds +0x44/+0x48 are not both 0, +0x34/+0x2C take the
 * positions, Stg_integrate_clamped_velocity steps, func_80110510 may hit, +0x90..+0x94 get the position (+0x92 less 0x10), and the counter +0xD (at most 0x1E, flashing
 * the colour word +0x8C on every frame whose bit it shares with 1 or, from 0xF on, -1) runs out into the hit code, written out at each of its three places (a goto to one copy does not match).
 * The same function as st00's func_8010F9F4 (identical asm: tools/families.py). */
/* FUNCTIONAL: the speed test reads the s16 fields f44/f46 as one word through an s32 cast at +0x44 (a UB-class cast read, refused 2026-11-03), and the body copies the positions through StgPos32/StgPos views over the u32 fields +0x2C..+0x43 and stores halfwords into the s32 fields f90/f94 (UB-class views and cast stores; as st00 func_8010F9F4, re-tiered m7-fakematch3fix); re-tiered m7-fakematch4; equivalence test src/pc/functest/st14_func_80110130.c. */
#ifdef NON_MATCHING
void func_80110130(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st03:func_80105694, st05:func_80108324, st05:func_80111F80 (in other stage overlays): the same 48 B frame, registers saved at sp+32/36/40, unused local area sp+16..31, sp+44..47 */
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->f4C = 0;
        rec->f4E = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                func_801108A0(rec, fx);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_801108A0(rec, fx);
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (*(s32 *)((u8 *)rec + 0x44) != 0 || rec->f48 != 0) { /* PS1-layout: the words +0x44/+0x46 */
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            *((u8 *)rec + 0x96) = D_80115E48[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_80115E4A[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        } else {
            *((u8 *)rec + 0x96) = D_80115E30[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_80115E32[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        }
    }
    *(StgPos32 *)((u8 *)rec + 0x34) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0x2C) = rec->pos; /* PS1-layout */
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    func_80110510(rec);
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_801108A0(rec, fx);
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_80110130);
#endif

/* f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, the byte at +0x76 = 0. func_80030150 on (+0x1C,
 * +0x14). The halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y - 0x10, pos.z. The fix words at
 * +0x1C are copied to +0x34 and pos to +0x2C. The bytes at +0x96 and +0x97 = D_80115E48 and
 * D_80115E4A when f03 has mask 0x80, else D_80115E30 and D_80115E32, indexed by (s8)f0F * 2. The
 * halfword at +0x98 = 0x20, f00 |= 2. */
void func_801103C4(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_8010A138, func_8010FBB8, func_80110024 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original frame is 0x10 bytes larger (matching form) */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    *((u8 *)rec + 0x76) = 0; /* PS1-layout */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    *(StgPos32 *)((u8 *)rec + 0x34) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0x2C) = rec->pos; /* PS1-layout */
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        *((u8 *)rec + 0x96) = D_80115E48[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E4A[(s8)rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_80115E30[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E32[(s8)rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 func_8004B414(u8 *);
extern s8 Game_stage[];
void func_801108F8(StgRec *, StgFx *);
/* ret = 0; hit = func_8004B414(rec). When hit != 0: when hit has mask 0x1000: if |f46| <= 0xA00,
 * ret = 1 and f44, f46, f48, f4C, f4E, f50 = 0; else f46 = |f46 * 0xA0| >> 8 (unsigned shift)
 * and f44, f48 are halved (>> 1). Then, when Game_stage[0] == STAGE_LAKE_JYUN and pos.y == -1:
 * func_80031930(rec), func_8001A050(0x102, &pos), fx = func_80031618(), and when fx is not NULL
 * the 0x34 bytes at +0x88 are copied to fx + 0x14; func_801108F8(rec, fx) is called whether or
 * not fx is NULL. Otherwise: func_8001A050(0xB3, &pos), fx = func_80031618(), and when fx is
 * not NULL: kind = 1, f2 = 0x83, f3 = 0 and the same 0x34-byte copy. When hit has no mask 0x1000:
 * func_8001A050(0xB3, &pos) unless Game_stage[0] == STAGE_LAKE_JYUN and pos.y == -1; then fx =
 * func_80031618() and, when fx is not NULL, the same kind / f2 / f3 and copy. For every nonzero
 * hit, last: func_8004AC8C(rec + 0x44, hit). Returns ret. */
s32 func_80110510(StgRec *rec) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->f46 >= 0 ? rec->f46 <= 0xA00 : -rec->f46 <= 0xA00) {
                ret = 1;
                rec->f44 = 0;
                rec->f46 = 0;
                rec->f48 = 0;
                rec->f4C = 0;
                rec->f4E = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->f46 = r;
                rec->f44 = rec->f44 >> 1;
                rec->f48 = rec->f48 >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                func_80031930((u8 *)rec);
                func_8001A050(0x102, &rec->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                func_801108F8(rec, fx);
            } else {
                func_8001A050(0xB3, &rec->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                func_8001A050(0xB3, &rec->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->f44 += rec->f4C;
    rec->f46 += rec->f4E;
    rec->f48 += rec->f50;
    if (rec->f44 < -0x6000) {
        rec->f44 = -0x6000;
    } else if (rec->f44 > 0x6000) {
        rec->f44 = 0x6000;
    }
    if (rec->f46 < -0x6000) {
        rec->f46 = -0x6000;
    } else if (rec->f46 > 0x6000) {
        rec->f46 = 0x6000;
    }
    if (rec->f48 < -0x6000) {
        rec->f48 = -0x6000;
    } else if (rec->f48 > 0x6000) {
        rec->f48 = 0x6000;
    }
    rec->f1C += (u32)rec->f44 << 8;
    rec->f20 += (u32)rec->f46 << 8;
    rec->f24 += (u32)rec->f48 << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* fx: kind = 5, f2 = 0x80, f3 = 0x42 when rec state == 0, else 2, f38 = rec pos. */
void func_801108A0(StgRec *rec, StgFx *effect) {
    effect->kind = 5;
    effect->f2 = 0x80;
    if (rec->state == 0) {
        effect->f3 = 0x42;
    } else {
        effect->f3 = 2;
    }
    effect->f38 = rec->pos;
}

/* fx: kind = 1, f2 = 0x19, f3 = 0, f38 = rec pos. */
void func_801108F8(StgRec *rec, StgFx *effect) {
    effect->kind = 1;
    effect->f2 = 0x19;
    effect->f3 = 0;
    effect->f38 = rec->pos;
}

extern u32 D_80115E74[];

/* Runs the state handler of a stage record: calls the function that the table D_80115E74 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80110934(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115E74[obj->f08])(obj);
}

s32 func_80030254(u8 *, StgRec *);
s32 func_80049C24(u8 *);
/* f88 = 0x3D08000E, f8C = 0x2C808080, f10 = 0, f78 = 0, f00 |= 0x22. x, y, z = the halfwords at
 * +0x1E, +0x22, +0x26: pos = (x, y, z) and the halfwords at +0x90, +0x92, +0x94 = x, y, z; fix2 =
 * fix, pos2 = pos. The byte at +0x96 = 0xE0, +0x97 = 0x20, the halfword at +0x98 = 0x20, f0D =
 * 0x14, the halfword at +0x9A = 0. Then a switch on f03. Case 3: the halfword at +0x98 = 0x30, f8C
 * = 0x2C8080FF, f0D = 0x28; falls into case 0. Case 0: f08 = 1, f09 = 0, state = 0, f0B = 0x78,
 * f0E = 0, f44 = (u32)(-rsin(f64) * 9) >> 10, f46 = (player f3EA - pos.y) / ((func_80030254(rec,
 * player) + 0x24) / 36), f48 = (u32)(-rcos(f64) * 9) >> 10, f4C, f4E, f50 = 0. Case 1: f08 = 2,
 * f0B = 0x3C, f09, state, f0E = 0, f44 = 0x200, f46, f48, f4C, f4E, f50, f54, f58 = 0, f56 =
 * (u16)f64. Case 2: f08 = 3, f0B = 0x3C, f09, state, f0E = 0, f46, f48, f4C, f4E, f50, f54, f58 =
 * 0, f44 = (s32)((u32)(u8)f0C << 24) >> 20, f56 = (u16)f64. After the switch: when
 * func_80049C24(rec) != 0, func_800318D8(rec); then f9C = 0 and func_8001A050(0x1AF, &pos). */
void func_80110970(StgRec *rec) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    rec->f88 = 0x3D08000E;
    rec->f8C = 0x2C808080;
    rec->f10 = 0;
    rec->f78 = 0;
    rec->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)rec + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)rec + 0x26); /* PS1-layout */
    rec->pos.x = x;
    *(u16 *)((u8 *)rec + 0x90) = x; /* PS1-layout */
    rec->pos.y = y;
    *(u16 *)((u8 *)rec + 0x92) = y; /* PS1-layout */
    rec->pos.z = z;
    *(u16 *)((u8 *)rec + 0x94) = z; /* PS1-layout */
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    mode = rec->f03;
    *((u8 *)rec + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)rec + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f0D = 0x14;
    *(u16 *)((u8 *)rec + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)rec + 0x98) = 0x30; /* PS1-layout */
        rec->f8C = 0x2C8080FF;
        rec->f0D = 0x28;
        /* fallthrough */
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0x78;
        rec->f0E = 0;
        rec->f44 = (u32)(-rsin(rec->f64) * 9) >> 10;
        rec->f46 = (pl->f3EA - rec->pos.y) / ((func_80030254((u8 *)rec, (StgRec *)pl) + 0x24) / 36);
        rec->f48 = (u32)(-rcos(rec->f64) * 9) >> 10;
        rec->f4C = 0;
        rec->f4E = 0;
        rec->f50 = 0;
        break;
    case 1:
        rec->f08 = 2;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->f44 = 0x200;
        rec->f46 = 0;
        rec->f48 = 0;
        rec->f4C = 0;
        rec->f4E = 0;
        rec->f50 = 0;
        rec->f54 = 0;
        rec->f58 = 0;
        rec->f56 = (u16)rec->f64;
        break;
    case 2:
        rec->f08 = 3;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->f46 = 0;
        rec->f48 = 0;
        rec->f4C = 0;
        rec->f4E = 0;
        rec->f50 = 0;
        rec->f54 = 0;
        rec->f58 = 0;
        rec->f44 = (s32)((u32)(u8)rec->f0C << 24) >> 20;
        rec->f56 = (u16)rec->f64;
        break;
    }
    if (func_80049C24((u8 *)rec) != 0) {
        func_800318D8((u8 *)rec);
    }
    rec->f9C = 0;
    func_8001A050(0x1AF, &rec->pos);
}

extern u8 D_80115E88[];
extern u8 D_80115E89[];
/* The step of a moving object: keeps the previous fix and pos, counts f0B down and ends the object at 0
 * (func_800318D8); otherwise cycles the phase byte 0,2,4,6 (two lookup bytes at +0x96/+0x97, a counter at
 * +0x9A), moves by the velocity and runs func_80030150. Every second frame it drops a kind-1 effect at the
 * previous position. When func_80049C24 reports a hit or bit 25 of +0x9C is set it sets f08 = 4 and
 * +0x96/+0x97 = 0/0x40; otherwise, with bit 0 of f00, it adds a near-object entry (func_800341BC).
 * The same function as st09's func_80113D08 (identical asm: tools/families.py). */
void func_80110C3C(StgRec *rec) {
    StgFx *trail; /* the trail effect (kind 1) dropped every second frame */
    s32 step; /* the next phase of the 0,2,4,6 cycle */

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        func_800318D8((u8 *)rec);
    } else {
        if (rec->state == 6) {
            step = 0;
        } else {
            step = rec->state + 2;
        }
        rec->state = step;
        *((u8 *)rec + 0x96) = D_80115E88[(u8)step]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80115E89[rec->state]; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x9A) = (*(u16 *)((u8 *)rec + 0x9A) + 8) & 0x3F; /* PS1-layout */
        ((StgMove *)rec)->fix.x += (u32)(rec->f44 + rec->f4C) << 16;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->f46 << 16;
        ((StgMove *)rec)->fix.z += (u32)(rec->f48 + rec->f50) << 16;
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if (*(s8 *)&rec->f0E == 0 || (--*(s8 *)&rec->f0E, *(s8 *)&rec->f0E == 0)) { /* NEEDED: `rec->f0E` is read again at each of its 3 uses, as the original does: a local for it changes 4 differing lines */
            trail = (StgFx *)func_80031618();
            if (trail != 0) {
                trail->kind = 1;
                trail->f2 = 0xF;
                trail->f3 = 4;
                trail->f0C = 0;
                trail->f1C = *(u16 *)((u8 *)rec + 0x90); /* PS1-layout */
                trail->f1E = *(u16 *)((u8 *)rec + 0x92); /* PS1-layout */
                trail->f20 = *(u16 *)((u8 *)rec + 0x94); /* PS1-layout */
                rec->f0E = 2;
            }
        }
        *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        *((u8 *)rec + 0x96) = 0; /* PS1-layout */
        *((u8 *)rec + 0x97) = 0x40; /* PS1-layout */
    } else if (rec->f00 & 1) {
        func_800341BC((u8 *)&rec->pos, *(u16 *)((u8 *)rec + 0x98) /* PS1-layout */ + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}


/* fix2 = fix, pos2 = pos, f0B -= 1. When f0B == 0: func_800318D8(rec). Else: state = 0 when it
 * was 6, else state + 2; the bytes at +0x96 and +0x97 = D_80115E88[state] and D_80115E89[state];
 * the halfword at +0x9A = (itself + 8) & 0x3F; func_8002FEA4(rec, f44, f46, f48); when (s8)f0E
 * == 0, or when f0E - 1 (stored back) is then 0: fx = func_80031618(), and when it is not NULL:
 * kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = the halfwords at +0x90, +0x92, +0x94, and
 * f0E = 2. Still in that else: the halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y, pos.z. Then,
 * in both cases: when func_80049C24(rec) != 0 or f9C has mask 0x02000000: f08 = 4, the byte at
 * +0x96 = 0, +0x97 = 0x40; else when f00 has mask 0x01: func_800341BC(&pos, halfword at +0x98 +
 * 0x10, 0, 0xA000, f01, rec + 0x9C, f0D | 0x08000000, 0, 0x80). Last, f9C = 0. */
void func_80110E98(StgRec *rec) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (rec->f0B == 0) {
        func_800318D8((u8 *)rec);
    } else {
        v = rec->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        rec->state = n;
        *(u8 *)((u8 *)rec + 0x96) /* PS1-layout */ = D_80115E88[rec->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        *(u8 *)((u8 *)rec + 0x97) /* PS1-layout */ = D_80115E89[rec->state];
        *(u16 *)((u8 *)rec + 0x9A) /* PS1-layout */ = (*(u16 *)((u8 *)rec + 0x9A) /* PS1-layout */ + 8) & 0x3F;
        func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E = *(s8 *)&rec->f0E - 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)&rec->f90;
                fx->f1E = *(u16 *)((u8 *)rec + 0x92) /* PS1-layout */;
                fx->f20 = *(u16 *)&rec->f94;
                rec->f0E = 2;
            }
        }
        *(u16 *)&rec->f90 = rec->pos.x;
        *(u16 *)((u8 *)rec + 0x92) /* PS1-layout */ = rec->pos.y;
        *(u16 *)&rec->f94 = rec->pos.z;
    }
    if (func_80049C24((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        *(u8 *)((u8 *)rec + 0x96) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)rec + 0x97) /* PS1-layout */ = 0x40;
    } else if (rec->f00 & 1) {
        func_800341BC((u8 *)&rec->pos, *(u16 *)&rec->f98 + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* fix2 = fix, pos2 = pos, f0B -= 1. When f0B == 0: func_800318D8(rec). Else: state = 0 when it
 * was 6, else state + 2; the bytes at +0x96 and +0x97 = D_80115E88[state] and D_80115E89[state];
 * the halfword at +0x9A = (itself + 8) & 0x3F; func_8002FEA4(rec, f44, f46, f48); when (s8)f0E
 * == 0, or when f0E - 1 (stored back) is then 0: fx = func_80031618(), and when it is not NULL:
 * kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = the halfwords at +0x90, +0x92, +0x94, and
 * f0E = 2. Still in that else: the halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y, pos.z. Then,
 * in both cases: when func_80049C24(rec) != 0 or f9C has mask 0x02000000: f08 = 4, the byte at
 * +0x96 = 0, +0x97 = 0x40; else when f00 has mask 0x01: func_800341BC(&pos, halfword at +0x98 +
 * 0x10, 0, 0xA000, f01, rec + 0x9C, f0D | 0x08000000, 0, 0x80). Last, f9C = 0. */
void func_801110B0(StgRec *rec) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (rec->f0B == 0) {
        func_800318D8((u8 *)rec);
    } else {
        v = rec->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        rec->state = n;
        *(u8 *)((u8 *)rec + 0x96) /* PS1-layout */ = D_80115E88[rec->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        *(u8 *)((u8 *)rec + 0x97) /* PS1-layout */ = D_80115E89[rec->state];
        *(u16 *)((u8 *)rec + 0x9A) /* PS1-layout */ = (*(u16 *)((u8 *)rec + 0x9A) /* PS1-layout */ + 8) & 0x3F;
        func_8002FEA4((u8 *)rec, rec->f44, rec->f46, rec->f48);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E = *(s8 *)&rec->f0E - 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)&rec->f90;
                fx->f1E = *(u16 *)((u8 *)rec + 0x92) /* PS1-layout */;
                fx->f20 = *(u16 *)&rec->f94;
                rec->f0E = 2;
            }
        }
        *(u16 *)&rec->f90 = rec->pos.x;
        *(u16 *)((u8 *)rec + 0x92) /* PS1-layout */ = rec->pos.y;
        *(u16 *)&rec->f94 = rec->pos.z;
    }
    if (func_80049C24((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        *(u8 *)((u8 *)rec + 0x96) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)rec + 0x97) /* PS1-layout */ = 0x40;
    } else if (rec->f00 & 1) {
        func_800341BC((u8 *)&rec->pos, *(u16 *)&rec->f98 + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801112C8(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Returns func_8003648C(record_bytes + 0xCC, record_bytes) != 0. */
s32 func_801112E8(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(record_bytes + 0xCC, record_bytes) != 0;
}

/* Returns func_8003648C(record_bytes + 0xCC, record_bytes) == 0. */
s32 func_8011130C(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(record_bytes + 0xCC, record_bytes) == 0;
}

extern u8 D_80115E90[];
void func_80036478(u8 *, u8, u32);
/* Initialise the object's animation and motion, then clamp its height against func_80048E6C.
 * Seed the two phases, set the vertical offset and limit, and advance f08.
 * The same function as st03 func_80112348 (identical asm, F303). */
void func_80111330(StgRec *rec) {
    s32 ground_height;
    StgSubCC *sub;

    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, 0);
    rec->f78 = PS1_A(D_80115E90);
    rec->f74 = 1;
    rec->f0C = 0;
    rec->f44 = 0;
    rec->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout; small Q5 (2026-11-11): one pass plus the f16 store. */
    rec->fB4 = 0x808080;
    rec->fE4 = 0x02000000;
    func_80036478((u8 *)sub, 1, -0x60);
    rec->fEC = 0;
    rec->fE8 = 0;
    rec->fDC = rand() & 0xFFF;
    ground_height = func_80048E6C((u8 *)rec);
    rec->fDE = ground_height;
    if ((s16)ground_height - 0x82 < rec->pos.y) { /* NEEDED: signed return halfword (sll/sra 16); removing (s16): 13 lines, 256 -> 244 B. */
        rec->pos.y = ground_height - 0x82;
        rec->fE0 = 0x82;
    } else {
        rec->fE0 = rec->pos.y - ground_height;
    }
    sub->f16 = -0x82;
    rec->f08++;
}

s32 func_801112E8(u8 *arg0);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; func_8002FFC4 moves the object and, while func_8004B414 reports no hit, the height func_80048E6C returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and func_80030150 rounds the position.
 * The same function as st0e's func_80106F9C (identical asm: tools/families.py). */
void func_80111430(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (func_801112E8((u8 *)r) != 0) {
        r->f09 = 1;
        r->f46 = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->f44 -= 5;
    if (r->f44 < 0) {
        r->f44 = 0;
    }
    func_8002FFC4((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->f44, 0, 0);
    if (func_8004B414((u8 *)r) == 0) {
        h = func_80048E6C((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 func_8004AE88(u16 *angle, s32 flags);
/* Updates vertical oscillation and speed, turns toward the player and
 * advances position. Ground-height checks adjust the base height; collisions
 * adjust heading through func_8004AE88. The object identity is unknown. */
/* The same function in st03 (func_801125F8), st05 (func_8012478C), st0e (func_8010714C), st1a (func_80120950) is in other files (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void func_801115E0(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 ground_height; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 height_delta; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 hit;
    s32 vertical_step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (func_8011130C((u8 *)rec) != 0) {
        rec->f09 = 0;
    }
    rec->fDC += 0x22;
    rec->f20 = (u32)(rec->fDE + rec->fE0) << 16;
    vertical_step = 5;
    if ((s32)((u32)pl->fix.y - rec->f20) < 0) {
        vertical_step = -5;
    }
    rec->f46 = rec->f46 + vertical_step;
    if (rec->f46 >= 0 ? rec->f46 > 0xA0 : -rec->f46 > 0xA0) {
        if (rec->f46 > 0) {
            rec->f46 = 0xA0;
        } else {
            rec->f46 = -0xA0;
        }
    }
    sub->f14 += rec->f46 >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        rec->f46 = 0;
    }
    rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    rec->f20 += (u32)(rsin(sub->f10) * 0x190);
    rec->f56 = (rec->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)rec)->fix.x >> 16;
    here.vy = ((StgMove *)rec)->fix.y >> 16;
    here.vz = ((StgMove *)rec)->fix.z >> 16;
    rec->f66 = (rec->f66 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f66, 0x20)) & 0xFFF;
    rec->f44 += 5;
    if (rec->f44 > 0xA0) {
        rec->f44 = 0xA0;
    }
    func_8002FFC4((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f66, rec->f44, 0, 0);
    hit = func_8004B414((u8 *)rec);
    if (hit == 0) {
        ground_height = func_80048E6C((u8 *)rec);
        if ((s16)ground_height != sub->f12) {
            height_delta = ground_height - sub->f12;
            if (height_delta >= 0 ? height_delta >= 0xB : -height_delta >= 0xB) {
                if (height_delta >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = ground_height;
            }
            rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            rec->f20 += (u32)(rsin(sub->f10) * 0x190);
            func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        }
    } else {
        func_8004AE88((u16 *)&rec->f66, hit);
    }
}

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (func_8002FFC4). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and func_80047148 is told of r and its position. func_8004B414 runs on r every frame.
 * The same function as st03's func_801128FC (identical asm: tools/families.py). */
void func_801118E4(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->f54 = r->f54 + 0x190;
        func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x42;
            fx->f38 = r->pos;
        }
        r->f08 = 2;
        func_80047148(r, &r->pos);
    }
    func_8004B414((u8 *)r);
}

s32 func_8001E83C(s32 x0, s32 z0, s32 x1, s32 z1);
extern u32 D_80115E9C[];

/* When fE8 != 0: with mask 0x20000000 in fE8: f0C = 1, f09 = 2, f66 = func_8001E83C(0, 0,
 * (s16)fF0, (s16)fF4); when fE8 has mask 0x02000000: f09 = 2; when fE8 has mask 0x08000000 and any
 * of mask 0x00FFFFFF: f09 = 2. Then, always: D_80115E9C[f09](rec), func_800341BC(rec + 0x14, 0x20,
 * 0, 0x8000, f01, rec + 0xCC + 0x1C, 0x04080000, 0x800000, 0), and the word at rec + 0xCC + 0x1C =
 * 0. */
void func_801119D0(StgRec *rec) {
    u32 flags;
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout */

    flags = rec->fE8;
    if (flags != 0) {
        if (flags & 0x20000000) {
            rec->f0C = 1;
            rec->f09 = 2;
            rec->f66 = func_8001E83C(0, 0, *(s16 *)&rec->fF0, *(s16 *)&rec->fF4);
        }
        if (rec->fE8 & 0x02000000) {
            rec->f09 = 2;
        }
        flags = rec->fE8;
        if ((flags & 0x08000000) && (flags & 0x00FFFFFF)) {
            rec->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_80115E9C[rec->f09])(rec);
    func_800341BC((u8 *)rec + 0x14 /* PS1-layout */, 0x20, 0, 0x8000, rec->f01, (u8 *)sub + 0x1C /* PS1-layout */, 0x04080000, 0x800000, 0);
    sub->f1C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80111AE0(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

void func_8002CA10(void *, s32, s32, s32);
extern u32 D_80115EA8[];

/* pos2 = pos, fix2 = fix, rot2 = rot; calls D_80115EA8[f08](rec); the StgPos at +0xAC = pos. v =
 * the s16 at +0xE6. The matrix at +0x8C is set to the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0,
 * 0; the words at +0x100, +0xFC, +0xF8 = v; ScaleMatrix(matrix, VECTOR at +0xF8). A local matrix
 * is set the same way, RotMatrix(rot at +0x54, &local), MulMatrix(matrix, &local). When f00 has
 * mask 0x02: func_8002CA10(rec + 0xAC, 0x30, 0x200, (s16)f56). */
void func_80111B00(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgMove *m = (StgMove *)h;
    MATRIX *mat;
    MATRIX ident;
    s32 v;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, D_80115EA8[r->f08])(r);
    *(StgPos *)((u8 *)r + 0xAC) /* PS1-layout */ = m->pos;
    mat = (MATRIX *)((u8 *)r + 0x8C) /* PS1-layout */;
    v = *(s16 *)((u8 *)r + 0xE6) /* PS1-layout */;
    /* matching form: the matrix is initialized word by word (ordinary typed halfword stores change the codegen) */
    *(s32 *)((u8 *)r + 0x8C) /* PS1-layout */ = 0x1000;
    *(s32 *)((u8 *)r + 0x90) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0x94) /* PS1-layout */ = 0x1000;
    *(s32 *)((u8 *)r + 0x98) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0x9C) /* PS1-layout */ = 0x1000;
    *(s32 *)((u8 *)r + 0xA0) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0xA4) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0xA8) /* PS1-layout */ = 0;
    /* matching form: the scale is stored z, y, x (forward order changes two lines) */
    *(s32 *)((u8 *)r + 0x100) /* PS1-layout */ = v;
    *(s32 *)((u8 *)r + 0xFC) /* PS1-layout */ = v;
    *(s32 *)((u8 *)r + 0xF8) /* PS1-layout */ = v;
    ScaleMatrix(mat, (VECTOR *)((u8 *)r + 0xF8) /* PS1-layout */);
    /* matching form: the identity matrix is initialized word by word (ordinary typed halfword stores change the codegen) */
    *(s32 *)((u8 *)&ident + 0x00) = 0x1000;
    *(s32 *)((u8 *)&ident + 0x04) = 0;
    *(s32 *)((u8 *)&ident + 0x08) = 0x1000;
    *(s32 *)((u8 *)&ident + 0x0C) = 0;
    *(s32 *)((u8 *)&ident + 0x10) = 0x1000;
    *(s32 *)((u8 *)&ident + 0x14) = 0;
    *(s32 *)((u8 *)&ident + 0x18) = 0;
    *(s32 *)((u8 *)&ident + 0x1C) = 0;
    RotMatrix((SVECTOR *)((u8 *)r + 0x54) /* PS1-layout */, &ident);
    MulMatrix(mat, &ident);
    if (r->f00 & 2) {
        func_8002CA10((u8 *)r + 0xAC /* PS1-layout */, 0x30, 0x200, (s16)r->f56);
    }
}

extern u32 D_80115EC0[];

/* pos2 = pos, fix2 = fix, rot2 = rot; calls D_80115EC0[f08](rec). When f00 has mask 0x02:
 * func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_80111C7C(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, D_80115EC0[rec->f08])(rec);
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
}

extern u8 D_80115EB4[];

/* f54 = 0, f56 = 0x800, f58 = 0, f00 |= 0x06; the StgPos at +0xAC = pos. RotMatrix(rot at +0x54,
 * matrix at +0x8C), then ScaleMatrix with scale (0x200, 0x200, 0x200). fB4 = 0x808080;
 * func_8002F9C4(rec, &f03); f78 = 0, f10 = the address of D_80115EB4, f08 += 1. */
void func_80111D48(StgRec *r) {
    VECTOR scale;
    MATRIX *mat;

    mat = (MATRIX *)((u8 *)r + 0x8C) /* PS1-layout */;
    r->f54 = 0;
    r->f56 = 0x800;
    r->f58 = 0;
    r->f00 |= 6;
    *(StgPos *)((u8 *)r + 0xAC) /* PS1-layout */ = r->pos;
    RotMatrix((SVECTOR *)((u8 *)r + 0x54) /* PS1-layout */, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    r->fB4 = 0x808080;
    func_8002F9C4((u8 *)r, &r->f03);
    r->f78 = 0;
    r->f10 = PS1_A(D_80115EB4);
    r->f08 = r->f08 + 1;
}

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_800B5334;

/* When D_800B5334 equals the address of rec and Sce_flag_test(0x635) is 0: func_8001DA8C(0x635),
 * the byte at +9 = 0, the byte at +8 += 1. Always, last: func_80051B68(rec, 1, -1, 0). */
void func_80111E10(StgRec *rec) {
    u8 *record_bytes = (u8 *)rec;

    if (D_800B5334 == PS1_A(record_bytes)) {
        if (Sce_flag_test(0x635) == 0) {
            func_8001DA8C(0x635);
            record_bytes[9] = 0; /* PS1-layout */
            record_bytes[8] = (record_bytes[8] + 1); /* PS1-layout */
        }
    }
    func_80051B68(record_bytes, 1, -1, 0);
}

s32 Camera_move_end_scene_restore(void);
u32 func_8003A13C(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_80063BC8(s32, s32, s32, s32);
extern s8 D_800987B0[];

/* Switch on f09, with pl = D_800B51B0. Case 0: when func_80042238(pl) != 0, pl->kind = 3, pl->f09
 * = 0, the word at pl+0xC = 0, func_80063BC8(address of pos, 2, 0, 0xA), D_800B5334 = 0 and f09 +=
 * 1; nothing happens otherwise. Case 1: pl->f448 = 0x30, f09 += 1. Case 2: when D_800987B0[0] ==
 * 0, Camera_move_end_scene_restore() and f09 += 1. Case 3: when func_8003A13C() == 0,
 * func_80042314(pl), pl->f00 |= 0x02, f08 = 1, f09 = 0. */
void func_80111E7C(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: word over bytes 0x0C..0x0F */
            func_80063BC8((s32)PS1_A(&rec->pos), 2, 0, 0xA);
            D_800B5334 = 0;
            rec->f09 = rec->f09 + 1;
            return;
        }
        return;
    case 1:
        pl->f448 = 0x30;
        rec->f09 = rec->f09 + 1;
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            rec->f09 = rec->f09 + 1;
            return;
        }
        break;
    case 3:
        if (func_8003A13C() == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            rec->f08 = 1;
            rec->f09 = 0;
        }
        break;
    }
}

extern u32 D_80115ED8[];

/* Runs the state handler of a stage record: calls the function that the table D_80115ED8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80111FB8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115ED8[obj->f08])(obj);
}

extern u8 D_80115ECC[];
void func_801123AC(StgRec *arg0);

/*
 * Start-up step of an st14 effect record: points the record's table pointer (f78) at D_80115ECC, clears the words at +0xBC..+0xCC, sets bits 1 and 2 (mask 0x6) of f00,
 * builds the record's rotation matrix (at +0x8C) from its heading (f64 turned by 0x400, f66) and scales it (0x100, 0x200, 0x100). The record is moved 25 units
 * along its heading (f66) by the velocity f44/f46/f48, the new position is saved in fAC/fAE/fB0 and in the fixed-point copy (f1C..f24), the position
 * is copied to the second slot (StgMove fix2/pos2), then func_8002F9C4 and func_801123AC are called and the step advances (f08 + 1, f0F cleared).
 * Argument: the record. No return value. The effect's owner is not known, so the name stays.
 */
void func_80111FF4(StgRec *rec) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *matrix;

    rec->f78 = PS1_A(D_80115ECC);
    matrix = (MATRIX *)((u8 *)rec + 0x8C) /* PS1-layout */;
    *(s32 *)((u8 *)rec + 0xBC) /* PS1-layout */ = 0;
    rec->fC0 = 0;
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) /* PS1-layout */ = 0;
    rec->f00 |= 6;
    rot.vx = (rec->f64 + 0x400) & 0xFFF;
    rot.vy = rec->f66 & 0xFFF;
    rot.vz = 0;
    RotMatrixYXZ(&rot, matrix);
    scale.vz = 0x100;
    scale.vx = 0x100;
    scale.vy = 0x200;
    ScaleMatrix(matrix, &scale);
    rec->f44 = (u32)(-rsin(rec->f66) * 25) >> 11;
    rec->f46 = 0;
    rec->f48 = (u32)(-rcos(rec->f66) * 25) >> 11;
    rec->pos.x += rec->f44;
    rec->pos.y += rec->f46;
    rec->pos.z += rec->f48;
    rec->f4C = 0;
    rec->f4E = 0;
    rec->f50 = 0;
    *(s16 *)((u8 *)rec + 0xAC) = rec->pos.x; /* PS1-layout */
    /* kept as written: reread `rec->pos.x/y/z` x2 cached in a local changes 23-31 lines (476 -> 472 B) */
    rec->fAE = rec->pos.y;
    rec->fB0 = rec->pos.z;
    rec->f1C = (u32)rec->pos.x << 16;
    rec->f20 = (u32)rec->pos.y << 16;
    rec->f24 = (u32)rec->pos.z << 16;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->fB4 = 0x2808080;
    func_8002F9C4((u8 *)rec, 0);
    func_801123AC(rec);
    rec->f08 = rec->f08 + 1;
    rec->f0F = 0;
}

/* Per frame: when func_80037694(rec, 0) != 0, or f0F + 1 (stored back into f0F; compared as s8) ==
 * 0x40, func_800318D8(rec) and return. Otherwise n = (s8)f0F: fB4 = 0x02808080 when n < 0x30, else
 * with c = (-0x80 - (n - 0x30) * 8) & 0xFF, fB4 = 0x02000000 + (c << 16) + (c << 8) + c. rot =
 * ((f64 + 0x400) & 0xFFF, f66 & 0xFFF, 0) goes through RotMatrixYXZ into the matrix at +0x8C;
 * ScaleMatrix with scale (s, 0x200, s), s = (n << 5) + 0x200. fix2 = fix, pos2 = pos; f1C, f20,
 * f24 += (s32)f44, f46, f48 << 16. pos = the halfwords at +0x1E, +0x22, +0x26 (zero-extended),
 * also stored to the halfwords at +0xAC, +0xAE, +0xB0. When (s8)f0F < 0x3C: func_801123AC(rec). */
void func_801121D0(StgRec *r) {
    SVECTOR rot;
    VECTOR scale;
    s32 s;
    u32 c;
    MATRIX *m;
    u8 *q = (u8 *)r + 0x88; /* PS1-layout; the sub-record the position is also copied into (the original keeps its address in a register) */
    u8 n;

    if (func_80037694((u8 *)r, 0) != 0 || (n = r->f0F + 1, r->f0F = n, (s8)n == 0x40)) {
        func_800318D8((u8 *)r);
        return;
    }
    if ((s8)n < 0x30) {
        r->fB4 = 0x02808080;
    } else {
        c = (-0x80 - (((s8)n - 0x30) * 8)) & 0xFF;
        r->fB4 = 0x02000000 + (c << 16) + (c << 8) + c; /* the sum in this order keeps the original's register use */
    }
    m = (MATRIX *)((u8 *)r + 0x8C) /* PS1-layout */;
    rot.vx = (r->f64 + 0x400) & 0xFFF;
    rot.vy = r->f66 & 0xFFF;
    rot.vz = 0; /* stores in this order match */
    RotMatrixYXZ(&rot, m);
    s = ((u32)(s32)(s8)r->f0F << 5) + 0x200;
    scale.vy = 0x200;
    scale.vz = s;
    scale.vx = s;
    ScaleMatrix(m, &scale);
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f1C += (u32)(s32)r->f44 << 16;
    r->f20 += (u32)(s32)r->f46 << 16;
    r->f24 += (u32)(s32)r->f48 << 16;
    r->pos.x = *(u16 *)((u8 *)r + 0x1E) /* PS1-layout */;
    *(u16 *)(q + 0x24) = r->pos.x; /* PS1-layout */
    r->pos.y = *(u16 *)((u8 *)r + 0x22) /* PS1-layout */;
    *(u16 *)(q + 0x26) = r->pos.y; /* PS1-layout */
    r->pos.z = *(u16 *)((u8 *)r + 0x26) /* PS1-layout */;
    *(u16 *)(q + 0x28) = r->pos.z; /* PS1-layout */
    if ((s8)r->f0F < 0x3C) {
        func_801123AC(r);
    }
}


/* func_800341BC(&pos, (s8)f0F * 3 + 0x40, 0, 0xA000, f01, arg0 + 0xBC, 0x08000020, 0, 0x80); then
 * the words at +0xBC, +0xC0, +0xC4, +0xC8 = 0. */
void func_801123AC(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, (*(s8 *)((u8 *)arg0 + 0xF) /* PS1-layout */ * 3) + 0x40, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, 0x08000020, 0, 0x80);
    *(s32 *)&arg0->fBC = 0;
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(s32 *)((u8 *)arg0 + 0xC8) /* PS1-layout */ = 0;
}

extern u32 D_801161A8[];

/* Runs the state handler of a stage record: calls the function that the table D_801161A8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112428(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801161A8[obj->f08])(obj);
}

extern u32 D_80116098[]; /* the animation scripts' addresses, indexed by the script number */
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_8011275C(StgAnim *a);

/* script = D_80116098[script number at +3]; entry = script = that address. entry_ticks = the
 * duration byte of that first entry, ticks_shown = 0, cur_image = D_800AD168 + (first entry's
 * little-endian frame index) * 2. When func_8011275C(rec) != 0: func_800319F4(rec). f08 = 1 either
 * way. */
void Stg_anim_start(StgRec *rec) {
    StgAnimCmd *c;
    u32 script = D_80116098[((StgAnim *)rec)->script_id];

    ((StgAnim *)rec)->entry = script;
    ((StgAnim *)rec)->script = script;
    /* entry_ticks before ticks_shown and the reads of entry/script after the stores: the order that matches (the stores are re-read, not forwarded) */
    ((StgAnim *)rec)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)rec)->entry)->dur;
    ((StgAnim *)rec)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)rec)->script);
    ((StgAnim *)rec)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (func_8011275C((StgAnim *)rec) != 0) {
        func_800319F4((u8 *)rec);
    }
    ((StgAnim *)rec)->f08 = 1;
}

void Stg_anim_palette_step(StgRec *);
/* f0D += 1; when f0C < (s8)f0D and func_8011275C(rec) != 0: func_800319F4(rec). Then, always,
 * Stg_anim_palette_step(rec). */
void func_80112500(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (func_8011275C((StgAnim *)rec)) {
            func_800319F4((u8 *)rec);
        }
    }
    Stg_anim_palette_step(rec);
}

extern u16 D_80116104[]; /* the table of 3 halfwords per entry (start, count, mode): the data is still split in three symbols here, one per column */
extern u16 D_80116106[];
extern u16 D_80116108[];
void func_800176DC(void *src, void *dst, s32 blocks);

/* kind = f03 indexes the table of 3 halfwords (start, count, mode: D_80116104, D_80116106,
 * D_80116108). When the mode is nonzero: for i < count, the 5-bit R, G, B channels of the u16 a =
 * src[i] (src = the address in the word at +0x14) and b = other[i] (the address in the word at
 * +0x18) are blended as ca + ((cb - ca) * f0D) / f0C, and the halfword at D_800AD168 + (start + i)
 * * 2 is stored with the result, ORed with ~0x7FFF (so mask 0x8000 is set in the stored halfword).
 * When the mode is 0: only when f0D == 0, func_800176DC(the address in the word at +0x14,
 * D_800AD168 + start * 2, count / 16). */
void Stg_anim_palette_step(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 unused_frame[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
    s32 i;
    s32 idx;
    s32 start;
    s32 count;
    s32 t;
    s32 d;
    s32 a;
    s32 b;
    s32 ra;
    s32 ga;
    s32 ba;
    s32 r;
    s32 g;
    s32 bl;
    s32 kind;

    kind = rec->f03;
    start = D_80116104[kind * 3];
    count = D_80116106[kind * 3];
    if (D_80116108[kind * 3] != 0) {
        i = 0;
        if (count != 0) {
            do {
                t = rec->f0D; /* kept as written: reread `rec->f0D` x2 cached in a local changes 43 lines (500 -> 496 B) */
                a = PS1_P(u16, *(u32 *)&rec->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&rec->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = rec->f0C;
                ga = (a & 0x3E0) >> 5;
                ba = (a & 0x7C00) >> 10;
                r = ra + ((((b & 0x1F) - ra) * t) / d);
                g = ga + ((((b & 0x3E0) >> 5) - ga) * t) / d;
                bl = ba + ((((b & 0x7C00) >> 10) - ba) * t) / d;
                idx = start + i;
                i++;
                *(u16 *)((idx * 2) + D_800AD168) = r | (((s32)((u32)g << 5)) /* unsigned operand for the shift; the outer s32 keeps the signed OR's code, a bare (u32)g << 5 changes it */ | ~0x7FFF) | ((u32)bl << 10);
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            func_800176DC(PS1_P(u8, *(u32 *)&rec->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

/* Steps the animation script (StgAnim view): c = the entry; prev_image = cur_image. When the
 * entry's ctl byte is >= 0: entry += 4. When ctl < 0 and != -1: entry = script + (ctl & 0x7F) * 4.
 * When ctl == -1 and entry_ticks == ticks_shown: return -1 with nothing else changed; when ctl ==
 * -1 otherwise the same entry is reloaded. Then entry_ticks = the new entry's duration byte,
 * ticks_shown = 0, cur_image = D_800AD168 + (frame index lo + (hi << 8)) * 2; returns 0. */
s32 func_8011275C(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_801161EC[];

/* Runs the state handler of a stage record: calls the function that the table D_801161EC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112810(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801161EC[obj->f08])(obj);
}

/* f09 = 0, state = 0, f0B = 0, f08 += 1. */
void func_8011284C(StgRec *rec) {
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f08++;
}

/* One 12-byte scroll configuration row. */
typedef struct {
    s16 x0, y0, x1, y1;
    u8 step, pad;
    u16 flag;
} St14ScrollRow;
PS1_LAYOUT(St14ScrollRow, 12);
typedef struct { u8 pad[0x88]; u32 ot; } St14ScrollDB;
PS1_LAYOUT(St14ScrollDB, 0x8c);
extern St14ScrollRow D_801161B0[];
extern u32 D_80098934[];

/* Texture scroll step: copy of st09 func_801174E0 (see there); functest st14_func_80112868 runs all four. */
void func_80112868(StgRec *rec) {
    s32 row_index = rec->f03;
    s32 phase = rec->state;
    u32 *ot;
    DR_MOVE *move;
    RECT rect;
    if (!Sce_flag_test(D_801161B0[row_index].flag)) return;
    if ((s8)rec->f0C != 2) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = D_801161B0[row_index].x0; rect.y = D_801161B0[row_index].y0 + phase; rect.w = 16; rect.h = 64 - phase;
        SetDrawMove(move, &rect, D_801161B0[row_index].x0, D_801161B0[row_index].y0 - 64);
        ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = D_801161B0[row_index].y0; rect.h = phase;
            SetDrawMove(move, &rect, D_801161B0[row_index].x0, D_801161B0[row_index].y0 - phase);
            ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    phase >>= 1;
    if ((s8)rec->f0C != 1) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = D_801161B0[row_index].x1; rect.y = D_801161B0[row_index].y1 + phase; rect.w = 8; rect.h = 32 - phase;
        SetDrawMove(move, &rect, D_801161B0[row_index].x1, D_801161B0[row_index].y1 - 32);
        ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = D_801161B0[row_index].y1; rect.h = phase;
            SetDrawMove(move, &rect, D_801161B0[row_index].x1, D_801161B0[row_index].y1 - phase);
            ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    if (rec->f0B) rec->state = (rec->state + D_801161B0[row_index].step) & 0x3f;
    else rec->state = (rec->state - D_801161B0[row_index].step) & 0x3f;
}

extern u32 D_801161F4[];

/* Calls D_801161F4[f08](rec). */
void func_80112C00(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, D_801161F4[rec->f08])(rec);
}

extern u32 D_800C1C84[];
/* When Sce_flag_test(0x5E) == 0: the halfword at D_800C1C84 |= 0x03 when any of flags 0x531,
 * 0x532, 0x533 is set, |= 0x18 when flag 0x5D is set, |= 0x04 when 0x6E is set, |= 0x40 when 0x41
 * is set. Otherwise that halfword = 0x6F. Then when it equals 0x6F: f08 = 2 and return; else f0D =
 * 0, f08 = 1, f09 = 0, state = 0, f0B = 0. */
void func_80112C3C(StgRec *r) {
    if (Sce_flag_test(0x5E) == 0) {
        if ((Sce_flag_test(0x531) != 0) || (Sce_flag_test(0x532) != 0) || (Sce_flag_test(0x533) != 0)) {
            *(u16 *)D_800C1C84 /* PS1-layout */ |= 3;
        }
        if (Sce_flag_test(0x5D) != 0) {
            *(u16 *)D_800C1C84 /* PS1-layout */ |= 0x18;
        }
        if (Sce_flag_test(0x6E) != 0) {
            *(u16 *)D_800C1C84 /* PS1-layout */ |= 4;
        }
        if (Sce_flag_test(0x41) != 0) {
            *(u16 *)D_800C1C84 /* PS1-layout */ |= 0x40;
        }
    } else {
        *(u16 *)D_800C1C84 /* PS1-layout */ = 0x6F;
    }
    if (*(u16 *)D_800C1C84 /* PS1-layout */ == 0x6F) {
        r->f08 = 2;
        return;
    }
    r->f0D = 0;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f0B = 0;
}

extern u32 D_80116200[];

/* Runs the state handler of a stage record: calls the function that the table D_80116200 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80112D70(StgRec *obj) {
    PS1_FN(StgFn, D_80116200[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x24-byte actor pool at D_800A2D08: one call of func_800319F4, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80112DAC(StgRec *rec) {
    func_800319F4((u8 *)rec);
}

extern u32 D_80116208[];
typedef s32 Stg14CheckFn(StgRec *);

/* When the halfword at D_800C1C84 == 0x6F: f08 = 2 and return. Otherwise f0C = -1, pos.x =
 * D_800B51C4[0] >> 9 and pos.z = D_800B51C8[0] >> 9 (signed shifts of the s16 values). Then for
 * i = 0..6: f0C = i; when D_80116208[i](rec) != 0 and mask (1 << f0C) is clear in that halfword
 * at D_800C1C84: f09 = 1, state = 0 and return. */
void func_80112DCC(StgRec *rec) {
    s8 i = 0; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */

    if (*(u16 *)D_800C1C84 /* PS1-layout */ == 0x6F) {
        rec->f08 = 2;
        return;
    }
    rec->f0C = -1;
    ((StgMove *)rec)->pos.x = (s32)((u32)(u16)D_800B51C4[0] << 16) >> 25;
    ((StgMove *)rec)->pos.z = (s32)((u32)(u16)D_800B51C8[0] << 16) >> 25;
    for (; i < 7; i++) {
        rec->f0C = i;
        if (PS1_FN(Stg14CheckFn, D_80116208[i])(rec) != 0 && ((*(u16 *)D_800C1C84 /* PS1-layout */ >> rec->f0C) & 1) == 0) {
            rec->f09 = 1;
            rec->state = 0;
            return;
        }
    }
}

extern u32 D_80098A58;
extern u8 D_80116248[];
extern u8 D_80116224[];
s32 func_80113084(void *, u8 *);

/* Switch on state, with pl = D_800B51B0. Case 0: when D_80098A58 has no mask 0x08000000: pos.x =
 * pl->pos.x >> 9 and pos.z = pl->pos.z >> 9 (signed shifts of the s16 values); then when f0D == 1,
 * f0D = 0 and state += 1; else when func_80113084(rec, &D_80116224[(s8)f0C * 5]) != 0, state += 1;
 * else f09 = 0, state = 0. Case 1: func_80053A08(4, D_80116248[f0C]); when (0x48 >> f0C) & 1,
 * pl->fBD |= 0x40; the halfword at D_800C1C84 |= 1 << f0C; state += 1. Case 2: when D_80098A58 has
 * no mask 0x800000: when (0x48 >> f0C) & 1, pl->fBD &= 0xBF; then f09 = 0, state = 0. */
void func_80112ECC(StgRec *rec) {
    u8 st = rec->state;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (st) {
    case 0:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgMove *)rec)->pos.x = (s32)((u32)(u16)pl->pos.x << 16) >> 25;
            ((StgMove *)rec)->pos.z = (s32)((u32)(u16)pl->pos.z << 16) >> 25;
            if (rec->f0D == 1) {
                rec->f0D = 0;
                rec->state = rec->state + 1;
            } else if (func_80113084(rec, &D_80116224[rec->f0C * 5]) != 0) {
                rec->state = rec->state + 1;
            } else {
                rec->f09 = 0;
                rec->state = 0;
            }
        }
        break;
    case 1:
        func_80053A08(4, D_80116248[rec->f0C]);
        if ((0x48 >> rec->f0C) & 1) {
            pl->fBD |= 0x40;
        }
        *(u16 *)D_800C1C84 /* PS1-layout */ |= (u32)st << rec->f0C;
        rec->state = rec->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            if ((0x48 >> rec->f0C) & 1) {
                pl->fBD &= 0xBF;
            }
            rec->f09 = 0;
            rec->state = 0;
        }
        break;
    }
}

/* The record's cell as the test reads it (PS1-layout): the position halfwords as unsigned values. */
typedef struct {
    u8 pad00[0x14];
    u16 x;      /* 0x14 */
    u8 pad16[2];
    u16 z;      /* 0x18 */
} StgCellObj;
PS1_LAYOUT(StgCellObj, 0x1A);

/* A 5-byte row of the table D_80116224: the box in cells and the entry point it is for (-1: any). */
typedef struct {
    u8 x0, z0, w, h;
    s8 entry;
} StgCellBox;
PS1_LAYOUT(StgCellBox, 5);

/* Whether the record's cell (the low bytes of its position halfwords) lies in the box of a table row. */
s32 func_80113084(void *record, u8 *row) {
    StgCellObj *o = (StgCellObj *)record;
    StgCellBox *box = (StgCellBox *)row;

    if ((u16)((s8)o->x - (s8)box->x0) < box->w) { /* the (s8) byte differences and the (u16) wrap are the original's: without the (u16) 15 differing lines, 140 -> 124 B; without either (s8) 16 or 7 lines, 140 -> 132 B */
        if ((u16)((s8)o->z - (s8)box->z0) < box->h) { /* as above: without the (u16) 12 lines, 140 -> 120 B; without either (s8) 13 or 4 lines, 140 -> 132 B */
            s32 entry = box->entry;

            if (entry == D_800C1B61[0] || entry == -1) {
                return 1;
            }
        }
    }
    return 0;
}

/* Returns func_80113084(rec, &D_80116224[(s8)f0C * 5]) != 0. */
s32 func_80113110(StgRec *rec) {
    s8 idx = rec->f0C;
    return func_80113084(rec, &D_80116224[idx * 5]) != 0;
}

/* When func_80113084(rec, &D_80116224[f0C * 5]) != 0 and Sce_flag_test(0x41) != 0:
 * func_8001DA8C(0x5E) and return 1. Otherwise returns 0. */
s32 func_80113148(StgRec *rec) {
    if (func_80113084(rec, &D_80116224[rec->f0C * 5]) != 0) {
        if (Sce_flag_test(0x41) != 0) {
            func_8001DA8C(0x5E);
            return 1;
        }
    }
    return 0;
}

/* When func_80113084(rec, &D_80116224[(s8)f0C * 5]) != 0: func_8001DA8C(0x5D) and return 1.
 * Otherwise returns 0. */
s32 func_801131A4(StgRec *rec) {
    s32 ret;
    s8 idx = rec->f0C;

    if (func_80113084(rec, &D_80116224[idx * 5]) != 0) {
        func_8001DA8C(0x5DU);
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/* When func_80113084(rec, &D_80116224[(s8)f0C * 5]) != 0: func_8001DA8C(0x6E) and return 1.
 * Otherwise returns 0. */
s32 func_801131F0(StgRec *rec) {
    s32 ret;
    s8 idx = rec->f0C;

    if (func_80113084(rec, &D_80116224[idx * 5]) != 0) {
        func_8001DA8C(0x6EU);
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/* Returns 1 when func_80113084(rec, &D_80116224[f0C * 5]) != 0 and Sce_flag_test(0x521) == 0;
 * otherwise 0. */
s32 func_8011323C(StgRec *rec) {
    if (func_80113084(rec, &D_80116224[rec->f0C * 5]) != 0) {
        if (Sce_flag_test(0x521) == 0) {
            return 1;
        }
    }
    return 0;
}

/* When Sce_flag_test is nonzero for any of 0x531, 0x532, 0x533: f0D = 1 and return 1. Otherwise
 * returns 0. */
s32 func_80113290(StgRec *rec) {
    if ((Sce_flag_test(0x531U) != 0) || (Sce_flag_test(0x532U) != 0) || (Sce_flag_test(0x533U) != 0)) {
        rec->f0D = 1;
        return 1;
    }
    return 0;
}

/* Returns 1 when scene flag 0x529 is set and the scene record's first byte is zero.
 * Used as a record callback; it reads no fields from the supplied record. */
s32 Stg_test_flag529_scene_zero(StgRec *rec) {
    s32 flag = Sce_flag_test(0x529);

    if (flag != 0) {
        if (D_800C4C48[0] == 0) {
            return 1;
        }
    }
    return 0;
}

/* Returns 1. */
s32 func_80113330(void) {
    return 1;
}

u8 *func_800317AC(s32 arg0);
/* For i = 0x1F down to 0: p = func_800317AC(i); at the first p != NULL, the byte p[0] = 1, p[2] =
 * 0 and the loop stops. Always, last: func_800319F4(hdr). */
void func_80113338(ObjHdr *hdr) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)hdr);
}
