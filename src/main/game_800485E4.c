#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800485E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048620);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048704);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048A40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048A9C);

void func_80048BE4(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048BEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048C60);

s16 func_80048CEC(s32 arg0) {
    return PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)))[arg0];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048D08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048DAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048E18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048E6C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048EA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004920C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80049448);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80049470);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004976C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800497CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80049C24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80049C54);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004A060);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004AC8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004AE88);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004AF28);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B1E0);

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

void func_8004B3C0(Vec3i *arg0) {
    if (arg0 != NULL) {
        s32 x = arg0->x;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = x;
        x = arg0->y;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = x;
        x = arg0->z;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = x;
        return;
    }
    *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
    *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
    *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B414);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B5CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B6AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004BDC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004E304);

int func_8004E488(void) {
    return 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004E490);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004E750);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004EA10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004ECD0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004EF90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004F150);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004F44C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004F8BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004FBE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004FF14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800501E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050400);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050808);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800508BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050970);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050A24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050A90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050AFC);

s32 func_80050B68(s16 *arg0) {
    return arg0[1] != 0;
}

void func_80050B74(s16 *arg0) {
    u8 *p = MEMMAP_PTR(SCRATCHPAD(0xFF));

    if (*p & 0x3) {
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x106)) = 0;
    }
    if (*arg0 > 0) {
        *p = 1;
    } else {
        *p = 2;
    }
}

void func_80050BB4(s16 *arg0) {
    u8 *p = MEMMAP_PTR(SCRATCHPAD(0xFF));

    if (*p & 0xC) {
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10A)) = 0;
    }
    if (arg0[2] > 0) {
        *p = 4;
    } else {
        *p = 8;
    }
}

s32 func_80050BF4(s16 *arg0) {
    if (arg0[1] > 0) {
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x10;
        return 0;
    }
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
    return 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050C2C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800514FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051970);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800519E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051A78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051B40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051B68);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051BAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051BE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051F08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80052528);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80052644);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80052674);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80052970);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80052B04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80053158);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005331C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800534E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800536B0);

/* Five 0xC4-byte slot records at D_800BB6B8 (the Moji_work area): flags word at +0, index at +6, words at +0x48 and
 * +0x6C, a halfword at +0xC2. */
typedef struct {
    u32 flags;
    u8 pad4[2];
    s16 idx;
    u8 pad8[0x40];
    s32 w48;
    u8 pad4C[0x20];
    s32 w6C;
    u8 pad70[0x52];
    u16 sC2;
} MojiSlot;
PS1_LAYOUT(MojiSlot, 0xC4);

extern MojiSlot D_800BB6B8[]; /* unsized: absolute addressing */
extern s32 D_80098960, D_80098A58, D_80098B2C;
void Cd_enqueue_6(s32 arg0);
void Cd_wait_idle(void);
void Cd_enqueue_2(s32 arg0, s32 arg1, s32 arg2);

/* The code reaches the index (+6) and the word at +0x48 through their own symbols, each strided by the record size. */
typedef struct {
    s16 v;
    u8 pad[0xC2];
} SlotHalf;
typedef struct {
    s32 v;
    u8 pad[0xC0];
} SlotWord;
PS1_LAYOUT(SlotHalf, 0xC4);
PS1_LAYOUT(SlotWord, 0xC4);
extern SlotHalf D_800BB6BE[]; /* = D_800BB6B8 + 6 */
extern SlotWord D_800BB700[]; /* = D_800BB6B8 + 0x48 */

void func_80053788(void) {
    s16 i;
    MojiSlot *p;

    Cd_enqueue_6(0x1E);
    Cd_wait_idle();
    i = 0;
    do {
        p = &D_800BB6B8[i];
        D_800BB6B8[i].flags = 0;
        p->w6C = 0;
        D_800BB6BE[i].v = i;
        D_800BB700[i].v = 0;
        i++;
    } while (i < 5);
    D_80098B2C = 0;
    D_80098A58 = 0;
    D_80098960 = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005382C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80053A08);


void func_80053A30(void) {
    MojiSlot *p;
    u32 acc = 0;

    for (p = D_800BB6B8; p < D_800BB6B8 + 5; p++) {
        u32 f = p->flags;
        p->flags = 0;
        p->sC2 = 0xFF;
        acc |= f;
    }
    if (acc & 0x40000) {
        Cd_enqueue_2(0, 1, 0);
    }
    D_80098A58 = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80053AA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80053B40);

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_800542FC(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 1;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_80054310(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 2;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_80054324(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 3;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_80054338(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 4;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_8005434C(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 5;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_80054360(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 6;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_80054374(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 7;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_80054388(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 9;
}

/* PS1-layout: s32 counter at +0x14 of an unidentified record */
void func_8005439C(u8 *arg0) {
    *(s32 *)(arg0 + 0x14) += 11;
}

/* PS1-layout: s32 counter at +0x6C of an unidentified record */
s32 func_800543B0(u8 *arg0) {
    *(s32 *)(arg0 + 0x6C) += 1;
    return 1;
}

/* PS1-layout: s32 counter at +0x6C of an unidentified record */
s32 func_800543C8(u8 *arg0) {
    *(s32 *)(arg0 + 0x6C) += 2;
    return 1;
}

/* PS1-layout: s32 counter at +0x6C of an unidentified record */
s32 func_800543E0(u8 *arg0) {
    *(s32 *)(arg0 + 0x6C) += 3;
    return 1;
}

/* PS1-layout: s32 counter at +0x6C of an unidentified record */
s32 func_800543F8(u8 *arg0) {
    *(s32 *)(arg0 + 0x6C) += 5;
    return 1;
}

s32 func_80054410(u8 *arg0) {
    return arg0[0] | (arg0[1] << 8);
}

u32 func_80054424(u8 *arg0) {
    return (u32)arg0[0] + ((u32)arg0[1] << 8) + ((u32)arg0[2] << 16) + ((u32)arg0[3] << 24);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054450);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005457C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005459C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800545C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054694);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800546B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054700);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054798);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054804);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054874);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800548C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005497C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054A04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054A84);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054AB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054ADC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054B4C);

/* PS1-layout: u32 flags at +0, s32 counter at +0x6C of an unidentified record */
s32 func_80054B88(u32 *arg0) {
    arg0[0] |= 0x08000000;
    arg0[0x6C / 4]++;
    return 1;
}

int func_80054BAC(void) {
    return 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054BEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80054E54);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055304);

/* PS1-layout: u32 flags at +0, s32 counter at +0x6C of an unidentified record */
s32 func_8005531C(u32 *arg0) {
    arg0[0] &= 0xF7FFFFFF;
    arg0[0x6C / 4]++;
    return 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055344);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800553A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800553F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055438);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800554E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800555F4);

/* PS1-layout: u32 flags at +0, s32 counter at +0x6C of an unidentified record */
s32 func_8005563C(u32 *arg0) {
    arg0[0] |= 0x20000000;
    arg0[0x6C / 4]++;
    return 1;
}

/* PS1-layout: u32 flags at +0, s32 counter at +0x6C of an unidentified record */
s32 func_80055660(u32 *arg0) {
    arg0[0] &= 0xDFFFFFFF;
    arg0[0x6C / 4]++;
    return 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055688);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800557B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055868);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055A78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055B14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055BB0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055C1C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055C80);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055CC4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80055CFC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800560D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056128);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056148);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056180);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005619C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800561E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056234);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056280);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800563A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800564C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056558);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056610);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800566CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056778);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056820);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80056D10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800570B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057124);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057144);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057184);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005721C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800572C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057408);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005753C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057574);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800576C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057708);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057744);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800577FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057924);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800579D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057A24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057A94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057AD0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057B24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057B70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057BFC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057C2C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057D00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057D60);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057DB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057DF4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057E50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057FF8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005851C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005861C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058740);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058788);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800587F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058AEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058C08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058C28);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058CC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058D64);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058DB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058DEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058EA0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80058F18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800592FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800594CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059530);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005958C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059660);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059728);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800598C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059B44);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059D20);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059E24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80059E74);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005A598);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005A634);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005A858);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005A874);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005AB78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005ACA8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005B454);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005B5D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005B85C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005B98C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005BC90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005BCE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005BF10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005BFC0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C0E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C150);

extern s8 D_80098830;

void func_8005C218(s8 arg0) {
    D_80098830 = arg0;
}

extern s32 D_80098AF4;

void func_8005C224(s32 arg0) {
    D_80098AF4 = arg0;
}

extern s32 D_800989E0;

void func_8005C230(s32 arg0) {
    D_800989E0 = arg0;
}

extern s32 D_800989EC[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_8005C23C(s32 arg0) {
    D_800989EC[0] = arg0;
}

extern s8 D_800989D4;

void func_8005C24C(s8 arg0) {
    D_800989D4 = arg0;
}

extern u8 D_800BBD78[], D_800BBD9C[], D_800C4C48[]; /* extents unknown; incomplete arrays preserve absolute addressing */
extern s32 D_80098AF0, D_8009800C, D_80098008, D_8009801C;
void func_800177CC(u32 *first, u32 *last); /* zeroes the words first..last inclusive (docs/hard.md) */

void func_8005C258(void) {
    func_800177CC((u32 *)D_800BBD78, (u32 *)(D_800BBD78 + 0xD4)); /* PS1-layout: a 0xD8-byte state block */
    D_800BBD78[0] = 3;
    D_800BBD9C[0] = 3;
    D_80098AF0 = 0;
    D_8009800C = 5;
    D_800C4C48[0] = 0;
    D_80098008 = 0;
    D_8009801C = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C2B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C720);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C75C);

void func_8005C858(void) {
}

void func_8005C860(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C868);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C8A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C978);

void func_8005C9B4(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C9BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005CCF4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005CEFC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D0FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D298);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D39C);

extern u8 D_800BBD84[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_8005D4C0(void) {
    D_800BBD84[0] = 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D4D4);

void func_8005D4E8(void) {
    D_800BBD84[0] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D4F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D528);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D574);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D620);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D6E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D7C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D844);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D87C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D8C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D938);

extern u8 D_800BBD87[]; /* extent unknown; incomplete array preserves absolute addressing */

u8 func_8005D95C(void) {
    return D_800BBD87[0];
}

void func_8005D96C(void) {
}

void func_8005D974(void) {
}

extern u8 D_800BBDAB[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_8005D97C(void) {
    D_800BBDAB[0] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D98C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D9C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D9EC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DA1C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DA78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DAEC);

extern s32 D_800BD3B4[], D_800B7030[], D_800BC9B8[]; /* a 0x280-word buffer ends at D_800BD3B8; extents unknown */
void func_800176DC(void *src, void *dst, s32 blocks); /* copies `blocks` 32-byte blocks */

void func_8005DBB4(s32 arg0) {
    s32 *p;
    s32 n;

    if (arg0 == 0) {
        s32 fill = -1;

        n = 0x27F;
        p = D_800BD3B4;
        do {
            *p-- = fill;
        } while (--n >= 0);
    } else {
        func_800176DC(D_800B7030, D_800BC9B8, 0x50);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DC10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DCB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DCDC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DE28);

extern s16 D_800986F8;
extern s16 D_800986FC;

void func_8005DF3C(void) {
    D_800986F8 = 0;
    D_800986FC = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005DF4C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005E144);

/* a rectangle of unsigned halfwords (x, y, w, h): the fields are loaded unsigned */
typedef struct {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} RectU16;

/* a flat four-point polygon (Psy-Q POLY_F4): 0x18 bytes, tag + colour/code word + four (x, y) */
typedef struct {
    P_TAG tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    s16 x3;
    s16 y3;
} PolyF4;

/* the display buffer struct D_80098934 points to: its ordering table head is at +0x78 */
typedef struct {
    u8 pad0[0x78];
    P_TAG ot;
} DispBuf;

extern u32 D_80098934[]; /* address of a DispBuf; extent unknown, incomplete array preserves absolute addressing */

/* draws a semi-transparent grey rectangle: a POLY_F4 from the scratchpad primitive pointer (+0x70), linked into the
 * ordering table of D_80098934's DispBuf */
void func_8005E9F8(RectU16 *arg0) {
    PolyF4 *p = PS1_P(PolyF4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    DispBuf *buf;
    u32 *disp; /* the extern's address in a local: found with the permuter, it decides where cc1 puts the load */

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p + 1);
    *(u32 *)p = 0x05000000;
    *(u32 *)&p->r0 = 0x2A808080;
    p->x0 = p->x2 = arg0->x;
    p->x1 = p->x3 = arg0->x + arg0->w;
    p->y0 = p->y1 = arg0->y;
    p->y2 = p->y3 = arg0->y + arg0->h;
    disp = D_80098934;
    buf = PS1_P(DispBuf, disp[0]);
    addPrim(&buf->ot, p);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005EAA8);

extern s16 D_800BBD94[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800BBD96[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_8005EBA4(s16 arg0) {
    D_800BBD94[0] = arg0;
}

void func_8005EBB4(s16 arg0) {
    D_800BBD96[0] = arg0;
}

s16 func_8005EBC4(void) {
    return D_800BBD94[0];
}

s16 func_8005EBD4(void) {
    return D_800BBD96[0];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005EBE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005EC34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005EC80);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005ECE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005ED9C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005F210);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005F3D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005F608);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005F9E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005FAE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005FBB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005FDE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005FFBC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800600CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060248);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800602A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800605DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060618);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060B00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060C70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060DB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060E64);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060EC0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80060F84);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061064);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061144);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061224);

void func_80061304(u8 *arg0, s32 arg1, s32 arg2) {
    u8 *a = arg0 + arg1;
    u8 *b = arg0 + arg2;
    u8 tmp = a[0x454];

    a[0x454] = b[0x454];
    b[0x454] = tmp;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061320);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8006147C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061640);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061740);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061840);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061A2C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80061E0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062028);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062118);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8006227C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062368);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062490);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8006259C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800625DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800627D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062880);

extern s32 D_800C4C10[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_800629E0(void) {
    D_800C4C10[0] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800629F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062A50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062B04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062C6C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80062CF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063058);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063334);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063604);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800638D8);

extern s32 D_800987B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800987B4[];
extern s32 D_800987B8[];

void func_80063BA8(void) {
    D_800987B0[0] = 0;
    D_800987B4[0] = 0;
    D_800987B8[0] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063BC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063C30);

extern s32 D_800C3528[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80063EF0(void) {
    s32 *p = D_800C3528;
    s32 i = 0;

    do {
        i++;
        p[0] = 0;
        p[1] = 0;
        p[2] = 0;
        p += 3;
    } while (i < 4);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063F28);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80063FC0);
