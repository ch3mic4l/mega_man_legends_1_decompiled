#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D8F50[];

void func_800D8804(StgHdlRec *arg0) {
    PS1_FN(StgHdlFn, D_800D8F50[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8A88);

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8BE8);

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8E48);
