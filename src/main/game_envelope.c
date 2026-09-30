#include "common.h"

extern s16 D_800C3560[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800C3562[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800C3564[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800C356A[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s8 D_800C356C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s8 D_800C356D[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s8 D_800C356E[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s8 D_800C356F[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 D_800C3570[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 D_800C3571[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_800680BC(s8 arg0) {
    D_800C356C[0] = -1;
    D_800C356E[0] = 0x18;
    D_800C356F[0] = arg0;
    D_800C3560[0] = 0;
    D_800C3562[0] = 0;
    D_800C3564[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068120);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068244);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068290);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068344);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068388);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006849C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068508);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006854C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068728);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068760);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_800687D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006885C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006888C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_800688BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_800688E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006890C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068998);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068A24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068AB0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068B3C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068BC0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068BE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068CB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068CE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068D64);

void func_80068DA4(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068DAC);
