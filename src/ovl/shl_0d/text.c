#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

extern u32 D_800D92B4[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D92B4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8840);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8988);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8A6C);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8AB8);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8D08);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D9010);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D91FC);
