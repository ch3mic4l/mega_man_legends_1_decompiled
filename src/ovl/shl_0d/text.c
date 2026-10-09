#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

extern u8 D_800B51B0[]; /* Player_work: the player's actor record (PS1-layout; game_8003BE40.c) */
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

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8AB8);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8D08);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D9010);

INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D91FC);
