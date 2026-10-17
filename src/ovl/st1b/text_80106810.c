#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80106810", func_80106810);

void func_80106A34(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80106810", func_80106A54);

void func_80106AB0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

void func_80106AFC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_80106B48(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_80106B94(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80106BE0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}

void func_80106C2C(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
        return;
    case 1:
        if (*PS1_P(u8, arg0->f98) >= 0x31) {
            func_8002FEA4((u8 *)arg0, -0x40, 0, 0);
        }
        if (*PS1_P(u8, arg0->f98) == 0x45) {
            func_800322A8((u8 *)arg0, 0x19, 0);
            arg0->state++;
        }
        return;
    case 2:
        func_8002FEA4((u8 *)arg0, -0x40, 0, 0);
        break;
    }
}

void func_80106D08(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_80106D54(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E794[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        func_80032488(arg0);
    }
}

void func_80106DBC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80106A54((StgRec *)h);
    }
    func_80106D54((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

void func_80106E14(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFn, D_8010E7B0[((StgRec *)h)->f08])(((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->state != 0) {
        func_80032488(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->state = ((StgRec *)h)->state + 1;
}
