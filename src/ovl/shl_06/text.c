#include "common.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8804);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8A6C);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8C2C);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8CB8);

/* The copy of shl_03's func_800D8CF4 (identical code): spawns an effect record when the allocator has a free one. */
void func_800D8CC0(ShlSrc *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x83;
        fx->f3 = 1;
        fx->f1C = arg0->h14;
        fx->f1E = arg0->h16;
        fx->f20 = arg0->h18;
    }
}

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8D28);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8DD8);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8E44);
