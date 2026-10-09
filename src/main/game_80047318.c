#include "common.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"

typedef void ObjFn(void *rec);

extern u32 D_8008A708[]; /* per record byte, PS1 code address of its handler */

void func_80047318(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A708[arg0[8]])(arg0); /* PS1-layout: the byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80047354);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_800476A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_800477A0);

void func_80047BC8(void) {
}

void func_80047BD0(void) {
}

void func_80031988(u8 *arg0);

void func_80047BD8(u8 *arg0) {
    func_80031988(arg0);
}

/* The distance between two points of three halfwords each: SquareRoot0 of the sum of the squared differences. */
s32 func_80047BF8(s16 *arg0, s16 *arg1) {
    s32 dx = arg0[0] - arg1[0];
    s32 dy = arg0[1] - arg1[1];
    s32 dz = arg0[2] - arg1[2];

    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

void func_80047CD8(u8 *arg0);

void func_80047C64(u8 *arg0) {
    func_80047CD8(arg0);
}

extern u8 D_8008A6CC[], D_8008A6CD[], D_8008A6CE[], D_8008A6CF[]; /* not $gp in the asm: [] */
extern u32 D_8008A6C8[];

void func_80047C84(u8 *arg0) {
    arg0[9] = 0;
    arg0[0xA] = D_8008A6CD[0];
    *(u32 *)(arg0 + 0x14) = D_8008A6C8[0];
    arg0[0x22] = D_8008A6CE[0];
    arg0[0x23] = D_8008A6CF[0];
    *(u16 *)(arg0 + 0x24) = D_8008A6CC[0];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80047CD8);

extern u32 D_8008A724[]; /* per record byte, PS1 code address of its handler */

void func_80047D9C(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A724[arg0[8]])(arg0); /* PS1-layout: the byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80047DD8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80047EC8);

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);

void func_80048268(u8 *arg0) {
    func_8001A008(0x8F, 0, 0);
    arg0[0] = 0;
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_800482A8);

extern u32 D_8008A76C[]; /* per record byte, PS1 code address of its handler */

void func_80048354(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A76C[arg0[8]])(arg0); /* PS1-layout: the byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80048390);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80048484);

void func_800485C4(u8 *arg0) {
    func_80031988(arg0);
}
