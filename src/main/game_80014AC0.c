#include "common.h"
#include "ps1ptr.h"

extern u32 D_800820E0[]; /* per-kind tables (rows of addresses, indexed by the record's byte at +3) */
extern u8 D_800979FC[];  /* a block whose address is stored at +0x78 (extent unknown) */
void func_800150E0(u8 *rec, u8 *sub);
void func_8002F9C4(u8 *arg0, s32 arg1);

/* Sets up a stage object record: marks it live (bit 1 of byte 0), loads the stage bank, clears the position/velocity words and looks
 * up the record's data pointer in the table of its kind (s8 at +0xC) by its index (+3). A record without data goes straight to step 2;
 * otherwise the flag group is cleared and the record steps to 1 and runs func_800150E0. */
void func_80014AC0(u8 *arg0, u8 *arg1) {
    u32 *row;
    u32 data;

    arg0[0] |= 2;
    func_8002F9C4(arg0, 0);
    *(u32 *)(arg0 + 0x158) = 0x4000400; /* PS1-layout */
    *(u32 *)(arg0 + 0x15C) = 0x42100400;
    *(u32 *)(arg0 + 0x78) = PS1_A(D_800979FC);
    *(s16 *)(arg0 + 0x54) = 0;
    *(s16 *)(arg0 + 0x58) = 0;
    *(s32 *)(arg0 + 0x64) = 0;
    *(s32 *)(arg0 + 0x44) = 0;
    *(s32 *)(arg0 + 0x48) = 0;
    *(s32 *)(arg0 + 0x4C) = 0;
    *(s32 *)(arg0 + 0x50) = 0;
    *(s32 *)(arg0 + 0x54) = 0;
    *(s32 *)(arg0 + 0x58) = 0;
    *(s32 *)(arg0 + 0x10) = 0;
    row = PS1_P(u32, D_800820E0[(s8)arg0[0xC]]);
    data = row[arg0[3]];
    *(u32 *)arg1 = data;
    if (data == 0) {
        arg0[8] = 2;
    } else {
        *(s16 *)(arg1 + 4) = 0;
        *(s16 *)(arg1 + 6) = 0;
        *(s16 *)(arg1 + 8) = 0;
        arg1[0x12] = 0;
        arg0[0xAC] = 0xFF;
        arg1[0x13] = 0xFF;
        *(s16 *)(arg1 + 0xA) = 0;
        *(s16 *)(arg1 + 0xC) = 0;
        *(s16 *)(arg1 + 0xE) = 0;
        arg0[8]++;
        func_800150E0(arg0, arg1);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80014AC0", func_80014BCC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80014AC0", func_800150E0);

void func_80031824(u8 *arg0);

void func_800153CC(u8 *arg0) {
    func_80031824(arg0);
}

typedef void ActFn(u8 *rec, u8 *sub);
extern u32 D_80082104[]; /* per-kind handler addresses (PS1-layout: code addresses are u32) */

/* Runs the handler for the record's kind (byte at +8), passing the record and its flag group at +0x348. */
void func_800153EC(u8 *arg0) {
    PS1_FN(ActFn, D_80082104[arg0[8]])(arg0, arg0 + 0x348); /* PS1-layout: the group at +0x348 */
}

extern s16 D_80098A72[]; /* the fade-in countdown the title states wait on */
u8 *func_80031418(void);
void func_8002EE90(s32 a, s32 b);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared scalar D_80098A72 (outside the gp window); kept FUNCTIONAL per the [] ruling. */
/* The scene start object's sub-state machine (s16 at +0xA): step 0 (once D_80098A72 is 0) spawns 16 pool records and sets the
 * 0x12C-frame countdown (s16 at +6); step 1 counts it down, then plays a sound and advances the index at +8 (0..8); step 2 waits for
 * D_80098A72 and, for kinds 4, 5 and 6, goes back to step 0. */
void func_80015428(u8 *arg0) {
    s32 i;
    u8 *p;
    s32 kind;

    switch (*(s16 *)(arg0 + 0xA)) { /* PS1-layout */
    case 0:
        if (D_80098A72[0] == 0) {
            for (i = 0; i < 16; i++) {
                p = func_80031418();
                if (p != 0) {
                    p[0] = 1;
                    p[3] = i;
                    p[2] = 0;
                    *(u16 *)(p + 4) = 0;
                    *(s32 *)(p + 0xC) = 0;
                    p[0xC] = *(u16 *)(arg0 + 8);
                }
            }
            *(s16 *)(arg0 + 6) = 0x12C;
            *(s16 *)(arg0 + 0xA) += 1;
        }
        break;
    case 1:
        if (*(s16 *)(arg0 + 6) == 0) {
            func_8002EE90(2, 0x80);
            *(s16 *)(arg0 + 8) += 1;
            if (*(s16 *)(arg0 + 8) >= 9) {
                *(s16 *)(arg0 + 8) = 0;
            }
            *(s16 *)(arg0 + 0xA) += 1;
        } else {
            *(s16 *)(arg0 + 6) -= 1;
        }
        break;
    case 2:
        if (D_80098A72[0] == 0) {
            kind = arg0[0];
            if ((u32)(kind - 4) < 2 || (s8)kind == 6) {
                *(s16 *)(arg0 + 0xA) = 0;
            }
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80014AC0", func_80015428);
#endif
