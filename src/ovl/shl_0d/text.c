#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "memmap.h"
#include "plwork.h"

extern u16 D_800B52CC;
extern u16 D_800B52EC;
s32 func_8004324C(s8 *arg0);

extern u32 D_800D92B4[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D92B4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8840);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8988);

/* The copy of shl_0c's func_800D8D28 (identical code): 0 when the flags share a bit and func_8004324C returns nonzero, else 1. */
s32 func_800D8A6C(void) {
    if (D_800B52CC & D_800B52EC) {
        if (func_8004324C((s8 *)D_800B51B0) != 0) {
            return 0;
        }
    }
    return 1;
}

extern u16 D_800B5206;
extern u8 D_800B5578[];

void func_800D8AB8(StgRec *arg0) {
    MATRIX *temp_s2;
    VECTOR scl;
    SVECTOR ang;
    StgPos tmp;
    s32 temp_v1_3;
    u16 temp_v0;
    u16 temp_v1_2;
    u16 temp_a0;

    temp_s2 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    ang.vx = func_80039B80();
    ang.vy = D_800B5206 & 0xFFF;
    ang.vz = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0xF) << 8;
    RotMatrixYXZ(&ang, temp_s2);
    scl.vz = 0x1000;
    scl.vy = 0x1000;
    scl.vx = 0x1000;
    ScaleMatrix(temp_s2, &scl);
    ang.vx = 0;
    ang.vy = 0;
    ang.vz = -0x1000;
    ApplyMatrix(temp_s2, &ang, &scl);
    arg0->f44 = (s16)((u32)(scl.vx * 0xF) >> 3);
    arg0->f46 = (s16)((u32)(scl.vy * 0xF) >> 3);
    arg0->f48 = (s16)((u32)(scl.vz * 0xF) >> 3);
    tmp = *(StgPos *)D_800B5578;
    ((StgMove *)arg0)->fix.x = (s32)((u32)tmp.x << 16) + (s32)((u32)arg0->f44 << 8);
    ((StgMove *)arg0)->fix.y = (s32)((u32)tmp.y << 16) + (s32)((u32)arg0->f46 << 8);
    ((StgMove *)arg0)->fix.z = (s32)((u32)tmp.z << 16) + (s32)((u32)arg0->f48 << 8);
    temp_v0 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_v1_2 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    ((StgMove *)arg0)->pos.x = temp_v0;
    *(u16 *)&arg0->fAC = temp_v0;
    ((StgMove *)arg0)->pos.y = temp_v1_2;
    arg0->fAE = temp_v1_2;
    ((StgMove *)arg0)->pos.z = temp_a0;
    arg0->fB0 = temp_a0;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f44 = (s16)((s32)(scl.vx * *(s8 *)((u8 *)arg0 + 0xBF)) >> 4); /* PS1-layout */
    arg0->f46 = (s16)((s32)(scl.vy * *(s8 *)((u8 *)arg0 + 0xBF)) >> 4); /* PS1-layout */
    temp_v1_3 = *(s32 *)((u8 *)arg0 + 0xC8); /* PS1-layout */
    arg0->f48 = (s16)((s32)(scl.vz * *(s8 *)((u8 *)arg0 + 0xBF)) >> 4); /* PS1-layout */
    scl.vy = temp_v1_3;
    scl.vx = temp_v1_3;
    scl.vz = *(s8 *)((u8 *)arg0 + 0xBE) * *((u8 *)arg0 + 0xBD); /* PS1-layout */
    ScaleMatrix(temp_s2, &scl);
}

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8D08);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D9010);

s32 func_800D91FC(StgRec *arg0) {
    u8 n;
    u8 i;

    n = *((u8 *)arg0 + 0xBD) >> 3; /* PS1-layout */
    for (i = 0; i < n; i++) { /* narrow u8 count and index, as the original */
        if (*(u32 *)((u8 *)arg0 + 0xCC + i * 8) & ~PSX_TAG_ADDR_MASK) { /* PS1-layout; the top byte of the word */
            return 1;
        }
    }
    return 0;
}
