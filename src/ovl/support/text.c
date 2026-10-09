#include "common.h"
#include "actoranim.h"
#include "ps1ptr.h"

void func_801D9C74(void);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

typedef void SupFn(void);
extern u32 D_801DC174[];
extern u8 D_801DC208;
extern s16 D_801DC210;
extern s16 D_801DC29C;


INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8130);

/* Calls the handler the table D_801DC174 gives for the index byte D_801DC208 (no arguments), then returns the halfword D_801DC210. */
s16 func_801D816C(void) {
    PS1_FN(SupFn, D_801DC174[D_801DC208])();
    return D_801DC210;
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D81B0);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D82DC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8390);

void func_801D8490();
extern s32 D_80098A58;
extern u8 D_801DC2A8;

void func_801D8448(void) {
    if (D_80098A58 >= 0) {
        D_801DC210 = (s16) (s8) D_801DC2A8;
    }
    func_801D8490();
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8490);

void func_80023728();
extern s32 D_801DC214;
extern s32 D_801DC224;
extern s32 D_801DC228;
extern s32 D_801DC22C;

void func_801D8524(void) {
    func_80023728(&D_801DC214, D_801DC224, D_801DC228, D_801DC22C);
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8564);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8594);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D85D4);

void func_801D869C(void *arg0) {
    func_80032488(arg0);
}

void func_801D86BC(void) {}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D86C4);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8704);

/* Once the timer D_801DC29C is set, runs func_800322A8 with it and clears it; otherwise the animation tick. */
void func_801D87CC(void *arg0) {
    s16 *timer;

    timer = &D_801DC29C;
    if (*timer != 0) {
        func_800322A8((u8 *)arg0, *timer, 0);
        *timer = 0;
        return;
    }
    func_80032488(arg0);
}

void func_801D881C(void) {}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8824);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8B68);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8CC8);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8DC0);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8E84);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8F68);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D9388);

void func_801D9504(void) {
    func_801D9C74();
}

void func_801D9524(void) {}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D952C);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D9794);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D99CC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D9C74);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DA7DC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DAB58);

void func_801DB1C0(void) {
    func_801D9C74();
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB1E0);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB2AC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB43C);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB5B8);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB800);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB8F8);

void func_80053A30(void);
s32 func_800665FC(s32 mode);
extern s8 D_801DC209;
extern u8 D_801DC20A;

void func_801DBBE0(void) {
    u8 *state;

    state = &D_801DC20A;
    switch (*state) {
    case 0:
        *state += func_800665FC(1);
        return;
    case 1:
        func_80053A30();
        D_801DC209 = 2;
        *state = 0;
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DBC5C);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DBD78);
