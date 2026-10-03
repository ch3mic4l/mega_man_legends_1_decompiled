#include "common.h"
#include "ps1ptr.h"

extern u32 D_800820E0[]; /* per-kind tables (rows of addresses, indexed by the record's byte at +3) */
extern u8 D_800979FC[];  /* a block whose address is stored at +0x78 (extent unknown) */
void func_800150E0(u8 *rec, u8 *sub);
void func_8002F9C4(u8 *arg0, u8 *arg1);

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

typedef struct { u8 b[8]; } B8;   /* the 8- and 16-byte records, as the original copies them (B8 byte-aligned, B16 word-aligned) */
typedef struct { u32 w[4]; } B16;
void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
void func_8002FEA4(u8 *arg0, s16 arg1, s16 arg2, s16 arg3);
void func_80014BCC(u8 *rec, u8 *sub);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(u8 *arg0);

/* One step of a stage object's motion record (rec, with its flag group sub at +0x348): copies the previous values (the angle byte +0xAC to +0xAD,
 * sub +0x13 to +0x14, the 8-byte groups at +0x14 and +0x54 and the vector at +0x1C), runs the script step func_80014BCC when the countdown
 * (s16 at sub +6) is 0 and counts it down otherwise, adds the speeds (+0x4C..+0x50) to the velocity (+0x44..+0x48) and either moves the position
 * words (+0x1C..+0x24, 12-bit fixed) and the angles (+0x14..+0x18 from +0x1E..+0x26) when sub +0x12 is set or rotates the offset through
 * func_8002FEA4. Adds the deltas in sub +8..+0xE to +0x56 and +0x158..+0x15C. A live sound request (s8 +0xD, kind s8 +0xE 0..4) plays a
 * sound: kinds 0..2 once the countdown (s8 +0xF) is 0 (restarting it at 0x12, 0xA, 8), kinds 3 and 4 at once and clear the request. Last, copies
 * sub +0x13 to the record's +0x110 when it changed and refreshes the animation with func_80032488 (or func_800322A8 when the angle byte changed). */
void func_800150E0(u8 *rec, u8 *sub) {
    s32 ax, ay, az;

    rec[0xAD] = rec[0xAC];
    sub[0x14] = sub[0x13];
    *(B8 *)(rec + 0x2C) = *(B8 *)(rec + 0x14); /* PS1-layout */
    *(B16 *)(rec + 0x34) = *(B16 *)(rec + 0x1C);
    *(B8 *)(rec + 0x5C) = *(B8 *)(rec + 0x54);
    if (*(s16 *)(sub + 6) == 0) {
        func_80014BCC(rec, sub);
    } else {
        (*(s16 *)(sub + 6))--;
    }
    *(u16 *)(rec + 0x44) += *(u16 *)(rec + 0x4C);
    *(u16 *)(rec + 0x46) += *(u16 *)(rec + 0x4E);
    *(u16 *)(rec + 0x48) += *(u16 *)(rec + 0x50);
    if (sub[0x12] != 0) {
        *(s32 *)(rec + 0x1C) += *(s16 *)(rec + 0x44) << 12;
        *(s32 *)(rec + 0x20) += *(s16 *)(rec + 0x46) << 12;
        *(s32 *)(rec + 0x24) += *(s16 *)(rec + 0x48) << 12;
        ax = *(s16 *)(rec + 0x1E);
        ay = *(s16 *)(rec + 0x22);
        az = *(s16 *)(rec + 0x26);
        *(s16 *)(rec + 0x14) = ax;
        *(s16 *)(rec + 0x16) = ay;
        *(s16 *)(rec + 0x18) = az;
    } else {
        func_8002FEA4(rec, *(s16 *)(rec + 0x44), *(s16 *)(rec + 0x46), *(s16 *)(rec + 0x48));
    }
    *(u16 *)(rec + 0x56) += *(u16 *)(sub + 8);
    *(u16 *)(rec + 0x158) += *(u16 *)(sub + 0xA);
    *(u16 *)(rec + 0x15A) += *(u16 *)(sub + 0xC);
    *(u16 *)(rec + 0x15C) += *(u16 *)(sub + 0xE);
    if (((s8 *)rec)[0xD] != 0) {
        switch ((s8)rec[0xE]) {
        case 0:
            if (((s8 *)rec)[0xF] == 0) {
                func_8001A008(0xD6, 0, 0);
                rec[0xF] = 0x12;
            } else {
                ((s8 *)rec)[0xF]--;
            }
            break;
        case 1:
            if (((s8 *)rec)[0xF] == 0) {
                func_8001A008(0xD7, 0, 0);
                rec[0xF] = 0xA;
            } else {
                ((s8 *)rec)[0xF]--;
            }
            break;
        case 2:
            if (((s8 *)rec)[0xF] == 0) {
                func_8001A008(0xD7, 0, 0);
                rec[0xF] = 8;
            } else {
                ((s8 *)rec)[0xF]--;
            }
            break;
        case 3:
            func_8001A008(0xDA, 0, 0);
            rec[0xD] = 0;
            break;
        case 4:
            func_8001A008(0xD9, 0, 0);
            rec[0xD] = 0;
            break;
        }
    }
    if (sub[0x13] != sub[0x14]) {
        rec[0x110] = sub[0x13];
    }
    if (rec[0xAD] != rec[0xAC]) {
        func_800322A8(rec, rec[0xAC], 0);
    } else {
        func_80032488(rec);
    }
}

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
