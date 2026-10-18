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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010C698);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010CAD8);

void func_8010CC40(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    StgSubTail *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the sub-record at +0x348, viewed as StgSubTail */
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        temp_a1 = arg1 >> 0xC;
        if (temp_a1 & 1) {
            var_v1 = 0x10;
        }
        if (temp_a1 & 2) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    temp_s0->f18 = 0;
    *(s16 *)((u8 *)temp_s0 + 0x1A) = var_v1; /* PS1-layout: the unnamed bytes at +0x1A of StgSubTail (pad1A) */
    *(s16 *)((u8 *)temp_s0 + 0x1C) = 0; /* PS1-layout: the unnamed bytes at +0x1C of StgSubTail (pad1A) */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010CCC8);

void func_8010CD90(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0; /* PS1-layout: arg0 is a u8 * parameter: the record is untyped here */
    } else {
        *(s8 *)(arg0 + 0x107) = -1; /* PS1-layout: arg0 is a u8 * parameter: the record is untyped here */
    }
}

void func_8010CDB0(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0; /* PS1-layout: arg0 is a u8 * parameter: the record is untyped here */
        *(s8 *)(arg0 + 0x103) = 0; /* PS1-layout: arg0 is a u8 * parameter: the record is untyped here */
    } else {
        *(s8 *)(arg0 + 0xFF) = -1; /* PS1-layout: arg0 is a u8 * parameter: the record is untyped here */
        *(s8 *)(arg0 + 0x103) = -1; /* PS1-layout: arg0 is a u8 * parameter: the record is untyped here */
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010CDD8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010CF08);

s32 func_8010CF7C(StgRec *arg0, u32 *arg1) {
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824((u8 *)arg0);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010CFEC);

void func_8010D050(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80125170[arg0->f08])(arg0);
}

void func_8010D0EC(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_8010C5C4();
    func_800322A8((u8 *)arg0, 3, rand() & 3);
    func_8010CDB0((u8 *)arg0, 1U);
    func_8010CD90((u8 *)arg0, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

void func_8010D180(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_8010CF7C(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

void func_8010D1F8(ObjHdr *h) {
    s32 temp_a1;
    u8 temp_v0;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    temp_a1 = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = temp_a1;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, D_80125184[((StgRec *)h)->f03])(((StgRec *)h), temp_a1);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)h)->f09;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = temp_v0 + 1;
}
