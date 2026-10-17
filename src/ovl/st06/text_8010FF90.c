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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_8010FF90);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110398);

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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110498);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110514);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_801106A4);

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
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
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
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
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
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
            sub->f3D = 1;
            sub->f04 |= 0x100;
            return;
        }
        arg0->f09 = 1;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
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

s32 func_80110A54(StgRec *arg0) {
    Bytes8 *d = (Bytes8 *)((u8 *)arg0 + 0x338); /* PS1-layout */

    arg0->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
    *d = *(Bytes8 *)&arg0->f180[0];
    func_800341BC((u8 *)d, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x340 /* PS1-layout */, (u16)arg0->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110AF0);

void func_80110BA4(ObjHdr *h) {
    u8 *temp_s1;
    u8 temp_v1;
    u8 var_a1;

    ((StgRec *)h)->fAD = ((StgRec *)h)->fAC;
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->f15E = 0x4210;
    ((StgRec *)h)->f32E = rand();
    *(u32 *)((u8 *)((StgRec *)h) + 0x360) = SquareRoot0(((StgRec *)h)->f80); /* PS1-layout */
    PS1_FN(StgFn, D_8012524C[((StgRec *)h)->f08])((StgRec *)h);
    temp_v1 = ((StgRec *)h)->fAD;
    var_a1 = ((StgRec *)h)->fAC;
    temp_s1 = (u8 *)h + 0x328; /* PS1-layout */
    if (temp_v1 != var_a1) {
        func_800322A8((u8 *)h, var_a1, 0);
    } else if (((StgRec *)h)->f32C & 0x10) {
        func_80032488(h);
    } else {
        func_800322A8((u8 *)h, temp_v1, *((u8 *)h + 0xA4) /* PS1-layout */);
    }
    if (*(u16 *)(temp_s1 + 4) & 8) { /* PS1-layout */
        func_80111D54((StgRec *)h);
    }
    func_8002CA10((u8 *)h + 0x14, 0x100, 0x200, 0); /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110CFC);

void func_80110E20(StgRec *arg0) {
    u16 temp_a0;
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout */
    if (arg0->f32C & 2) {
        func_80111DF0(arg0);
    }
    PS1_FN(StgFn, D_8012525C[arg0->f09])(arg0);
    temp_a0 = arg0->f32C;
    if (!(temp_a0 & 0x200) && (arg0->f09 != 3)) {
        if ((temp_a0 & 0x80) && (*(u32 *)((u8 *)arg0 + 0x360) < 0x800U)) { /* PS1-layout */
            func_80111A30(arg0);
        } else {
            func_80111AFC(arg0);
        }
    }
    if (*(u16 *)(temp_s1 + 4) & 1) { /* PS1-layout */
        func_80111CF8(arg0);
        arg0->f0B = 0;
        *(u16 *)(temp_s1 + 4) &= 0xFFFE; /* PS1-layout */
    }
    *(u32 *)(temp_s1 + 0x18) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110F18);

void func_801110D8(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout */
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
        if (*(s16 *)(temp_s1 + 0xA) == 0x258) { /* PS1-layout */
            arg0->f00 &= 0xFD;
        }
        break;
    case 1:
        arg0->fAC = 0;
        arg0->f44 = 0xC0;
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        if ((*(s16 *)(temp_s1 + 0xA) == 0) || (*(s16 *)(temp_s1 + 0xA) == 0x578)) { /* PS1-layout */
            arg0->f00 &= 0xFD;
        }
        if (*(s16 *)(temp_s1 + 0xA) == 0x3E8) { /* PS1-layout */
            arg0->f00 |= 2;
        }
        break;
    case 2:
        arg0->fAC = 0xA;
        arg0->f44 = 0xC0;
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        if (*(s16 *)(temp_s1 + 0xA) == 0x44C) { /* PS1-layout */
            arg0->f00 &= 0xFD;
        }
        break;
    }
    *(s16 *)(temp_s1 + 0xA) = (s16)((u16)*(s16 *)(temp_s1 + 0xA) + 1); /* PS1-layout */
}

void func_80111250(StgRec *arg0) {
    arg0->f32C |= 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80111264);
