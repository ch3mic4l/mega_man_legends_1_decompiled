#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "stgqueue.h"

extern u32 D_800D8C44[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D8C44[arg0->f08])(arg0);
}

void func_800D89F8(void *);

void func_800D8840(StgRec *arg0) {
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(arg0->f0D);
    arg0->f0B = 0;
    arg0->f08 = arg0->f08 + 1;
    func_800D89F8(arg0);
    func_8001A050(0x123, &arg0->pos);
}

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8894);

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D89F8);

void func_800D8ADC(void) {}

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8AE4);
