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

/* Turns f56 (+0x56) by func_80031D5C(f5E, f56, f64) (mask 0xFFF). When the turn is 0 and func_8003A13C() is 0:
 * func_800322A8(record, 0, 0), f0B = 0, clears mask 0x80 of D_800B526D, ORs 2 into the player's f00, func_8001DCD0 with 0x23D
 * to 0x242 and f08 = 1; otherwise func_80032488(record). */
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

/* Returns 1 when any of six checks fails, else 0. Each check that fails calls func_8001DA8C with its id: func_8003B2D4(6, 0x205)
 * != 3 and D_800C1B38[0] != 0x1F4 (0x23D); func_8003B2D4(6, 0xFC) != 3 and D_800C1B3C[0] != 0xC8 (0x23E);
 * func_8003B2D4(6, 0x120) != 3 and D_800C1B40[0] != 0xFA (0x23F); func_8003B2D4(5, 0x26) != 3 and D_800C1B44[0] != 0xC8
 * (0x240); D_800C1B4C[0] != D_800C1B77 * 0xB4 (0x241); D_800C1B48[0] != D_800C1B76 * 0x96 (0x242). */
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

/* A per-frame handler of the record: saves the position, the fixed-point position and the rotation (pos2, fix2, rot2), runs the step the state byte f03 picks from
 * D_801251F0, then starts the animation the byte fAC names when it changed from fAD, else steps it, and, when f00 has bit 2, calls func_8002C8CC with the radius 0x30 (and 0x200). */
void func_8010ECE8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 anim; /* a u8 local: the field fAC itself is loaded signed */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_801251F0[arg0->f03])(arg0);
    anim = arg0->fAC;
    if (arg0->fAD != anim) {
        func_800322A8((u8 *)arg0, anim, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    arg0->fAD = arg0->fAC;
}

/* At mode f08 (+0x08) == 0: func_8010EF94(record) and next mode. */
void func_8010EDEC(StgRec *arg0) {
    if (arg0->f08 == 0) {
        func_8010EF94(arg0);
        arg0->f08 = arg0->f08 + 1;
    }
}
