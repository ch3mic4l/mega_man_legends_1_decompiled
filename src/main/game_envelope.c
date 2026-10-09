#include "common.h"
#include "ps1ptr.h"

/* Prefix of an actor record that the state handlers below touch (PS1-layout): a word at +0x10 that is zero while the handler may change the
 * state, the addresses of four sub-records at +0x24, +0x28, +0x2C, +0x30, and a word at +0x64. */
typedef struct {
    u8 pad0[0x10];
    s32 busy;
    u8 pad14[0x24 - 0x14];
    u32 sub24, sub28, sub2C, sub30;
    u8 pad34[0x64 - 0x34];
    s32 word64;
} StateRec;
PS1_LAYOUT(StateRec, 0x68);

/* Prefix of a sub-record: a byte at +0, two state bytes at +9 and +0xA, a word at +0x1C and a halfword at +0x56 (PS1-layout). */
typedef struct {
    u8 b0;
    u8 pad1[8];
    u8 b9, bA;
    u8 padB[0x1C - 0xB];
    u32 w1C;
    u8 pad20[0x56 - 0x20];
    s16 h56;
} StateSub;
PS1_LAYOUT(StateSub, 0x58);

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

void func_80068344(StateRec *arg0) {
    StateSub *sub;

    if (arg0->busy == 0) {
        sub = PS1_P(StateSub, arg0->sub2C);
        sub->b9 = 1;
        sub->h56 = 0x800;
        sub->b0 |= 2;
        sub->bA = 0;
        sub->w1C = 0xFEA20000;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068388);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006849C);

/* The halfword at +0x186 of the 8-byte entry arg1 of the table at arg0 (PS1-layout): it counts up by 0x421 towards 0x4210 and stops there. */
void func_80068508(u8 *arg0, s32 arg1) {
    s16 *h = (s16 *)(arg0 + arg1 * 8 + 0x186);
    s16 temp_v0 = *h;
    s16 temp_v0_2;

    if (temp_v0 != 0x4210) {
        temp_v0_2 = temp_v0 + 0x421;
        *h = temp_v0_2;
        if (temp_v0_2 == 0x4210) {
            *h = 0x4210;
        }
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006854C);

/* While the record is idle: the sub-record at +0x2C gets state 1, the record's word at +0x64 is cleared and the byte at +0xE of the
 * sub-record at +0x30 is set to -0x80. */
void func_80068728(StateRec *arg0) {
    StateSub *sub;

    if (arg0->busy == 0) {
        sub = PS1_P(StateSub, arg0->sub2C);
        sub->b9 = 1;
        sub->bA = 0;
        arg0->word64 = 0;
        *(s8 *)(PS1_P(u8, arg0->sub30) + 0xE) = -0x80;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068760);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_800687D8);

/* Sets the sub-record at +0x2C to state 4 with its halfword at +0x56 = 0x800, while the record is idle. */
void func_8006885C(StateRec *arg0) {
    StateSub *sub;

    if (arg0->busy == 0) {
        sub = PS1_P(StateSub, arg0->sub2C);
        sub->b9 = 4;
        sub->bA = 0;
        sub->h56 = 0x800;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006888C);

/* Sets the sub-record at +0x2C to state 5, while the record is idle. */
void func_800688BC(StateRec *arg0) {
    StateSub *sub;

    if (arg0->busy == 0) {
        sub = PS1_P(StateSub, arg0->sub2C);
        sub->b9 = 5;
        sub->bA = 0;
    }
}

/* Sets the sub-record at +0x28 to state 7, while the record is idle. */
void func_800688E4(StateRec *arg0) {
    StateSub *sub;

    if (arg0->busy == 0) {
        sub = PS1_P(StateSub, arg0->sub28);
        sub->b9 = 7;
        sub->bA = 0;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_8006890C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068998);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068A24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068AB0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068B3C);

/* Sets the state byte +0xA of the sub-record at +0x24 to 2, while the record is idle. */
void func_80068BC0(StateRec *arg0) {
    if (arg0->busy == 0) {
        PS1_P(StateSub, arg0->sub24)->bA = 2;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068BE4);

/* Sets the sub-record at +0x2C to state 7, while the record is idle. */
void func_80068CB8(StateRec *arg0) {
    StateSub *sub;

    if (arg0->busy == 0) {
        sub = PS1_P(StateSub, arg0->sub2C);
        sub->b9 = 7;
        sub->bA = 0;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068CE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068D64);

void func_80068DA4(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_envelope", func_80068DAC);
