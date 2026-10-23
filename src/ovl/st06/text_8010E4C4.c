#include "common.h"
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
#include "ovl/st06_decls.h"
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010E4C4", func_8010E4C4);

void func_8010EA84(StgRec *r) {
    PL_WORK *pl;
    s16 temp_v0;

    temp_v0 = func_80031D5C(r->f5E, r->f56, r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)r, 0, 0);
        r->f0B = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        func_8001DCD0(0x23D);
        func_8001DCD0(0x23E);
        func_8001DCD0(0x23F);
        func_8001DCD0(0x240);
        func_8001DCD0(0x241);
        func_8001DCD0(0x242);
        r->f08 = 1;
        return;
    }
    func_80032488(r);
}

s32 func_8003B2D4(s32 arg0, s32 arg1);
extern s32 D_800C1B38[], D_800C1B3C[], D_800C1B40[], D_800C1B44[];
extern u8 D_800C1B76;
extern u8 D_800C1B77;

s32 func_8010EB68(void) {
    s32 bad = 0;

    if (func_8003B2D4(6, 0x205) != 3) {
        if (D_800C1B38[0] != 0x1F4) {
            bad = 1;
            func_8001DA8C(0x23DU);
        }
    }
    if (func_8003B2D4(6, 0xFC) != 3) {
        if (D_800C1B3C[0] != 0xC8) {
            bad = 1;
            func_8001DA8C(0x23EU);
        }
    }
    if (func_8003B2D4(6, 0x120) != 3) {
        if (D_800C1B40[0] != 0xFA) {
            bad = 1;
            func_8001DA8C(0x23FU);
        }
    }
    if ((func_8003B2D4(5, 0x26) != 3) && (D_800C1B44[0] != 0xC8)) {
        bad = 1;
        func_8001DA8C(0x240U);
    }
    if (D_800C1B4C[0] != (D_800C1B77 * 0xB4)) {
        bad = 1;
        func_8001DA8C(0x241U);
    }
    if (D_800C1B48[0] != (D_800C1B76 * 0x96)) {
        bad = 1;
        func_8001DA8C(0x242U);
    }
    return bad;
}

extern u32 D_801251F0[];
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);

typedef void StgFnU8(u8 *);

void func_8010ECE8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFnU8, D_801251F0[arg0->f03])((u8 *)arg0);
    if (arg0->fAD != *(u8 *)&arg0->fAC) { /* fAC is s8 in the record; the original reads it unsigned */
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    arg0->fAD = *(u8 *)&arg0->fAC;
}

void func_8010EDEC(u8 *arg0) {
    if (((StgRec *)arg0)->f08 == 0) {
        func_8010EF94((StgRec *)arg0);
        ((StgRec *)arg0)->f08 = (u8)(((StgRec *)arg0)->f08 + 1);
    }
}
