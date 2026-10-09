#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

extern u32 D_800D90EC[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D90EC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8840);

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8A88);

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8D28);

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8D74);

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8E8C);
