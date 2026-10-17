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

void func_8012B97C(StgFx *arg0) {
    switch (((StgRec *)arg0)->f09) {
    case 0:
        if (func_8001DA58(0x56) != 0) {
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
            if (func_8001DA58(0x56) != 0) {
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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BB54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BBEC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BD4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BEC4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012C03C);

void func_8012C1B4(StgFx *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012C1C0);

s32 func_8012C228(StgRec *arg0) {
    s32 var_s1;
    u8 temp_v1;

    temp_v1 = arg0->state;
    var_s1 = 0;
    switch (temp_v1) {
    case 0:
        func_800398F8(4, 0x200, 0x400, (u8 *)D_800B51C4);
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

void func_8012C2EC(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1; /* PS1-layout */
            p[2] = 0; /* PS1-layout */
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
