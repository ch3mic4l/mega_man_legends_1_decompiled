#include "common.h"
#include "ps1ptr.h"
#include "actorhelpers.h"

typedef void ObjFn(u8 *rec);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800426F8);

extern u32 D_8008A0C4[]; /* per signed record byte +0x171, PS1 code address of its handler */

/* Runs the handler D_8008A0C4[+0x171] (a signed byte) on the record. */
void func_80042734(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A0C4[*(s8 *)(arg0 + 0x171)])(arg0); /* PS1-layout: byte 0x171 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042770);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042A40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042B58);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80042DF8);

/* A phase machine on a player record (PS1-layout; the phase is the signed byte +0x178, the row the signed byte +0x171 into the 12-byte rows of D_80089A84,
 * and the animation byte +0x100 is compared with the row's bytes +0..+2). Phase 0: at row byte +0 the phase goes up by 2 and bit 5 of +0x174 is set. Phase 1:
 * func_800320B8 unless +0x174 has bit 2, then func_800423DC gives +0x104 and func_800321C8 starts it; the phase goes up by 1 and bit 5 is set. Phase 2: bits 4 and 5
 * of +0x174 are cleared; with row byte +3 set and the slot halfword at +0x4FA + 8 * row above 0, the phase goes up by 1 and runs phase 3's test at row byte +1
 * plus func_80037664, else up by 2. Phase 3: at row byte +2 the phase goes up by 1; else, if the edge word +0x13A meets the held word +0x11C and +0x175 has bits 0
 * and 2, +0x174 = 0 and +0x177 = 1. Phase 4: +0x103 = -1 clears +0x174 and +0x177 (row other than 0 stops there, row 0 sets +0x44 = 0). For row 0 every step ends
 * with the turn +0x44: D_800C1B93 set clears it; else -0x300 when +0x198 was set (which it clears), or +0x80 up to at most 0; func_80041E90 gets it. */
void func_800320B8(void *, u32, s32);
void func_800321C8(void *, s32, u32, s32);
s32 func_800423DC(u8 *);
void func_80041E90(u8 *rec, s16 a1, s16 a2, s16 a3);
extern u8 D_80089A84[], D_80089A85[], D_80089A86[], D_80089A87[]; /* 12-byte rows by the record byte +0x171: the bytes +0..+3 */
extern u8 D_800C1B93[]; /* inside Game_work (+0x83): a flag byte (outside the gp window) */

void func_80042F78(u8 *rec) {
    s32 phase = *(s8 *)(rec + 0x178);
    s32 idx = *(s8 *)(rec + 0x171);
    u16 held = *(u16 *)(rec + 0x11C);
    s32 r;
    u8 *slots;

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[idx * 12]) {
            rec[0x178] += 2;
            rec[0x174] |= 0x20;
        }
        break;
    case 1:
        if (!(rec[0x174] & 4)) {
            func_800320B8(rec, rec[0xAC], D_80089A84[idx * 12]);
        }
        r = func_800423DC(rec);
        rec[0x104] = r;
        func_800321C8(rec, rec[0x174] & 3, (u8)r, D_80089A84[idx * 12]);
        rec[0x178] += 1;
        rec[0x174] |= 0x20;
        break;
    case 2:
        rec[0x174] &= 0xCF;
        if (D_80089A87[idx * 12] != 0 && *(s16 *)((slots = rec + 0x4FA) + idx * 8) > 0 /* the assignment only steers the register choice */) {
            u8 cur = rec[0x100];

            if (cur != D_80089A85[idx * 12] + func_80037664(rec, idx)) {
                break;
            }
            rec[0x178] += 1;
            goto case3;
        } else {
            rec[0x178] += 2;
        }
        break;
    case 3:
case3:
        if (rec[0x100] == D_80089A86[idx * 12]) {
            rec[0x178] += 1;
        } else if ((held & *(u16 *)(rec + 0x13A)) && (rec[0x175] & 5) == 5) {
            rec[0x174] = 0;
            rec[0x177] = 1;
        }
        break;
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) {
            rec[0x174] = 0;
            rec[0x177] = 0;
            if (idx != 0) {
                return;
            }
            *(s16 *)(rec + 0x44) = 0;
        }
        break;
    }
    if (idx == 0) {
        if (D_800C1B93[0] == 0) {
            if (*(s32 *)(rec + 0x198) != 0) {
                *(s32 *)(rec + 0x198) = 0;
                *(s16 *)(rec + 0x44) = -0x300;
            } else {
                *(s16 *)(rec + 0x44) += 0x80;
                if (*(s16 *)(rec + 0x44) > 0) {
                    *(s16 *)(rec + 0x44) = 0;
                }
            }
            func_80041E90(rec, *(s16 *)(rec + 0x44), 0, 0);
        } else {
            *(s16 *)(rec + 0x44) = 0;
        }
    }
}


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

u8 *func_80031618(void);

void func_80043740(u8 *arg0) {
    u8 *p = func_80031618();

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0x84;
        p[3] = 0;
        *(u16 *)(p + 0x1C) = *(u16 *)(arg0 + 0x14);
        *(u16 *)(p + 0x1E) = *(u16 *)(arg0 + 0x16);
        *(u16 *)(p + 0x20) = *(u16 *)(arg0 + 0x18);
    }
}

extern u32 D_8008A0D8[]; /* per record byte 8, PS1 code address of its handler */
void func_80051BAC(u8 *rec);

void func_800437A8(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A0D8[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
    func_80051BAC(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800437F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043A8C);

void func_80043DF8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043E00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_80043E78);
