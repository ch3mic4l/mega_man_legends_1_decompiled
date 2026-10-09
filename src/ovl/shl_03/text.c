#include "common.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8804);

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8A7C);

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8C6C);

/* Spawns an effect record (kind 1, f2 0x83, f3 1) when the allocator has a free one, copying the caller's halfwords 0x14, 0x16 and
 * 0x18 into its f1C, f1E and f20. */
void func_800D8CF4(ShlSrc *arg0) {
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

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8D5C);
