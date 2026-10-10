#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"

extern s8 D_800B56E4;
extern u8 D_800D90F0[];
extern u32 D_800D90E8[];

void func_80051BAC(u8 *rec);

/* The record's byte +8 picks a handler from the table D_800D90E8; the record then goes to func_80051BAC. */
void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D90E8[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_08/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_08/nonmatchings/text", func_800D8AE0);

INCLUDE_ASM("asm/us/ovl/shl_08/nonmatchings/text", func_800D8E38);

/* Spawns an effect record (kind 5, f2 0x80, f3 2, f0E 1) when the allocator has a free one: f0D from the table D_800D90F0 at the byte
 * D_800B56E4, the position from the caller's halfwords 0x14, 0x16 and 0x18. */
void func_800D8F0C(ShlSrc *arg0) {
    StgFx *temp_v0;
    u8 temp_v1;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 5;
        temp_v0->f2 = 0x80;
        temp_v0->f3 = 2;
        temp_v1 = D_800D90F0[D_800B56E4];
        temp_v0->f0E = 1;
        temp_v0->f0D = temp_v1;
        temp_v0->f38.x = arg0->h14;
        temp_v0->f38.y = arg0->h16;
        temp_v0->f38.z = arg0->h18;
    }
}

INCLUDE_ASM("asm/us/ovl/shl_08/nonmatchings/text", func_800D8F98);
