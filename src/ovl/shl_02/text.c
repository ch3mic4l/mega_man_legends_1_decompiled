#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D9014[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D9014[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8C4C);

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8DC4);

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8F08);
