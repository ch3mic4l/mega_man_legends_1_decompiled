#include "common.h"
#include "ps1ptr.h"

typedef void ObjFn(void *rec);

extern u32 D_8008A08C[]; /* per record byte, PS1 code address of its handler */

void func_800426F8(s8 *arg0) {
    PS1_FN(ObjFn, D_8008A08C[(s8)arg0[0x170]])(arg0); /* PS1-layout: the signed byte +0x170 of the record */
}

extern u32 D_8008A0C4[]; /* per record byte, PS1 code address of its handler */

void func_80042734(s8 *arg0) {
    PS1_FN(ObjFn, D_8008A0C4[(s8)arg0[0x171]])(arg0); /* PS1-layout: the signed byte +0x171 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042770);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042A40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042B58);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042DF8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042F78);

s32 func_8004324C(s8 *arg0) {
    if ((arg0[0x174] & 0xC0) || arg0[0x177]) {
        return 1;
    }
    return 0;
}

extern u32 D_800C1B2C[]; /* inside Game_work (+0x1C) */ /* extent unknown; incomplete array preserves absolute addressing */
s32 func_8004327C(s32 arg0) {
    return -(D_800C1B2C[0] < (u32)-arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043294);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043340);

extern u32 D_8008A0CC[]; /* per record byte, PS1 code address of its handler */

void func_800433C0(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A0CC[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800433FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800434F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800435BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800435F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043740);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800437A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800437F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043A8C);

void func_80043DF8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043E00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043E78);
