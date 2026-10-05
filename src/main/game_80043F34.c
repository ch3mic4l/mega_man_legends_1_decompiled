#include "common.h"
#include "ps1ptr.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80043F34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80043F70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800441CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004441C);

void func_8004492C(void) {
}

void func_80044934(void) {
}

void func_80031988(u8 *arg0);

void func_8004493C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004495C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044998);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044A00);

void func_80044A80(u8 *arg0) {
    *arg0 = 0;
    func_80031988(arg0);
}

void func_80044AA0(void) {
}

void func_80044AA8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044AB0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044AEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044BA0);

typedef void ObjFn(u8 *rec);

extern u32 D_8008A258[]; /* per f08 of the record: PS1 code address of its handler */

void func_80044C58(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A258[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044C94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044D5C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044E50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044F44);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045038);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045074);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800450B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045170);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045238);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045274);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045338);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045400);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004548C);

void func_8004557C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004559C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045608);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045650);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004569C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800456D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045750);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045918);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004594C);

void func_80045980(u8 *arg0) {
    func_80031988(arg0);
}

void func_800459A0(u8 *arg0) {
    *(s16 *)(arg0 + 0x2E) = -0x28;
    *(s16 *)(arg0 + 0x34) = 5;
    arg0[8]++;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800459C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045A7C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045AB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045BC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045CE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045FE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046008);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004602C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800461A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004622C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046438);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800465C8);

void func_8004674C(u8 *arg0) {
    func_80031988(arg0);
}

void func_8004676C(u8 *arg0) {
    *(s16 *)(arg0 + 0x2E) = -0x28;
    *(s16 *)(arg0 + 0x34) = 5;
    arg0[8]++;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004678C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046848);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046890);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800469A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046A0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046B34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046F38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80047148);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80047228);
