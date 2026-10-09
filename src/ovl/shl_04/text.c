#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

extern u32 D_800D8C44[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D8C44[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8840);

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8894);

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D89F8);

void func_800D8ADC(void) {}

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8AE4);
