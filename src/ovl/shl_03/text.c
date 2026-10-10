#include "common.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"

typedef void ShlFn(u8 *);
void func_80051BAC(u8 *rec);
extern u32 D_800D8E34[];

void func_800D8804(u8 *rec) {
    PS1_FN(ShlFn, D_800D8E34[rec[8]])(rec);
    func_80051BAC(rec);
}

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8A7C);

extern s8 D_800B56BC;
extern u8 D_800D8E2C[];

void func_800D8C6C(u8 *rec) {
    StgFx *fx;
    u8 b;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        b = D_800D8E2C[D_800B56BC];
        fx->f0E = 1;
        fx->f0D = b;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}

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
