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
#include "ovl/stganim.h"
#include "gte.h"
#include "ovl/st1a_decls.h"
extern u8 D_800B526D[]; /* an array here (one shared address register); text_80103CB8.c reads it as a byte */

void func_8012B97C(StgFx *arg0) {
    switch (((StgRec *)arg0)->f09) {
    case 0:
        if (Sce_flag_test(0x56) != 0) {
            ((StgRec *)arg0)->f08 = 1;
        } else {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 1:
        if (D_800C1C8A[0] & 0x40) {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 1);
            D_800C1C8A[0] &= 0xFFBF;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x56) != 0) {
                func_8001A008(0x208, 0, 0);
                ((StgRec *)arg0)->state = 0;
                ((StgRec *)arg0)->f1C = 0;
                ((StgRec *)arg0)->f09 += 1;
            } else {
                D_800B526D[0] &= 0xBF;
                ((StgRec *)arg0)->f09 = 1;
            }
        }
        return;
    case 4:
        if (func_8012C228((StgRec *)arg0) != 0) {
            func_8001A008(0x209, 0, 0);
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C1C8C[0] = 1;
            func_80053A08(0, 0x1D);
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    }
}

typedef struct { u8 b[4]; } StgBlob4; /* alignment 1: the copy is a lwl/lwr/swl/swr pair */
extern StgBlob4 D_801006E4; /* the rodata word 0x0104FEFE (INCLUDE_RODATA below) */
s32 func_8012C1C0(StgRec *arg0, StgBlob4 *arg1);

/* The step of a state-1 object that waits on scene flag 0x35: with the flag clear, func_8012C1C0 (which gets a copy of the four bytes D_801006E4) decides; on a nonzero answer
 * (or with the flag set) the scene flag 0x604 is set, bit 1 of the halfword D_800C1C8A is set and the object goes to state 1. */
void func_8012BB54(StgFx *arg0) {
    StgBlob4 sp10 = D_801006E4;

    if (Sce_flag_test(0x35) == 0) {
        if (func_8012C1C0((StgRec *)arg0, &sp10) == 0) {
            return;
        }
        func_8001DA8C(0x604);
    }
    D_800C1C8A[0] |= 1;
    ((StgRec *)arg0)->f08 = 1;
}

extern StgBlob4 D_801006E8; /* the rodata word copied to sp10 (INCLUDE_RODATA below) */

void func_8012BBEC(StgFx *arg0) {
    StgBlob4 sp10 = D_801006E8;

    switch (((StgRec *)arg0)->f09) {
    case 0:
        if (Sce_flag_test(0x6D) != 0) {
            ((StgRec *)arg0)->f08 = 1;
        } else if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
                ((StgRec *)arg0)->f09 += 1;
            } else {
                ((StgRec *)arg0)->f09 = 0;
            }
        }
        return;
    case 2:
        func_80053A08(0, 0x1B);
        D_800B526D[0] |= 0x40;
        func_8001DA8C(0x6D);
        ((StgRec *)arg0)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    }
}

extern StgBlob4 D_801006EC; /* the rodata word copied to sp10 (INCLUDE_RODATA below) */

void func_8012BD4C(StgFx *arg0) {
    StgBlob4 sp10 = D_801006EC;

    switch (((StgRec *)arg0)->f09) {
    case 0:
        if ((D_800C1C8A[0] & 8) || (Sce_flag_test(0x56) != 0)) {
            D_800C1C8A[0] |= 8;
            ((StgRec *)arg0)->f08 = 1;
        } else if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
                ((StgRec *)arg0)->f09 += 1;
            } else {
                ((StgRec *)arg0)->f09 = 0;
            }
        }
        return;
    case 2:
        func_80053A08(4, 6);
        D_800C1C8A[0] |= 8;
        ((StgRec *)arg0)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    }
}

extern StgBlob4 D_801006F0; /* the rodata word copied to sp10 (INCLUDE_RODATA below) */

void func_8012BEC4(StgFx *arg0) {
    StgBlob4 sp10 = D_801006F0;

    switch (((StgRec *)arg0)->f09) {
    case 0:
        if ((D_800C1C8A[0] & 0x10) || (Sce_flag_test(0x56) != 0)) {
            D_800C1C8A[0] |= 0x10;
            ((StgRec *)arg0)->f08 = 1;
        } else if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
                ((StgRec *)arg0)->f09 += 1;
            } else {
                ((StgRec *)arg0)->f09 = 0;
            }
        }
        return;
    case 2:
        func_80053A08(4, 8);
        D_800C1C8A[0] |= 0x10;
        ((StgRec *)arg0)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    }
}

extern StgBlob4 D_801006F4; /* rodata word, copied to the stack like D_801006E4 */

void func_8012C03C(StgFx *arg0) {
    StgBlob4 sp10 = D_801006F4;

    switch (((StgRec *)arg0)->f09) {
    case 0:
        if (!(D_800C1C8A[0] & 0x20)) {
            if (Sce_flag_test(0x56) != 0) {
                D_800C1C8A[0] |= 0x24;
                ((StgRec *)arg0)->f08 = 1;
                return;
            }
            if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
                ((StgRec *)arg0)->f09 += 1;
            }
        } else {
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x00800000)) {
            if (func_8012C1C0((StgRec *)arg0, &sp10) != 0) {
                ((StgRec *)arg0)->f09 += 1;
            } else {
                ((StgRec *)arg0)->f09 = 0;
            }
        }
        return;
    case 2:
        func_80053A08(4, 7);
        D_800C1C8A[0] |= 0x20;
        ((StgRec *)arg0)->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x00800000)) {
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    }
}

/* Sets f08 of arg0 to 1. */
void func_8012C1B4(StgFx *arg0) {
    arg0->f08 = 1;
}

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1a_func_8012C1C0.c). The best hand form of this C is 15 differing lines (104 B, permuter score 395; a
 * permuter run of 4 x 10-25 min reached 120 only with a form that is not an honest one: docs/hard-m7-sweep71.md), register choices only.
 *
 * Whether the player (D_800B51C4, D_800B51C8: x and z, 512 units to the cell) is inside the box the four bytes of the blob describe, in cells: the player's cell minus the signed low corner
 * (b[0] for x, b[1] for z), taken as 16 bits, is below the extent (b[2] for x, b[3] for z). The z test runs only when the x test passes; returns 1 for inside, else 0; arg0 is not used. */
#ifdef NON_MATCHING
s32 func_8012C1C0(StgRec *rec, StgBlob4 *rect) {
    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012C1C0);
#endif

/* Switch on arg0->state. State 0: calls func_800398F8(4, 0x200, 0x400, D_800B51C4) and increments
 * state. State 1: only when D_800A395F is 0, sets the result to 1 if f1C (compared unsigned) is >=
 * 0x5A, otherwise resets state to 0. After the switch f1C is always incremented; returns the
 * result (0 unless set above). */
s32 func_8012C228(StgRec *arg0) {
    s32 var_s1;
    u8 temp_v1;

    temp_v1 = arg0->state;
    var_s1 = 0;
    switch (temp_v1) {
    case 0:
        func_800398F8(4, 0x200, 0x400, (s16 *)D_800B51C4);
        arg0->state = (u8)(arg0->state + 1);
        break;
    case 1:
        if (D_800A395F == 0) {
            if ((u32)arg0->f1C >= 0x5AU) {
                var_s1 = 1;
            } else {
                arg0->state = 0;
            }
        }
        break;
    }
    arg0->f1C = arg0->f1C + 1;
    return var_s1;
}

/* Walks i from 0x1F down to 0 calling func_800317AC(i); for the first non-NULL result sets its
 * flag to 1 and kind to 0 and stops. Then (always) calls func_800319F4(arg0). */
void func_8012C2EC(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            ((ObjHdr *)p)->flag = 1;
            ((ObjHdr *)p)->kind = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)arg0);
}

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006E4);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006E8);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006EC);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006F0);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006F4);
