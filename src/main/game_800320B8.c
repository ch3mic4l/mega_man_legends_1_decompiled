#include "common.h"
#include "memmap.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800320B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800321C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800322A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032304);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003234C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800323FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032488);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032538);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800325D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800329D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800331A0);

extern u8 D_800BC728[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 *D_80098A80;

void func_800333A0(void) {
    D_80098A80 = D_800BC728;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800333B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003340C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003346C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800334C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033500);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003354C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033598);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033A28);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033D80);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033EBC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033F04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800341BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003430C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003450C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800346AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80034EB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003545C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800354E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035508);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800355F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035724);

void func_800358E8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800358F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035C90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003606C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036294);

void func_80036470(u8 *arg0) {
    arg0[7] = 0;
}

/* PS1-layout: byte fields at 6, 7 and 0xF of an unidentified record */
void func_80036478(u8 *arg0, u8 arg1, u32 arg2) {
    arg0[6] = arg1;
    arg0[0xF] = arg2 >> 4;
    arg0[7] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003648C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800364B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003697C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800369C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A1C);

void func_80036A78(s16 arg0) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = arg0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A88);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036D40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800371A0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80037440);
