#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"

extern u32 D_800D9730[];
u8 *func_80031598(void);

/* The effect dispatcher: clears bit 7 of the record's byte +3 and calls the handler the table D_800D9730 gives for the rest. */
void func_800D8804(StgFx *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f3 & 0x7F;
    arg0->f3 = temp_v0;
    PS1_FN(StgFxFn, D_800D9730[temp_v0])(arg0);
}

extern u32 D_800D973C[];

void func_800D8848(StgRec *arg0) {
    PS1_FN(StgFn, D_800D973C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8884);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D896C);

extern u32 D_800D9744[];

void func_800D8A5C(StgRec *arg0) {
    PS1_FN(StgFn, D_800D9744[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8A98);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8C64);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8D68);

extern u32 D_800D9750[];

void func_800D8E2C(StgRec *arg0) {
    PS1_FN(StgFn, D_800D9750[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8E68);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8EDC);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D8F50);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D922C);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D9398);

/* Spawns an effect record (kind 1, f3 1) when the allocator has a free one: f2 from the caller's byte 2, f0C from its byte 1. */
void func_800D942C(ShlSrc *arg0) {
    StgFx *temp_v0;
    u8 temp_v1;

    temp_v0 = (StgFx *)func_80031598();
    if (temp_v0 != NULL) {
        temp_v0->kind = 1;
        temp_v1 = arg0->b2;
        temp_v0->f3 = 1;
        temp_v0->f2 = temp_v1;
        temp_v0->f0C = arg0->b1;
    }
}

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D947C);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D9570);

INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D9608);
