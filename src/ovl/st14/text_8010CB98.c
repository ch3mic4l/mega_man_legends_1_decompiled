#include "common.h"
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
    u8 padA[0x32];
    s16 f3C;
} StgGrp14;

s32 func_8010DCCC(StgRec *arg0);

void func_8002FEA4(u8 *, s32, s32, s32);
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010CB98);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010CDB0);


void func_8010D1E4(StgRec *arg0) {
    /* PS1-layout: sub is the record at +0x328; +4 is the flags f32C, +8 the timer f330, +0x28 the record at 0x350 */
    u8 *sub = (u8 *)arg0 + 0x328;

    switch (arg0->f0B) {
    case 0:
        arg0->fAC = 0xC;
        arg0->f0B = 1;
        return;
    case 1:
        if (arg0->fA7 == -1) {
            arg0->f44 = 0x200;
            arg0->f46 = -0x400;
            *(u16 *)(sub + 8) = 0x10; /* PS1-layout */
            arg0->fAC = 0xD;
            arg0->f0B = 2;
            func_8001A050(0x194, &arg0->pos);
            return;
        }
    default:
        return;
    case 2:
        *(u16 *)(sub + 8) = *(u16 *)(sub + 8) - 1; /* PS1-layout */
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
        arg0->f46 = (u16)arg0->f46 + 0x40;
        if (*(s16 *)(sub + 8) == 0) { /* PS1-layout */
            arg0->fAC = 0xE;
            arg0->f0B = 3;
            return;
        }
        break;
    case 3:
        arg0->f46 = 0;
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        if (arg0->fA7 == -1) {
            arg0->f44 = 0x180;
            arg0->fAC = 0xF;
            arg0->f46 = 0;
            arg0->f0B = 4;
            return;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        if (arg0->fA7 == -1) {
            func_80036470(sub + 0x28); /* PS1-layout */
            arg0->fAC = 1;
            *(u16 *)(sub + 4) = *(u16 *)(sub + 4) | 1; /* PS1-layout */
        }
        break;
    }
}

s32 func_80031198(SVECTOR *, SVECTOR *);

void func_8010D374(StgRec *arg0) {
    u8 *g = (u8 *)arg0 + 0x328; /* PS1-layout: the group at 0x328 */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f0B) {
    case 0:
        *(StgPos *)((u8 *)arg0 + 0x370) = arg0->pos; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0x368) = *(StgPos *)((u8 *)arg0 + 0x370); /* PS1-layout */
        arg0->f360 = *(u16 *)&arg0->f56; /* the angle copied unsigned (lhu) */
        if ((arg0->f32C & 0x80) && arg0->f366 < 3) {
            arg0->f362 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x370) /* PS1-layout */, (SVECTOR *)&pl->pos);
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
        arg0->fAC = 0x10;
        arg0->f0B = 1;
        return;
    case 1:
        if (arg0->fA7 == -1) {
            arg0->fAC = 0x11;
            arg0->f46 = -0x400;
            arg0->f0B = 2;
            func_8001A050(0x194, &arg0->pos);
        }
        return;
    case 2:
        if (arg0->f46 >= 0) {
            arg0->fAC = 0x12;
        }
        arg0->f330 = arg0->f330 - 1;
        arg0->f46 = arg0->f46 + 0x40;
        func_8002FEA4((u8 *)arg0, 0, arg0->f46, 0);
        arg0->pos.x = (arg0->f330 * (s16)arg0->f368 + (arg0->f332 - arg0->f330) * (s16)arg0->f370) / arg0->f332;
        arg0->f56 = (arg0->f330 * arg0->f360 + (arg0->f332 - arg0->f330) * arg0->f362) / arg0->f332;
        if (arg0->f330 == 0) {
            arg0->pos = *(StgPos *)((u8 *)arg0 + 0x370); /* PS1-layout */
            arg0->fAC = 0x13;
            arg0->f0B = 3;
            arg0->f1C = (u32)(s32)arg0->pos.x << 16;
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            arg0->f24 = (u32)(s32)arg0->pos.z << 16;
            arg0->f56 = (u16)arg0->f362 & 0xFFF;
        }
        break;
    case 3:
        if (arg0->fA7 == -1) {
            arg0->f32C |= 1;
        }
        break;
    }
}

s32 func_8010DA30(StgRec *, s32, s32);
void func_8010D8FC(StgRec *arg0);

void func_8010D6C0(StgRec *arg0) {
    switch (arg0->f0B) {
    case 0:
        arg0->fAC = 5;
        arg0->f0B = 1;
        return;
    case 1:
        if (arg0->fA7 == -1) {
            arg0->f330 = 0x3C;
            arg0->fAC = 6;
            arg0->f0B = 2;
            return;
        }
        return;
    case 2:
        func_8010DA30(arg0, 2, 0x10);
        if (!((u16)arg0->f330 & 0xF)) {
            func_8010D8FC(arg0);
        }
        arg0->f330 = (u16)arg0->f330 - 1;
        if (arg0->f330 == 0) {
            arg0->fAC = 7;
            arg0->f0B = 3;
            return;
        }
        break;
    case 3:
        if (arg0->fA7 == -1) {
            arg0->f32C |= 1;
        }
        break;
    }
}

void func_8010D7D8(StgRec *arg0) {
    switch (arg0->f0B) {
    case 0:
        arg0->fAC = 3;
        arg0->f0B = 1;
        return;
    case 1:
        if (arg0->fA7 == -1) {
            arg0->f32C |= 1;
        }
        return;
    }
}

void func_8010D834(StgRec *arg0) {
    switch (arg0->f0B) {
    case 0:
        arg0->fAC = 4;
        arg0->f0B = 1;
        return;
    case 1:
        if (arg0->fA7 == -1) {
            arg0->f32C |= 1;
        }
        return;
    }
}

void func_8010D890(StgPos *arg0) {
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

u8 *func_80031518(void);

void func_8010D8FC(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        temp_v0[0] = 5;
        temp_v0[2] = 0x28;
        temp_v0[3] = 0;
        *(StgPos *)&temp_v0[0x14] = *(StgPos *)((u8 *)arg0 + 0x188) /* PS1-layout */;
        *(u16 *)&temp_v0[0x64] = (u16)((StgMove *)arg0)->rot.x; /* PS1-layout */
        *(u16 *)&temp_v0[0x66] = (u16)((StgMove *)arg0)->rot.y; /* PS1-layout */
    }
    func_8001A050(0x193, &((StgMove *)arg0)->pos);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010D984);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010D9F8);

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);

s32 func_8010DA30(StgRec *arg0, s32 arg1, s32 arg2) {
    s32 sp10[4];
    s16 sp20[3];
    s32 r;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    pl->fC4 = *(StgPos *)((u8 *)pl + 0x3A8); /* PS1-layout: no named PL_WORK member at +0x3A8 */
    *(StgPos *)((u8 *)arg0 + 0xC4) = *(StgPos *)&arg0->f180[0]; /* PS1-layout */
    sp20[1] = 9;
    sp20[0] = arg1;
    sp20[2] = 4;
    r = func_80030418((u8 *)arg0, D_800B51B0, sp20, sp10);
    if (!(r & 2)) {
        if (r & 1) {
            arg0->f56 = arg0->f56 - arg2;
        } else {
            arg0->f56 = arg0->f56 + arg2;
        }
        arg0->f56 = arg0->f56 & 0xFFF;
    }
    return r;
}

void func_8010DB28(StgRec *arg0) {
    u8 *g = (u8 *)arg0 + 0x328; /* PS1-layout: the group at 0x328; +4 flags, +6 halfword, +0x3E counter */
    u32 flags;
    u32 temp;

    flags = arg0->f32C;
    if (flags & 0x200) {
        arg0->f32C = flags & 0xFDFF;
        arg0->f09 = 7;
        return;
    }
    switch (arg0->f09) {
    case 0:
        temp = *(u16 *)(g + 4); /* PS1-layout */
        flags = temp & 0xFFFB;
        *(u16 *)(g + 4) = flags; /* PS1-layout */
        if ((temp & 0x100) && *(s16 *)(g + 0x3E) < 3) { /* PS1-layout */
            *(u16 *)(g + 4) = flags | 4; /* PS1-layout */
            if ((u32)arg0->f80 > 0x40000) { /* f80 is read here and again in case 4 on purpose: caching it in one local changes 13 lines (formlint) */
                arg0->f09 = 5;
            } else if ((*(u16 *)(g + 6) & 0xF) < 0xD) { /* PS1-layout */
                arg0->f09 = 6;
            } else {
                arg0->f09 = 5;
            }
        } else {
            arg0->f09 = 4;
        }
        *(u16 *)(g + 4) = *(u16 *)(g + 4) & 0xFEFF; /* PS1-layout */
        return;
    case 1:
        arg0->f09 = 2;
        return;
    case 2:
        *(u16 *)(g + 4) = *(u16 *)(g + 4) | 0x80; /* PS1-layout */
        arg0->f09 = 4;
        return;
    case 3:
        arg0->f09 = 1;
        return;
    case 4:
        flags = *(u16 *)(g + 4); /* PS1-layout */
        if (flags & 0x80) {
            if (*(s16 *)(g + 0x3E) < 3) { /* PS1-layout */
                *(u16 *)(g + 4) = flags | 4; /* PS1-layout */
                if ((u32)arg0->f80 > 0x40000) {
                    arg0->f09 = 5;
                } else if ((*(u16 *)(g + 6) & 0xF) < 0xD) { /* PS1-layout */
                    arg0->f09 = 6;
                } else {
                    arg0->f09 = 5;
                }
            } else {
                goto clear_counter; /* the counter is cleared with or without the flag: a shared tail */
            }
        } else {
clear_counter:
            *(u16 *)(g + 0x3E) = 0; /* PS1-layout */
            arg0->f09 = 3;
        }
        *(u16 *)(g + 4) = *(u16 *)(g + 4) & 0xFF7F; /* PS1-layout */
        return;
    case 5:
    case 6:
        *(u16 *)(g + 0x3E) = *(u16 *)(g + 0x3E) + 1; /* PS1-layout */
        /* fallthrough */
    case 7:
        arg0->f09 = 0;
        /* fallthrough */
    default:
        return;
    }
}

s32 func_80048EA4(u8 *, s32 *, s32, u32);

s32 func_8010DCCC(StgRec *arg0) {
    StgPos p = arg0->pos;
    s32 ret = 0;
    /* narrow u16 local: a u32/s32 local changes 17 differing lines and shrinks the function from 260 to 252 bytes */
    u16 t;
    /* narrow s16 local: s32 changes 15 lines and shrinks the function from 260 to 256 bytes */
    s16 x;
    /* narrow s16 local: s32 changes 4 lines and shrinks the function from 260 to 252 bytes */
    s16 h;

    if ((u16)(arg0->f56 - 0x400) >= 0x800) {
        p.z = p.z - 0x100;
    } else {
        p.z = p.z + 0x100;
    }
    h = func_80048EA4((u8 *)&p, NULL, 0, arg0->f01);
    /* (s16) kept: without it 6 lines change and the function shrinks from 260 to 248 bytes (the original truncates both heights) */
    if (h != (s16)func_80048EA4((u8 *)&arg0->pos, NULL, 0, arg0->f01)) {
        ret = 1;
    }
    x = arg0->pos.x;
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

s32 func_8010DEF8(StgRec *arg0) {
    u32 flags = arg0->f340; /* a flag word here (the field is an object address elsewhere) */
    s32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *grp = (u8 *)arg0 + 0x328; /* PS1-layout: the group at 0x328, which the compiler reaches through a register */
    u16 n;

    arg0->fB2 = arg0->f6E;
    if (step != 0 && (flags & 0x18000000)) {
        arg0->f15E = 0x7FFF;
        arg0->f6E = arg0->f6E - step;
        func_8001A050(0xA0, &arg0->pos);
    }
    step = arg0->fB2 - arg0->f6E; /* the same register serves as the step count and then the change */
    if (step != 0) {
        if (arg0->f6E <= 0) {
            if ((u16)(arg0->pos.x + 0x400) < 0x401) {
                func_8010D890(&arg0->pos);
                arg0->f08 = 2;
                arg0->f09 = 0;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                return 1;
            }
            arg0->f6E = 1;
        }
        if (*(u16 *)(grp + 4) & 4) { /* PS1-layout */
            n = *(u16 *)(grp + 0xE) + step; /* PS1-layout */
            *(u16 *)(grp + 0xE) = n; /* PS1-layout */
            if ((s16)n >= PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9] * 4) { /* PS1-layout: model record byte */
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
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010E03C(ObjHdr *h) {
    u8 *sub_rec = (u8 *)h + 0x500; /* PS1-layout */

    PS1_FN(StgFn, D_80115C58[((u8 *)h)[9]])((StgRec *)h);
    if (*(s8 *)&((u8 *)h)[0xD] == 0) {
        func_80032488(h);
    }
    func_8010E5DC(h, sub_rec);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010E03C);
#endif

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
    rec->pad109[2] = 0; /* +0x10B */
    rec->pad115[2] = 0; /* +0x117 */
    *(s8 *)&rec->pad115[0x2E] = -1; /* +0x143 */
    *(s8 *)&rec->pad115[0x32] = -1; /* +0x147 */
    *(s8 *)&rec->pad115[0x36] = -1; /* +0x14B */
    *(s8 *)&rec->pad115[0x3A] = -1; /* +0x14F */
    rec->state = 0;
    rec->f0D++;
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010E0B0);
#endif

void func_8010E1AC(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->f0D = 0;
        arg0->state++;
    }
    if (arg0->f03 == 0) {
        m->pos.x += 3;
    } else {
        m->pos.z += 3;
    }
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
}

extern s32 D_800C4C58;

void func_8010E28C(StgRec *arg0) {
    StgRec *temp_s1 = (StgRec *)((u8 *)arg0 + 0x500); /* PS1-layout */

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
    if (D_800C4C58 == 0x4B) {
        func_8010E594((s32)PS1_A(arg0), (void *)temp_s1, 1);
    }
}

void func_8010E304(StgRec *r) {
    StgRec *temp_s1;

    temp_s1 = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (*(u8 *)((u8 *)r + 0x0A) == 0) { /* PS1-layout */
        func_800322A8((u8 *)r, 0x11, 0);
        *(s8 *)((u8 *)r + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x117) = -1; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x143) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x147) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x0A) = (u8)(*(u8 *)((u8 *)r + 0x0A) + 1); /* PS1-layout */
    }
    switch (D_800C4C58) {
    case 0xBF:
        func_8010E594((s32)PS1_A(r), temp_s1, 2);
        return;
    case 0xC9:
        func_8010E594((s32)PS1_A(r), temp_s1, 3);
        return;
    case 0xCD:
        func_8010E594((s32)PS1_A(r), temp_s1, 4);
        *(u8 *)((u8 *)r + 0x14B) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x14F) = 0; /* PS1-layout */
        return;
    }
}

void func_8010E3EC(StgRec *arg0) {
    StgRec *r = (StgRec *)((u8 *)arg0 + 0x500); /* PS1-layout */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        func_8010E594((s32)PS1_A(arg0), r, 5);
        arg0->state += 1;
    }
}

extern u8 D_800C4C48[]; /* main's scene record */

void func_8010E454(StgRec *r) {
    StgRec *temp_s1;
    u8 *scene = D_800C4C48; /* the scene address is held in a register from the start, as the original does; reading D_800C4C48 + 0x10 directly folds to a lone lw */

    temp_s1 = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (*(u8 *)((u8 *)r + 0x0A) == 0) { /* PS1-layout */
        if (r->f03 == 0) {
            r->f56 = 0x100;
        } else {
            r->f56 = 0x400;
        }
        func_800322A8((u8 *)r, 0x14, 0);
        *(u8 *)((u8 *)r + 0x117) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x10B) = 0; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x14B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x147) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x143) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x14F) = -1; /* PS1-layout */
        func_8010E594((s32)PS1_A(r), (void *)temp_s1, 8);
        *(u8 *)((u8 *)r + 0x0A) = (u8)(*(u8 *)((u8 *)r + 0x0A) + 1); /* PS1-layout */
    }
    switch (*(s32 *)(scene + 0x10) /* PS1-layout */) {
    case 0xA0:
    case 0x1E:
        func_8010E594((s32)PS1_A(r), (void *)temp_s1, 6);
        return;
    case 0x7C:
    case 0x46:
        func_8010E594((s32)PS1_A(r), (void *)temp_s1, 7);
        return;
    case 0x5A:
    case 0x8C:
        func_8010E594((s32)PS1_A(r), (void *)temp_s1, 8);
        return;
    }
}

extern s32 D_80115D54[];
extern s32 D_80115D78[];

void func_8010E594(s32 arg0, StgRec *r, s32 arg2) {
    *(u16 *)((u8 *)r + 0x04) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x00) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x0A) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x06) = 0; /* PS1-layout */
    *(s16 *)((u8 *)r + 0x08) = -1; /* PS1-layout */
    *(s16 *)((u8 *)r + 0x02) = -1; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x0C) = D_80115D54[arg2]; /* PS1-layout */
    r->f10 = D_80115D78[arg2];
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

void func_8010E5DC(void *arg0, void *arg1) {
    StgSelPair *r = arg1;

    if (PS1_P(s16, r->fC)[r->f4 + 1] != 0x3FFF) {
        if (PS1_P(s16, r->fC)[r->f4 + 1] == 0x7FFF) {
            r->f4 = 0;
        } else {
            r->f4 = r->f4 + 1;
        }
    }
    r->f0 = PS1_P(s16, r->fC)[r->f4];
    if (r->f0 != r->f2) {
        func_8002D320(*(u32 *)((u8 *)arg0 + 0x88) /* PS1-layout */, 0x110010, func_8002D404(r->f0, 0x2A, 0x33, 6));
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
        func_8002D320(*(u32 *)((u8 *)arg0 + 0x88) /* PS1-layout */, 0x130012, func_8002D404(r->f6, 0x2A, 0x33, 6));
    }
    r->f8 = r->f6;
}

void func_8003346C(u8 *);
void func_80033A28(u8 *);
extern u32 D_80115D9C[];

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

void func_8010E800(StgRec *r) {
    if (r->state == 0) {
        r->f00 |= 2;
        func_8002F9C4((u8 *)r, (u8 *)r + 3); /* PS1-layout */
        r->f158 = 0x02000200;
        *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout; matching: the word clear at f15C followed by the overlapping f15E halfword store (named halfword assignments turn the word store into a halfword store, one listing line) */
        r->f15E = 0x4210;
        r->f56 = 0x800;
        func_800322A8((u8 *)r, 0, 0);
        r->f0D++;
        r->f0E++;
        r->state++;
    }
}

void func_8010E8A0(StgRec *r) {
    if ((s8)r->f0E == 0) {
        r->pos.y -= 6;
    }
}


void func_8010E8C8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f0D = 0;
        arg0->state = (u8)(arg0->state + 1);
    }
    if (*((u8 *)arg0 + 0xA4) == 0x56) { /* PS1-layout */
        arg0->f0D = (s8)(arg0->f0D + 1);
    }
}

void func_8010E934(StgRec *r) {
    if ((s8)r->f0E == 0) {
        r->pos.y += 3;
    }
}

void func_8010E95C(StgRec *arg0) {
    u8 t;

    t = *(u8 *)((u8 *)arg0 + 0xA4) /* PS1-layout */;
    if (t < 0x5E) {
        arg0->pos.y += 5;
    } else if (t < 0x6F) {
        arg0->pos.y -= 1;
    }
    t = *(u8 *)((u8 *)arg0 + 0xA4) /* PS1-layout */;
    if (t < 0x67) {
        arg0->pos.z += 0xB;
    } else if (t < 0x6F) {
        arg0->pos.z -= 0x10;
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

void func_8010EA18(StgRec *arg0) {
    StgTabRec *t;
    s32 h;
    s32 v;
    u32 i;
    u8 *p;

    *(u16 *)&arg0->f158 = 0x200;
    *(u16 *)((u8 *)arg0 + 0x15A) = 0x200; /* PS1-layout */
    arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f56 = 0x800;
    arg0->f58 = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f00 |= 2;
    h = func_80048E6C((u8 *)arg0);
    arg0->f20 = h;
    arg0->pos.y = h >> 0x10;
    func_8002F9C4((u8 *)arg0, 0);
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    func_8005D4D4();
    i = 0; /* set before the f78 store: the original's counter register is loaded here */
    arg0->f78 = (s32)PS1_A(D_80115DBC);
    v = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[8]; /* PS1-layout: entry of the table, byte +8 */
    p = (u8 *)t;
    arg0->fB2 = 0;
    arg0->f74 = 0;
    *(u32 *)t = 0; /* PS1-layout */
    arg0->f570 = 0;
    *(s16 *)((u8 *)arg0 + 0x572) = 0; /* PS1-layout */
    arg0->fB0 = (u32)v << 4;
    arg0->f6E = (u32)v << 4;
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
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

s32 func_800302E4(u8 *, u8 *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8010ED0C(StgRec *);
void func_8010EE98(StgRec *);
void func_8010EFF8(StgRec *);
extern u32 D_80115DC8[];
extern u32 D_80115DE4[];

void func_8010EB70(StgRec *arg0) {
    /* PS1-layout: sub is the record at +0x4E0; +4 and +0x84 are a position and a result of func_800302E4, +0x8C a counter */
    u8 *sub = (u8 *)arg0 + 0x4E0;
    u32 i;
    u8 anim;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->fAD = arg0->fAC;
    arg0->pad75[0] = arg0->f74;
    func_8010ED0C(arg0);
    *(u16 *)((u8 *)arg0 + 0x56C) = 0; /* PS1-layout */
    for (i = 0; i < 6; i++) {
        if ((u32)arg0->f80 >= D_80115DE4[i]) {
            *(u16 *)(sub + 0x8C) = *(u16 *)(sub + 0x8C) + 1; /* PS1-layout */
        }
    }
    *(s32 *)(sub + 0x84) /* PS1-layout */ = func_800302E4((u8 *)&arg0->pos, sub + 4 /* PS1-layout */);
    PS1_FN(StgFn, D_80115DC8[arg0->f09])(arg0);
    if (arg0->f08 != 2) {
        anim = arg0->fAC; /* unsigned byte copy, kept for the match (lbu, no sign extension) */
        if (anim != arg0->fAD) {
            func_800322A8((u8 *)arg0, anim, 0);
        } else {
            func_80032488(arg0);
        }
        func_8010EFF8(arg0);
        func_8010EE98(arg0);
        if (arg0->f00 & 2) {
            func_8002C8CC((u8 *)arg0, 0x138, 0x200, 0);
        }
    }
}

s32 func_80053A08(s32, s32);

void func_8010ED0C(StgRec *r) {
    u8 *sub;
    s32 a2;
    s32 i;
    s16 t;
    u32 tick;

    sub = (u8 *)r + 0x4E0 /* PS1-layout */;
    tick = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3; /* read into a local first so the store below fills the branch delay slot, as in the original */
    *(s16 *)((u8 *)r + 0x56E) /* PS1-layout */ = 0;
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

extern s8 D_80115DFC[6];
extern s16 D_80115E04[6];

void func_8010EE98(StgRec *arg0) {
    u8 *rec = (u8 *)arg0 + 0x4E0; /* PS1-layout: the six 8-byte entries from +0x4E0 (positions at +0xC, near-object records at +0x3C), the words at +0x6C */
    u8 *p;
    u32 i;
    s32 idx;

    if (*(u32 *)((u8 *)arg0 + 0x560) /* PS1-layout */ == 0) {
        D_80115E04[5] = 0x48;
    } else {
        D_80115E04[5] = 0xC0;
    }
    i = 0;
    do {
        p = rec + i * 8;
        *(u32 *)(p + 0x3C) /* PS1-layout */ = 0;
        idx = D_80115DFC[i];
        *(StgPos *)(p + 0xC) /* PS1-layout */ = *(StgPos *)&arg0->f180[idx];
        /* PS1-layout: rec + 0xC (position), rec + 0x3C (near-object record) and the word table at rec + 0x6C, as in the declaration of rec */
        if (i == 0) { /* entry 0 is its own arm (offsets folded, last argument 0), kept for the match */
            func_800341BC(rec + 0xC, D_80115E04[0], 0, 0x8000, arg0->f01, rec + 0x3C, *(u32 *)(rec + 0x6C) | 0x04080000, 0, 0);
        } else {
            /* PS1-layout: entry i's position (rec + 0xC + i * 8), near-object record (rec + 0x3C + i * 8) and word (rec + 0x6C + i * 4) */
            func_800341BC(rec + (i * 8 + 0xC), D_80115E04[i], 0, 0x8000, arg0->f01, rec + (i * 8 + 0x3C), ((u32 *)(rec + 0x6C))[i] | 0x04080000, 0, 0x80);
        }
        i += 1;
    } while (i < 6U);
}

void func_8010EFF8(StgRec *arg0) {
    u32 *flags = (u32 *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    s32 h;

    *flags = 0;
    if (func_8004B414((u8 *)arg0) & 0xF00) {
        *flags |= 1;
    }
    if (*(s8 *)&arg0->f74 == 0) {
        h = func_80048E6C((u8 *)arg0);
        if (h != ((StgMove *)arg0)->pos2.y) {
            if (*(s8 *)&arg0->pad75[0] == 0) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                *flags |= 4;
            }
        } else {
            ((StgMove *)arg0)->pos.y = h;
            ((StgMove *)arg0)->fix2.y = (u32)h << 16;
        }
        *flags |= 2;
    }
}

void func_8010F0F0(StgRec *arg0) {
    func_8010F888(arg0);
}

#include "distbyte.h"
s32 func_8010F934(StgRec *arg0);
void func_8010F8B8(StgRec *arg0);
void func_8010F8E4(StgRec *arg0);
void func_8010F900(StgRec *arg0);

void func_8010F110(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 n;
    u16 m;
    u8 k;
    s32 hit;

    if (func_8010F934(arg0) == 0) {
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x10)) & 0xFFF;
        if (*(u32 *)((u8 *)arg0 + 0x564) >= 0x600) { /* PS1-layout */
            func_8010F900(arg0);
            return;
        }
        n = arg0->f56A;
        if (n == 0) {
            if (arg0->f80 <= 0x15F90U) {
                func_8010F8E4(arg0);
                return;
            }
        } else {
            arg0->f56A = n - 1;
        }
        m = *(u16 *)(sub + 0x88); /* PS1-layout */
        if (m == 0) {
            if (arg0->f6E != 0) {
                func_8010F8B8(arg0);
                return;
            }
            *(u16 *)(sub + 0x88) = 0x72; /* PS1-layout */
        } else {
            *(u16 *)(sub + 0x88) = m - 1; /* PS1-layout */
        }
        k = arg0->fA4; /* the two-value test as a flag: the original computes (k == 0xC), then overrides it for 0x2A */
        hit = k == 0xC;
        if (k == 0x2A) {
            hit = 1;
        }
        if (hit) {
            func_800398F8(0x1E, 0x64, 0xFA0, (s16 *)&arg0->pos);
            func_8001A050(0x198, &arg0->pos);
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    }
}

void func_8010F268(StgRec *arg0) {
    PL_WORK *pl;
    u8 *sub = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    s32 i;
    s32 hit;

    pl = (PL_WORK *)D_800B51B0; /* assigned here, not at the declaration: moves the lui after the first load (matching form) */
    if (arg0->fA7 != 0) {
        func_8010F888(arg0);
        return;
    }
    if (arg0->fA4 == 0x12) {
        arg0->f44 = 0x400;
    }
    if (arg0->fA4 == 0x15) {
        func_8001A050(0x19C, &arg0->pos);
        arg0->f44 = (*(u16 *)((u8 *)arg0 + 0x56C) /* PS1-layout */ + 1) * 0x140;
        *(u32 *)((u8 *)arg0 + 0x54C) /* PS1-layout */ = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xA] /* PS1-layout */ | 0x01000000;
        *(u32 *)((u8 *)arg0 + 0x550) /* PS1-layout */ = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xA] /* PS1-layout */ | 0x01000000;
    }
    if (arg0->fA4 == 0x20) {
        func_8001A050(0x19D, &arg0->pos);
        func_800398F8(0x1E, 0x64, 0x1388, (s16 *)&arg0->pos);
    }
    hit = 0;
    for (i = 0; i < 6; i++) {
        hit |= *(u32 *)(sub + 0x3C + i * 8) /* PS1-layout */ & 0x02000000;
    }
    if (arg0->fA4 == 0x28 || hit != 0) {
        arg0->f44 = 0;
        *(u32 *)(sub + 0x6C) /* PS1-layout */ = 0;
        *(u32 *)(sub + 0x70) /* PS1-layout */ = 0;
    }
    if (arg0->f44 != 0) {
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x30)) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    }
}

void func_8010F424(StgRec *arg0) {
    if (func_8010F934(arg0) == 0) {
        arg0->f56 = (arg0->f56 + 8) & 0xFFF;
        if (arg0->fA4 == 0xD) {
            func_8001A050(0x199, &arg0->pos);
            *(u32 *)((u8 *)arg0 + 0x560) /* PS1-layout */ = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xB] /* PS1-layout */ | 0x01000000;
        }
        if (arg0->fA7 != 0) {
            *(u32 *)((u8 *)arg0 + 0x560) /* PS1-layout */ = 0;
            func_8010F888(arg0);
        }
    }
}

void func_8010F4C4(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_8010F888(arg0);
    }
}

void func_80047148(void *, void *);
void func_8005D4E8(void);
void func_8005D6E8(void *);

void func_8010F4F4(StgRec *arg0) {
    StgFx *fx;

    if (arg0->fA7 != 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0;
            fx->f38 = arg0->pos;
            fx->f0D = 2;
        }
        func_80047148(arg0, &arg0->pos);
        func_8005D4E8();
        func_8005D6E8(arg0);
        arg0->f08 = 2;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f00 = arg0->f00 & 0xFD;
    }
}

extern u32 D_80115E10[];

/* Runs the state handler of a stage record: calls the function that the table D_80115E10 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010F5AC(StgRec *obj) {
    PS1_FN(StgFn, D_80115E10[obj->state])(obj);
}

void func_8010F9AC(StgRec *r);

void func_8010F5E8(StgRec *arg0) {
    func_8010F9AC(arg0);
    if (arg0->fA7 != 0) {
        arg0->fAC = 7;
        arg0->f44 = 0x300;
        arg0->f46 = -0x480;
        arg0->f4E = 0x48;
        arg0->f74 = 1;
        func_8001A050(0x19A, &arg0->pos);
        arg0->state += 1;
    }
}

void func_8010F660(StgRec *arg0) {
    func_8010F9AC(arg0);
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
    if (arg0->fA7 != 0) {
        arg0->fAC = 8;
        arg0->state += 1;
    }
}

void func_8010F6C8(StgRec *arg0) {
    StgFx *fx;

    func_8010F9AC(arg0);
    if (*(s8 *)&arg0->f74 == 0) {
        arg0->fAC = 9;
        *(u32 *)((u8 *)arg0 + 0x574) = 0; /* PS1-layout */
        arg0->f568 = 0;
        arg0->f56A = 3;
        func_8001A050(0x19B, &arg0->pos);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 6;
            fx->f38 = arg0->pos;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0E = 0;
            fx->f0F = 1;
            *(u32 *)((u8 *)arg0 + 0x574) = PS1_A(fx); /* PS1-layout */
        }
        arg0->state += 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

extern s16 D_80115E20[];
extern u16 D_80115E28[];

/* Countdown timer: when the u16 f568 is 0, a nonzero count f56A is decremented and func_800398F8 is called with 0x1E, 0x64,
 * D_80115E20[f56A] and the position, then f568 is reloaded from D_80115E28[f56A] (also when f56A was 0); otherwise f568 counts
 * down. Then calls func_8010F888 when the byte at the address held in the word at +0x574 (the block at +0x4E0, offset 0x94) is 0
 * and fA7 is nonzero. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010F7BC(StgRec *rec) {
    u8 *sub = (u8 *)rec + 0x4E0; /* PS1-layout */

    if ((u16)rec->f568 == 0) {
        u16 n = rec->f56A; /* matching: a u16 countdown local (an s32 n changes six listing lines and shrinks the function by 4 bytes) */
        if (n != 0) {
            n = n - 1;
            rec->f56A = n;
            func_800398F8(0x1E, 0x64, D_80115E20[n], (s16 *)&rec->pos);
        }
        rec->f568 = D_80115E28[(u16)rec->f56A];
    } else {
        rec->f568 = rec->f568 - 1;
    }
    if (*PS1_P(s8, *(u32 *)(sub + 0x94)) /* PS1-layout */ == 0 && rec->fA7 != 0) {
        func_8010F888(rec);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_8010F7BC);
#endif

void func_8010F888(StgRec *arg0) {
    arg0->fAC = 1;
    arg0->f44 = 0x68;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f568 = 0x72;
    arg0->f570 = 0;
    arg0->f09 = 1;
    arg0->state = 0;
}

void func_8010F8B8(StgRec *arg0) {
    arg0->fAC = 2;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f09 = 2;
    arg0->state = 0;
}

void func_8010F8E4(StgRec *arg0) {
    arg0->fAC = 3;
    arg0->f56A = 0x39;
    arg0->f09 = 3;
    arg0->state = 0;
}

void func_8010F900(StgRec *arg0) {
    arg0->fAC = 6;
    arg0->f570 = 1;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f09 = 6;
    arg0->state = 0;
}

s32 func_8010F934(StgRec *arg0) {
    /* PS1-layout: sub is the record at +0x4E0; +0x6C is a word array of 6, +0x8E and +0x90 halfwords */
    u8 *sub = (u8 *)arg0 + 0x4E0;
    u32 i;

    if (*(s16 *)((u8 *)arg0 + 0x56E) == 0) { /* PS1-layout */
        return 0;
    }
    arg0->fB2 = 0;
    for (i = 0; i < 6; i++) {
        *(s32 *)(sub + 0x6C + i * 4) = 0; /* PS1-layout */
    }
    *(s16 *)(sub + 0x90) = 1; /* PS1-layout */
    if (*(s16 *)(sub + 0x8E) > 0) { /* PS1-layout */
        arg0->fAC = 5;
        arg0->f09 = 4;
    } else {
        arg0->fAC = 4;
        arg0->f09 = 5;
    }
    arg0->state = 0;
    return 1;
}

s32 func_80031BEC(SVECTOR *a, SVECTOR *b, s16 base, s32 lim);

void func_8010F9AC(StgRec *r) {
    s32 turn;

    turn = func_80031BEC((SVECTOR *)((u8 *)r + 0x14) /* PS1-layout */, (SVECTOR *)((u8 *)r + 0x4E4) /* PS1-layout */, r->f56, 0x80);
    r->f56 = (r->f56 + turn) & 0xFFF;
}

void func_8001D854(u8);
void func_8003187C(u8 *);
extern u8 D_80098788;

void func_8010F9F8(StgRec *arg0) {
    if (arg0->f09 == 0) {
        if (D_80098788 == 0) {
            func_8001D854(0x10);
            arg0->f09 = arg0->f09 + 1;
        }
    } else if (D_80098788 == 0) {
        func_8001DA8C(0x50);
        func_8001A008(0x27, 0, 0);
        func_8003187C((u8 *)arg0);
    }
}

void func_80051BAC(u8 *rec);
extern u32 D_80115E60[];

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
void func_8010FBB8(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_8010F8E8, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    arg0->f0B = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f7C = 0;
    arg0->f44 = (u32)(-rsin(arg0->f64) * arg0->f9C) >> 4;
    arg0->f46 = -arg0->fA0 << 8;
    arg0->f48 = (u32)(-rcos(arg0->f64) * arg0->f9C) >> 4;
    arg0->f4C = 0;
    arg0->f50 = 0;
    arg0->f9C = 0;
    arg0->f88 = 0x3D48000E;
    arg0->f4E = 0x200;
    arg0->f8C = 0x2C808080;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x34) = arg0->f1C - ((u32)arg0->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24 - ((u32)arg0->f48 << 10); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x34) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x2C)); /* PS1-layout */
    arg0->f78 = 0;
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)arg0 + 0x96) = D_80115E48[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E4A[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_80115E30[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E32[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f74 = 1;
    arg0->f00 |= 2;
    if ((s16)func_80110510(arg0)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    arg0->f0E &= 0xFB;
    arg0->f08++;
}

void func_801107AC(StgRec *arg0);
void func_801108A0(StgRec *arg0, StgFx *arg1);

void func_8010FDB0(StgRec *arg0) {
    s16 *yaw;
    /* unused frame slot shared with the sibling functions func_801061B4 (in this unit): the same 56 B frame, registers saved at sp+40/44/48, unused local area sp+16..39, sp+52..55 */
    s32 sp10[6]; /* unused: the original frame is 0x18 bytes larger (matching form) */

    if (arg0->f9C & 0x20000000) {
        yaw = &((PL_WORK *)D_800B51B0)->rot.y; /* a pointer to the yaw: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        arg0->f44 = (-rsin(*yaw) * 0x20) >> 4;
        arg0->f46 = -0x1000;
        arg0->f48 = (-rcos(*yaw) * 0x20) >> 4;
        arg0->state = 1;
        arg0->f9C = 0;
    } else if (arg0->state != 0) {
        if (arg0->f9C & 0x1C000000) {
            /* the kill sequence is written out in each arm; cc1 cross-jumps the copies */
            arg0->f9C = 0;
            {
                u8 *fx = func_80031618();
                if (fx != NULL) {
                    func_801108A0(arg0, (StgFx *)fx);
                }
            }
            arg0->f00 = 0;
            func_800318D8((u8 *)arg0);
            return;
        }
    } else if (arg0->f9C & 0x1A000000) {
        arg0->f9C = 0;
        {
            u8 *fx = func_80031618();
            if (fx != NULL) {
                func_801108A0(arg0, (StgFx *)fx);
            }
        }
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->f9C = 0;
    if (!(arg0->f03 & 1)) {
        if (arg0->f7C != 0) {
            arg0->f9C = 0;
            {
                u8 *fx = func_80031618();
                if (fx != NULL) {
                    func_801108A0(arg0, (StgFx *)fx);
                }
            }
            arg0->f00 = 0;
            func_800318D8((u8 *)arg0);
            return;
        }
    } else {
        arg0->f7C = 0;
    }
    *(StgPos32 *)((u8 *)arg0 + 0x34) = *(StgPos32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    arg0->f8C = 0x2C808080;
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 23 lines (628 -> 604 B) */
        *((u8 *)arg0 + 0x96) = D_80115E48[(s8)arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E4A[(s8)arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_80115E30[(s8)arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E32[(s8)arg0->f0F * 2]; /* PS1-layout */
    }
    func_801107AC(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x34) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x2C) /* PS1-layout: the callee writes the whole position */);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout: the callee writes the whole position */);
    if ((func_80110510(arg0) << 0x10) != 0) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    if ((u8)arg0->f0C >= 0x96) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    } else {
        arg0->f0C = arg0->f0C + 1;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *((u8 *)arg0 + 0x76) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
}

void func_80110024(StgRec *arg0) {
    s32 x;
    s32 y;
    s32 z;
    u8 *fx;
    /* unused frame slot shared with the sibling functions func_8010A138, func_8010FBB8, func_801103C4 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original frame is 0x10 bytes larger (matching form) */

    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        *((u8 *)arg0 + 0x96) = D_80115E48[(s8)arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E4A[(s8)arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_80115E30[(s8)arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E32[(s8)arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    fx = func_80031618();
    if (fx != NULL) {
        func_801108A0(arg0, (StgFx *)fx);
    }
    arg0->f00 = 0;
    func_800318D8((u8 *)arg0);
}

extern s16 D_800B5206[];
/* State 1 of the record's other handler row (see func_8010F674, of which this is the variant without the +0x7C and flag-1 test): the flags +0x9C decide.
 * Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48 = -sin/-cos * 32 >> 4, +0x46 = -0x1000, states +8 and +0xA = 1, +0x4E = 0x200).
 * Else any hit flag (0x1C000000 in state 1, 0x1A000000 in state 0) ends the record: effect func_801108A0, byte +0 = 0 and func_800318D8. Otherwise
 * the shape bytes +0x96/+0x97 come from the frame tables (as in func_8010F47C) while the speeds +0x44/+0x48 are not both 0, +0x34/+0x2C take the
 * positions, func_801107AC steps, func_80110510 may hit, +0x90..+0x94 get the position (+0x92 less 0x10), and the counter +0xD (at most 0x1E, flashing
 * the colour word +0x8C on every frame whose bit it shares with 1 or, from 0xF on, -1) runs out into the hit code, written out at each of its three places (a goto to one copy does not match).
 * The same function as st00's func_8010F9F4 (identical asm: tools/families.py). */
void func_80110130(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st03:func_80105694, st05:func_80108324, st05:func_80111F80 (in other stage overlays): the same 48 B frame, registers saved at sp+32/36/40, unused local area sp+16..31, sp+44..47 */
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (arg0->f9C & 0x20000000) {
        arg0->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        arg0->f46 = -0x1000;
        arg0->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        arg0->state = 1;
        arg0->f08 = 1;
        arg0->f4C = 0;
        arg0->f4E = 0x200;
        arg0->f50 = 0;
        arg0->f9C = 0;
    } else if (arg0->state != 0) {
        if (arg0->f9C & 0x1C000000) {
            arg0->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                func_801108A0(arg0, fx);
            }
            arg0->f00 = 0;
            func_800318D8((u8 *)arg0);
            return;
        }
    } else if (arg0->f9C & 0x1A000000) {
        arg0->f9C = 0;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_801108A0(arg0, fx);
        }
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->f9C = 0;
    if (*(s32 *)((u8 *)arg0 + 0x44) != 0 || arg0->f48 != 0) { /* PS1-layout: the words +0x44/+0x46 */
        if (arg0->f03 & 0x80) {
            /* kept as written: reread `arg0->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            *((u8 *)arg0 + 0x96) = D_80115E48[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80115E4A[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_80115E30[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80115E32[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        }
    }
    *(StgPos32 *)((u8 *)arg0 + 0x34) = *(StgPos32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    func_801107AC(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x34) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x2C)); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
    func_80110510(arg0);
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (arg0->f0D < 0x1E) {
        if (arg0->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (arg0->f0D & m) {
            if ((u8)arg0->f8C == 0xFF) {
                arg0->f8C = 0x2C808080;
            } else {
                arg0->f8C = 0x2CFFFFFF;
            }
        }
        arg0->f0D = arg0->f0D + 1;
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_801108A0(arg0, fx);
        }
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
}

void func_801103C4(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_8010A138, func_8010FBB8, func_80110024 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original frame is 0x10 bytes larger (matching form) */

    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->f7C = 0;
    *((u8 *)arg0 + 0x76) = 0; /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout: the callee writes three halfwords, the whole position */);
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    *(StgPos32 *)((u8 *)arg0 + 0x34) = *(StgPos32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        *((u8 *)arg0 + 0x96) = D_80115E48[(s8)arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E4A[(s8)arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_80115E30[(s8)arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80115E32[(s8)arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 func_8004B414(u8 *);
extern s8 Game_stage[];
void func_801108F8(StgRec *, StgFx *);
s32 func_80110510(StgRec *arg0) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)arg0);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (arg0->f46 >= 0 ? arg0->f46 <= 0xA00 : -arg0->f46 <= 0xA00) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                s32 t = arg0->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                arg0->f46 = r;
                arg0->f44 = arg0->f44 >> 1;
                arg0->f48 = arg0->f48 >> 1;
            }
            if (Game_stage[0] == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_801108F8(arg0, fx);
            } else {
                func_8001A050(0xB3, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == 0xB && arg0->pos.y == -1)) {
                func_8001A050(0xB3, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)arg0 + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds f4C/f4E/f50 to f44/f46/f48, clamps each to +-0x6000, adds each shifted left 8 to the fixed-point words
 * f1C/f20/f24 and stores pos back to itself. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a field stored back to itself, the loads and stores the original has (devicelint D2; the plain form is 8-24 B short and the farm permuter's best is not a match); kept as the PC body. Its byte identity at commit 3098d7978 is the equivalence proof (no functest). */
void func_801107AC(StgRec *rec) {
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
    rec->pos.x = rec->pos.x;
    rec->pos.y = rec->pos.y;
    rec->pos.z = rec->pos.z;
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_801107AC);
#endif

void func_801108A0(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801108F8(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_80115E74[];

/* Runs the state handler of a stage record: calls the function that the table D_80115E74 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80110934(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115E74[obj->f08])(obj);
}

s32 func_80030254(u8 *, StgRec *);
s32 func_80049C24(u8 *);
void func_80110970(StgRec *arg0) {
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
        func_80030150((s32 *)&((StgMove *)rec)->fix, (s16 *)&rec->pos);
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


void func_80110E98(StgRec *arg0) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B = arg0->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        v = arg0->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        arg0->state = n;
        *(u8 *)((u8 *)arg0 + 0x96) /* PS1-layout */ = D_80115E88[arg0->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        *(u8 *)((u8 *)arg0 + 0x97) /* PS1-layout */ = D_80115E89[arg0->state];
        *(u16 *)((u8 *)arg0 + 0x9A) /* PS1-layout */ = (*(u16 *)((u8 *)arg0 + 0x9A) /* PS1-layout */ + 8) & 0x3F;
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        if (*(s8 *)&arg0->f0E == 0 || (arg0->f0E = *(s8 *)&arg0->f0E - 1, *(s8 *)&arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)&arg0->f90;
                fx->f1E = *(u16 *)((u8 *)arg0 + 0x92) /* PS1-layout */;
                fx->f20 = *(u16 *)&arg0->f94;
                arg0->f0E = 2;
            }
        }
        *(u16 *)&arg0->f90 = arg0->pos.x;
        *(u16 *)((u8 *)arg0 + 0x92) /* PS1-layout */ = arg0->pos.y;
        *(u16 *)&arg0->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *(u8 *)((u8 *)arg0 + 0x96) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)arg0 + 0x97) /* PS1-layout */ = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

void func_801110B0(StgRec *arg0) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B = arg0->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        v = arg0->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        arg0->state = n;
        *(u8 *)((u8 *)arg0 + 0x96) /* PS1-layout */ = D_80115E88[arg0->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        *(u8 *)((u8 *)arg0 + 0x97) /* PS1-layout */ = D_80115E89[arg0->state];
        *(u16 *)((u8 *)arg0 + 0x9A) /* PS1-layout */ = (*(u16 *)((u8 *)arg0 + 0x9A) /* PS1-layout */ + 8) & 0x3F;
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        if (*(s8 *)&arg0->f0E == 0 || (arg0->f0E = *(s8 *)&arg0->f0E - 1, *(s8 *)&arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)&arg0->f90;
                fx->f1E = *(u16 *)((u8 *)arg0 + 0x92) /* PS1-layout */;
                fx->f20 = *(u16 *)&arg0->f94;
                arg0->f0E = 2;
            }
        }
        *(u16 *)&arg0->f90 = arg0->pos.x;
        *(u16 *)((u8 *)arg0 + 0x92) /* PS1-layout */ = arg0->pos.y;
        *(u16 *)&arg0->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *(u8 *)((u8 *)arg0 + 0x96) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)arg0 + 0x97) /* PS1-layout */ = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801112C8(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

s32 func_801112E8(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_8011130C(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

extern u8 D_80115E90[];
void func_80036478(u8 *, u8, u32);
void func_80111330(StgRec *r) {
    s32 h;
    s32 y;
    s32 t;
    s32 d;
    s32 lim;
    u8 *sub;
    /* unused frame slot shared with the sibling functions func_8010A298, func_8010AC08, func_8010C830 (in this unit): the same 40 B frame, registers saved at sp+24/28/32, unused local area sp+16..23, sp+36..39 */
    s32 pad[2];

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f78 = PS1_A(D_80115E90);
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

s32 func_801112E8(u8 *arg0);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; func_8002FFC4 moves the object and, while func_8004B414 reports no hit, the height func_80048E6C returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and func_80030150 rounds the position.
 * The same function as st0e's func_80106F9C (identical asm: tools/families.py). */
void func_80111430(StgRec *r) {
    u8 *sub = (u8 *)r + 0xCC; /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (func_801112E8((u8 *)r) != 0) {
        r->f09 = 1;
        r->f46 = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((r->fDE + r->fE0) << 16) + rsin(r->fDC) * 0x190;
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
                ((s16 *)sub)[9] += 0xA;
            } else {
                ((s16 *)sub)[9] -= 0xA;
            }
        } else {
            ((s16 *)sub)[9] = h;
        }
        r->f20 = ((((s16 *)sub)[9] + ((s16 *)sub)[10]) << 16) + rsin(((s16 *)sub)[8]) * 0x190;
        func_80030150((s32 *)&((StgMove *)r)->fix, (s16 *)&((StgMove *)r)->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_801115E0);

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

void func_801119D0(StgRec *arg0) {
    u32 flags;
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */

    flags = arg0->fE8;
    if (flags != 0) {
        if (flags & 0x20000000) {
            arg0->f0C = 1;
            arg0->f09 = 2;
            arg0->f66 = func_8001E83C(0, 0, *(s16 *)&arg0->fF0, *(s16 *)&arg0->fF4);
        }
        if (arg0->fE8 & 0x02000000) {
            arg0->f09 = 2;
        }
        flags = arg0->fE8;
        if ((flags & 0x08000000) && (flags & 0x00FFFFFF)) {
            arg0->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_80115E9C[arg0->f09])(arg0);
    func_800341BC((u8 *)arg0 + 0x14 /* PS1-layout */, 0x20, 0, 0x8000, arg0->f01, (u8 *)sub + 0x1C /* PS1-layout */, 0x04080000, 0x800000, 0);
    sub->f1C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80111AE0(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

void func_8002CA10(void *, s32, s32, s32);
extern u32 D_80115EA8[];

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

void func_80111C7C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, D_80115EC0[arg0->f08])(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
}

extern u8 D_80115EB4[];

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

void func_80111E10(StgRec *h) {
    u8 *arg0 = (u8 *)h;

    if (D_800B5334 == PS1_A(arg0)) {
        if (Sce_flag_test(0x635) == 0) {
            func_8001DA8C(0x635);
            arg0[9] = 0;
            arg0[8] = (arg0[8] + 1); /* PS1-layout */
        }
    }
    func_80051B68(arg0, 1, -1, 0);
}

void Camera_move_end_scene_restore(void);
u32 func_8003A13C(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_80063BC8(s32, s32, s32, s32);
extern s8 D_800987B0[];

void func_80111E7C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: word over bytes 0x0C..0x0F */
            func_80063BC8((s32)PS1_A(&arg0->pos), 2, 0, 0xA);
            D_800B5334 = 0;
            arg0->f09 = arg0->f09 + 1;
            return;
        }
        return;
    case 1:
        pl->f448 = 0x30;
        arg0->f09 = arg0->f09 + 1;
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            arg0->f09 = arg0->f09 + 1;
            return;
        }
        break;
    case 3:
        if (func_8003A13C() == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            arg0->f08 = 1;
            arg0->f09 = 0;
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

void Stg_anim_start(StgRec *arg0) {
    StgAnimCmd *c;
    u32 script = D_80116098[((StgAnim *)arg0)->script_id];

    ((StgAnim *)arg0)->entry = script;
    ((StgAnim *)arg0)->script = script;
    /* entry_ticks before ticks_shown and the reads of entry/script after the stores: the order that matches (the stores are re-read, not forwarded) */
    ((StgAnim *)arg0)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)arg0)->entry)->dur;
    ((StgAnim *)arg0)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)arg0)->script);
    ((StgAnim *)arg0)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (func_8011275C((StgAnim *)arg0) != 0) {
        func_800319F4((u8 *)arg0);
    }
    ((StgAnim *)arg0)->f08 = 1;
}

void Stg_anim_palette_step(StgRec *);
void func_80112500(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8011275C((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    Stg_anim_palette_step(arg0);
}

extern u16 D_80116104[]; /* the table of 3 halfwords per entry (start, count, mode): the data is still split in three symbols here, one per column */
extern u16 D_80116106[];
extern u16 D_80116108[];
void func_800176DC(void *src, void *dst, s32 blocks);

void Stg_anim_palette_step(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 sp10[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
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

    kind = arg0->f03;
    start = D_80116104[kind * 3];
    count = D_80116106[kind * 3];
    if (D_80116108[kind * 3] != 0) {
        i = 0;
        if (count != 0) {
            do {
                t = arg0->f0D; /* kept as written: reread `arg0->f0D` x2 cached in a local changes 43 lines (500 -> 496 B) */
                a = PS1_P(u16, *(u32 *)&arg0->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&arg0->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = arg0->f0C;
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
        if (arg0->f0D == 0) {
            func_800176DC(PS1_P(u8, *(u32 *)&arg0->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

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

void func_8011284C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_80112868);

extern u32 D_801161F4[];

void func_80112C00(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801161F4[arg0->f08])(arg0);
}

extern u32 D_800C1C84[];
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

void func_80112DCC(StgRec *arg0) {
    s8 i = 0; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */

    if (*(u16 *)D_800C1C84 /* PS1-layout */ == 0x6F) {
        arg0->f08 = 2;
        return;
    }
    arg0->f0C = -1;
    ((StgMove *)arg0)->pos.x = (s32)((u32)(u16)D_800B51C4[0] << 16) >> 25;
    ((StgMove *)arg0)->pos.z = (s32)((u32)(u16)D_800B51C8[0] << 16) >> 25;
    for (; i < 7; i++) {
        arg0->f0C = i;
        if (PS1_FN(Stg14CheckFn, D_80116208[i])(arg0) != 0 && ((*(u16 *)D_800C1C84 /* PS1-layout */ >> arg0->f0C) & 1) == 0) {
            arg0->f09 = 1;
            arg0->state = 0;
            return;
        }
    }
}

extern u32 D_80098A58;
extern u8 D_80116248[];
extern u8 D_80116224[];
s32 func_80113084(void *, u8 *);

void func_80112ECC(StgRec *arg0) {
    u8 st = arg0->state;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (st) {
    case 0:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgMove *)arg0)->pos.x = (s32)((u32)(u16)pl->pos.x << 16) >> 25;
            ((StgMove *)arg0)->pos.z = (s32)((u32)(u16)pl->pos.z << 16) >> 25;
            if (arg0->f0D == 1) {
                arg0->f0D = 0;
                arg0->state = arg0->state + 1;
            } else if (func_80113084(arg0, &D_80116224[arg0->f0C * 5]) != 0) {
                arg0->state = arg0->state + 1;
            } else {
                arg0->f09 = 0;
                arg0->state = 0;
            }
        }
        break;
    case 1:
        func_80053A08(4, D_80116248[arg0->f0C]);
        if ((0x48 >> arg0->f0C) & 1) {
            pl->fBD |= 0x40;
        }
        *(u16 *)D_800C1C84 /* PS1-layout */ |= (u32)st << arg0->f0C;
        arg0->state = arg0->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            if ((0x48 >> arg0->f0C) & 1) {
                pl->fBD &= 0xBF;
            }
            arg0->f09 = 0;
            arg0->state = 0;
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
s32 func_80113084(void *arg0, u8 *row) {
    StgCellObj *o = (StgCellObj *)arg0;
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

s32 func_80113110(StgRec *arg0) {
    s8 idx = arg0->f0C;
    return func_80113084(arg0, &D_80116224[idx * 5]) != 0;
}

s32 func_80113148(StgRec *arg0) {
    if (func_80113084(arg0, &D_80116224[arg0->f0C * 5]) != 0) {
        if (Sce_flag_test(0x41) != 0) {
            func_8001DA8C(0x5E);
            return 1;
        }
    }
    return 0;
}

s32 func_801131A4(StgRec *arg0) {
    s32 var_v0;
    s8 idx = arg0->f0C;

    if (func_80113084(arg0, &D_80116224[idx * 5]) != 0) {
        func_8001DA8C(0x5DU);
        var_v0 = 1;
    } else {
        var_v0 = 0;
    }
    return var_v0;
}

s32 func_801131F0(StgRec *arg0) {
    s32 var_v0;
    s8 idx = arg0->f0C;

    if (func_80113084(arg0, &D_80116224[idx * 5]) != 0) {
        func_8001DA8C(0x6EU);
        var_v0 = 1;
    } else {
        var_v0 = 0;
    }
    return var_v0;
}

s32 func_8011323C(StgRec *arg0) {
    if (func_80113084(arg0, &D_80116224[arg0->f0C * 5]) != 0) {
        if (Sce_flag_test(0x521) == 0) {
            return 1;
        }
    }
    return 0;
}

s32 func_80113290(StgRec *arg0) {
    if ((Sce_flag_test(0x531U) != 0) || (Sce_flag_test(0x532U) != 0) || (Sce_flag_test(0x533U) != 0)) {
        arg0->f0D = 1;
        return 1;
    }
    return 0;
}

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_func_801132F4.c). The best plain form is 3 differing lines (56 B against 60 B, docs/hard-m7-swfix7.md):
 * the target copies the call result to v1 (`addu v1,v0,zero; beqz v1`) and zeroes the result in the delay slot; cc1 branches on v0 directly.
 *
 * (The tables call it with the record, which it ignores.) Whether scene flag 0x529 is set and the scene record's first byte is 0 (the result is 1 only then, else 0). */
#ifdef NON_MATCHING
s32 func_801132F4(StgRec *rec) {
    if (Sce_flag_test(0x529) != 0) {
        return D_800C4C48[0] == 0;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_8010CB98", func_801132F4);
#endif

s32 func_80113330(void) {
    return 1;
}

u8 *func_800317AC(s32 arg0);
void func_80113338(ObjHdr *arg0) {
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
    func_800319F4((u8 *)arg0);
}
