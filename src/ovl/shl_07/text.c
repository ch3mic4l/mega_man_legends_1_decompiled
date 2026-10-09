#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

extern u32 D_800D8C28[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D8C28[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_07/nonmatchings/text", func_800D8840);

INCLUDE_ASM("asm/us/ovl/shl_07/nonmatchings/text", func_800D888C);

void func_800D8C20(void) {}
