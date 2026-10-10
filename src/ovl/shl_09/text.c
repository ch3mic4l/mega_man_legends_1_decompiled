#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"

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

typedef struct {
    u8 b[8];
} ShlVecRaw;

extern ShlVecRaw D_800B5558;
void func_800D9608(s16 *arg0, s32 arg1);

void func_800D947C(ShlSrc *arg0) {
    s16 out[3];
    union {
        ShlVecRaw raw;
        s16 h[4];
    } src;
    union {
        s32 w[3];
        s16 h[6];
    } acc;
    StgFx *temp_v0;
    u8 b2;
    s32 hw;

    src.raw = D_800B5558;
    func_800D9608(out, 0x64);
    acc.w[0] = (s32)(((u32)src.h[0] << 0x10) + ((u32)out[0] << 8));
    acc.w[1] = (s32)(((u32)src.h[1] << 0x10) + ((u32)out[1] << 8));
    acc.w[2] = (s32)(((u32)src.h[2] << 0x10) + ((u32)out[2] << 8));
    temp_v0 = (StgFx *)func_80031598();
    if (temp_v0 != NULL) {
        temp_v0->kind = 1;
        b2 = arg0->b2;
        temp_v0->f3 = 2;
        temp_v0->f2 = b2;
        temp_v0->f0C = arg0->b1;
        hw = acc.h[1];
        *(s16 *)((u8 *)temp_v0 + 0x90) = hw; /* PS1-layout */
        hw = acc.h[3];
        *(s16 *)((u8 *)temp_v0 + 0x92) = hw; /* PS1-layout */
        hw = acc.h[5];
        *(s16 *)((u8 *)temp_v0 + 0x94) = hw; /* PS1-layout */
    }
}


INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", func_800D9570);

extern u16 D_800B5206;
s32 func_80039B80(void);

void func_800D9608(s16 *arg0, s32 arg1) {
    MATRIX m;
    SVECTOR sv;
    VECTOR v;

    sv.vx = func_80039B80();
    sv.vz = 0;
    sv.vy = D_800B5206;
    RotMatrixYXZ(&sv, &m);
    v.vz = 0x1000;
    v.vy = 0x1000;
    v.vx = 0x1000;
    ScaleMatrix(&m, &v);
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix(&m, &sv, &v);
    arg0[0] = (s16) ((s32) (v.vx * arg1) >> 4);
    arg0[1] = (s16) ((s32) (v.vy * arg1) >> 4);
    arg0[2] = (s16) ((s32) (v.vz * arg1) >> 4);
}
