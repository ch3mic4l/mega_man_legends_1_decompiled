#include "common.h"
#include "ps1ptr.h"
#include "psyq/libapi.h"

/* The record D_801F8300 points at (the pointer lives in high RAM, past the EXE image): a go flag, then a value. */
typedef struct {
    s16 go;
    s16 val;
} ThreadMsg;
PS1_LAYOUT(ThreadMsg, 4);

extern s32 D_800979D8;
extern u32 D_801F8300[]; /* one word, the address of a ThreadMsg; incomplete array keeps absolute addressing */
extern u32 D_80098158; /* a code address (the callback func_80012C80 runs); PS1-layout, stored with PS1_A */

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80011C90);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80011F04);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800120A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001215C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800121AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012298);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800122D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012350);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800123FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012424);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001246C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012938);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012988);

INCLUDE_RODATA("asm/us/main/nonmatchings/game", D_80010000);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012A5C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012BC4);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012C80);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012E10);

void func_80012E98(s16 val) {
    ThreadMsg *msg = PS1_P(ThreadMsg, D_801F8300[0]);

    msg->val = val;
    msg->go = 1;
    ChangeTh(TH_HANDLE(0));
}

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012ECC);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012F24);

void func_80012F78(void (*fn)(void)) {
    D_80098158 = PS1_A(fn);
    D_800979D8 = 1;
    ChangeTh(TH_HANDLE(0));
}

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012FA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012FC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012FEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800130D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001319C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800131FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001326C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800133D8);

void func_80013418(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80013420);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80013578);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800135DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800136B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800137D4);

void func_80013890(u8* p) {
    p[0] = 0;
    p[1] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001389C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80013CA0);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80013E0C);

extern s16 D_80098A72[];
void func_80013F60(u8 *arg0) {
    if (D_80098A72[0] == 0) {
        arg0[1]++;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80013F8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80013FB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80014394);

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001456C);
