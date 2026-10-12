#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "nearobj.h"
#include "scene.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D9014[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D9014[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8C4C);

extern s8 D_800B5321;
/* Registers a near-object pair for the record: its position doubled minus the copy at +0x2C (a vector on the stack) and the position at +0x14, flag 0xA000 with
 * the constant tag 0x08000005 when bit 6 of the byte +3 is set, else 0x6000 or 0x4000 by the signed byte +0xC, with the player table value (func_800375D4, slot 2;
 * 0x1000 when D_800B5321 is 0) | 0x08000000. */
void func_800D8DC4(StgRec *arg0) {
    s16 sp30[3];
    s32 t;

    t = func_800375D4(D_800B51B0, 2);
    sp30[0] = arg0->pos.x * 2 - *(u16 *)((u8 *)arg0 + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    sp30[1] = arg0->pos.y * 2 - *(u16 *)((u8 *)arg0 + 0x2E); /* PS1-layout */
    sp30[2] = arg0->pos.z * 2 - *(u16 *)((u8 *)arg0 + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        t = 0x1000;
    }
    if (arg0->f03 & 0x40) {
        func_8003430C((u8 *)sp30, 0x20, (u8 *)arg0 + 0x14, 0x20, 0x200, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4, 0x08000005, 0, 0x80);
    } else if (arg0->f0C != 0) {
        func_8003430C((u8 *)sp30, 0x20, (u8 *)arg0 + 0x14, 0x20, 0x200, 0x6000, arg0->f01, (u8 *)arg0 + 0xC4, t | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)sp30, 0x20, (u8 *)arg0 + 0x14, 0x20, 0x200, 0x4000, arg0->f01, (u8 *)arg0 + 0xC4, t | 0x08000000, 0, 0x80);
    }
}

INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8F08);
