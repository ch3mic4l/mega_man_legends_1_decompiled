#include "common.h"
#include "ovl/stgrec.h"

extern u8 D_800B51C4[]; /* Player_work + 0x14 (PS1-layout) */
extern u32 D_800D9600;
u32 func_800D9508(StgPos *arg0, StgPos *arg1);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8804);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8928);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8B90);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8D60);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8DF4);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8FEC);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D90B0);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D935C);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D9450);

void func_800D94C0(StgRec *arg0) {
    u32 temp_v0 = func_800D9508((StgPos *)D_800B51C4, &arg0->pos);
    u32 var_v0;

    if (temp_v0 >= 0x1C00U) {
        var_v0 = 0x80;
    } else {
        var_v0 = temp_v0 >> 6;
    }
    D_800D9600 = var_v0;
}

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D9508);

INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D9574);
