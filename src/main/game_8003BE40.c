#include "common.h"
#include "ps1ptr.h"

extern u8 D_800B51B0[]; /* the player's actor record (PS1-layout; the full overlay is in game_800155A4.c) */
void func_8003BE6C(void *actor, s32 arg1);

void func_8003BE40(s32 arg0) {
    func_8003BE6C(D_800B51B0, arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003BE6C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003C07C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003C2D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003C418);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003C4EC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003C7B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003C88C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003CB20);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003CBF8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003CD4C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003D124);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003D1E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003D6DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003D7D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003D960);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003DA34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003DC5C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003E068);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003E224);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003E4A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003E6B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003E860);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003EB08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003EE68);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003EEC0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F188);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F224);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F288);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F3E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F498);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F4E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F538);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F588);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F5D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F7F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003F97C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003FDA8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003FE1C);

void func_8003FFA8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8003FFB0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800400B8);

void func_80040130(void) {
}

void func_80040138(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040140);

void func_80040170(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040178);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040224);

void func_80040294(void) {
}

void func_8004029C(void) {
}

void func_800402A4(void) {
}

void func_800402AC(void) {
}

void func_800402B4(void) {
}

void func_800402BC(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800402C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8004030C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040380);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800403D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040468);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800404FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040574);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800405F4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040630);

s32 func_800406A8(u8 *arg0) {
    if (*(u16 *) (arg0 + 0x11E) & *(u16 *) (arg0 + 0x138)) {
        arg0[9] = 7;
        *(s16 *) (arg0 + 0xA) = 0;
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800406DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040710);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040764);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040818);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040AEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040B34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040B68);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040E00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040E9C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80040FA8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041044);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800410D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041158);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800411DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800414F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_8004174C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041A44);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041AB0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041B8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041DDC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041E90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041EF4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80041F54);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042044);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042094);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042154);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042208);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042238);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042314);

void func_800423A0(u8 *arg0) {
    arg0[0x174] = 0;
    arg0[0x177] = 0;
    arg0[0x175] &= 0xFE;
    arg0[0x104] = arg0[0xAC];
    arg0[0x100] = arg0[0xA4];
}

void func_800423C8(u8 *arg0) {
    arg0[0x175] |= 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800423DC);

s32 func_80042458(u8 *arg0) {
    switch (arg0[9]) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
        break;
    case 2:
    case 8:
        switch ((s8) arg0[0x112]) {
        case 0:
            return 0x41;
        case 1:
            return 0x43;
        case 3:
            return 0x42;
        }
        return 0x40;
    }
    return 0x40;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_800424D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003BE40", func_80042528);

/* The part of an actor record (PS1-layout) holding 16 halfwords copied from a 32-byte row, and 16 derived ones. */
typedef struct {
    u8 pad0[0x124];
    u16 src[16];
    u16 out[16];
} CornerRec;
PS1_LAYOUT(CornerRec, 0x164);

extern u16 D_8008A04C[]; /* rows of 16 halfwords; extent unknown */

void func_800425FC(CornerRec *rec, s32 row) {
    u16 *p;
    u16 *base;
    u32 i;

    i = 0;
    base = D_8008A04C;
    p = (u16 *)((u8 *)base + (row << 5));
    for (; i < 16; i++) {
        rec->src[i] = *p++;
    }
    rec->out[0] = rec->src[0] | rec->src[1];
    rec->out[1] = rec->src[0];
    rec->out[2] = rec->src[4] | rec->src[5];
    rec->out[3] = rec->src[5];
    rec->out[4] = rec->src[4] | rec->src[5];
    rec->out[5] = rec->src[4];
    rec->out[6] = rec->src[0] | rec->src[1];
    rec->out[7] = rec->src[0];
    rec->out[8] = rec->src[0] | rec->src[1];
    rec->out[9] = rec->src[1];
    rec->out[10] = rec->src[4] | rec->src[5];
    rec->out[11] = rec->src[4];
    rec->out[12] = rec->src[4] | rec->src[5];
    rec->out[13] = rec->src[5];
    rec->out[14] = rec->src[0] | rec->src[1];
    rec->out[15] = rec->src[1];
}
