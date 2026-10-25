#include "common.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "ps1ptr.h"
#include "objhdr.h"
#include "actoranim.h"

extern u32 D_800820E0[]; /* per-kind tables (rows of addresses, indexed by the record's byte at +3) */
extern u8 D_800979FC[];  /* a block whose address is stored at +0x78 (extent unknown) */
void func_800150E0(u8 *rec, u8 *sub);
void func_8002F9C4(u8 *rec, u8 *arg1);

/* Sets up a stage object record: marks it live (bit 1 of byte 0), loads the stage bank, clears the position/velocity words and looks
 * up the record's data pointer in the table of its kind (s8 at +0xC) by its index (+3). A record without data goes straight to step 2;
 * otherwise the flag group is cleared and the record steps to 1 and runs func_800150E0. */
void func_80014AC0(u8 *rec, u8 *sub) {
    u32 *script_row;
    u32 script;

    rec[0] |= 2;
    func_8002F9C4(rec, 0);
    *(u32 *)(rec + 0x158) = 0x4000400; /* PS1-layout */
    *(u32 *)(rec + 0x15C) = 0x42100400;
    *(u32 *)(rec + 0x78) = PS1_A(D_800979FC);
    *(s16 *)(rec + 0x54) = 0;
    *(s16 *)(rec + 0x58) = 0;
    *(s32 *)(rec + 0x64) = 0;
    *(s32 *)(rec + 0x44) = 0;
    *(s32 *)(rec + 0x48) = 0;
    *(s32 *)(rec + 0x4C) = 0;
    *(s32 *)(rec + 0x50) = 0;
    *(s32 *)(rec + 0x54) = 0;
    *(s32 *)(rec + 0x58) = 0;
    *(s32 *)(rec + 0x10) = 0;
    script_row = PS1_P(u32, D_800820E0[(s8)rec[0xC]]);
    script = script_row[rec[3]];
    *(u32 *)sub = script;
    if (script == 0) {
        rec[8] = 2;
    } else {
        *(s16 *)(sub + 4) = 0;
        *(s16 *)(sub + 6) = 0;
        *(s16 *)(sub + 8) = 0;
        sub[0x12] = 0;
        rec[0xAC] = 0xFF;
        sub[0x13] = 0xFF;
        *(s16 *)(sub + 0xA) = 0;
        *(s16 *)(sub + 0xC) = 0;
        *(s16 *)(sub + 0xE) = 0;
        rec[8]++;
        func_800150E0(rec, sub);
    }
}

/* Runs a stage object's motion script until a step ends it. sub holds the script's address (u32 at +0), the read index in halfwords (u16 at +4)
 * and the countdown (s16 at +6); rec is the object record. Each step is an opcode halfword (1..27) and its operand halfwords: the position and
 * angle setters (1..4: +0x14/+0x16/+0x18 and the 16.16 words +0x1C/+0x20/+0x24 made from them), the speed and offset setters (5..12), the
 * deltas kept in sub (+8, +0xA, +0xC, +0xE), the move-by-angle flag (sub +0x12), the sound request (+0xD/+0xE/+0xF), the three halfwords
 * at +0x158, a jump (26) and a stop that puts the record in state 2 (27). Opcode 0 ends the step: the countdown becomes the operand - 1.
 * An opcode outside 0..27 loops on the same word. The script address and the index are read again at every use, as the asm does, and case 27 comes
 * before case 26 as the asm lays them out (case 26's index store is the one the other cases' stores cross-jump into). */
/* The start of the object's motion state (sub, at +0x348 of the record; it goes on: +0x14 keeps the previous +0x13, see func_800150E0): the script address,
 * the read index in halfwords, the countdown, the deltas, the move-by-angle flag. */
typedef struct {
    u32 code;       /* the script (a PS1 address) */
    u16 pc;         /* the read index, in halfwords */
    s16 wait;       /* the countdown of the step */
    u16 d8, dA, dC, dE; /* the deltas of opcodes 13, 23, 24, 25 */
    u8 pad10[2];
    u8 by_angle;    /* opcodes 15 / 16 */
    u8 b13;         /* opcode 14 */
} MotionSub;
PS1_LAYOUT(MotionSub, 0x14);
#define OP_PC (ms->pc)
#define OP_ARG(k) (PS1_P(u16, ms->code)[OP_PC + (k)]) /* the script address and the index read again at each use, as the asm does */
void Motion_script_run(u8 *rec, u8 *sub) {
    MotionSub *ms = (MotionSub *)sub;

    while (PS1_P(s16, ms->code)[OP_PC] != 0) { /* the opcode read as signed */
        switch ((s16)OP_ARG(0)) {
        /* PS1-layout: rec +0x14..+0x18 the position halfwords, +0x1C..+0x24 their 16.16 words, +0x44..+0x56 the speeds and offsets, +0xAC, +0xD..+0xF the sound
         * request, +0x158..+0x15C, +8 the state */
        case 1:
            *(u16 *)(rec + 0x14) = OP_ARG(1);
            *(u16 *)(rec + 0x16) = OP_ARG(2);
            *(u16 *)(rec + 0x18) = OP_ARG(3);
            *(s32 *)(rec + 0x1C) = *(s16 *)(rec + 0x14) << 16;
            *(s32 *)(rec + 0x20) = *(s16 *)(rec + 0x16) << 16;
            *(s32 *)(rec + 0x24) = *(s16 *)(rec + 0x18) << 16;
            OP_PC += 4;
            break;
        case 2:
            *(u16 *)(rec + 0x14) = OP_ARG(1);
            *(s32 *)(rec + 0x1C) = *(s16 *)(rec + 0x14) << 16;
            OP_PC += 2;
            break;
        case 3:
            *(u16 *)(rec + 0x16) = OP_ARG(1);
            *(s32 *)(rec + 0x20) = *(s16 *)(rec + 0x16) << 16;
            OP_PC += 2;
            break;
        case 4:
            *(u16 *)(rec + 0x18) = OP_ARG(1);
            *(s32 *)(rec + 0x24) = *(s16 *)(rec + 0x18) << 16;
            OP_PC += 2;
            break;
        case 5:
            rec[0xAC] = OP_ARG(1);
            OP_PC += 2;
            break;
        case 6:
            *(u16 *)(rec + 0x44) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 7:
            *(u16 *)(rec + 0x4C) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 8:
            *(u16 *)(rec + 0x46) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 9:
            *(u16 *)(rec + 0x4E) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 10:
            *(u16 *)(rec + 0x48) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 11:
            *(u16 *)(rec + 0x50) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 12:
            *(u16 *)(rec + 0x56) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 13:
            ms->d8 = OP_ARG(1);
            OP_PC += 2;
            break;
        case 14:
            ms->b13 = OP_ARG(1);
            OP_PC += 2;
            break;
        case 15:
            ms->by_angle = 0;
            OP_PC += 1;
            break;
        case 16:
            ms->by_angle = 1;
            OP_PC += 1;
            break;
        case 17:
            rec[0xD] = 1;
            rec[0xE] = OP_ARG(1);
            rec[0xF] = 0;
            OP_PC += 2;
            break;
        case 18:
            rec[0xD] = 0;
            OP_PC += 1;
            break;
        case 19:
            *(u16 *)(rec + 0x158) = OP_ARG(1);
            *(u16 *)(rec + 0x15A) = OP_ARG(2);
            *(u16 *)(rec + 0x15C) = OP_ARG(3);
            OP_PC += 4;
            break;
        case 20:
            *(u16 *)(rec + 0x158) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 21:
            *(u16 *)(rec + 0x15A) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 22:
            *(u16 *)(rec + 0x15C) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 23:
            ms->dA = OP_ARG(1);
            OP_PC += 2;
            break;
        case 24:
            ms->dC = OP_ARG(1);
            OP_PC += 2;
            break;
        case 25:
            ms->dE = OP_ARG(1);
            OP_PC += 2;
            break;
        case 27:
            rec[8] = 2;
            return;
        case 26:
            OP_PC = OP_ARG(1);
            break;
        }
    }
    ms->wait = OP_ARG(1) - 1;
    OP_PC += 2;
}
#undef OP_ARG
#undef OP_PC

typedef struct { u8 b[8]; } B8;   /* the 8- and 16-byte records, as the original copies them (B8 byte-aligned, B16 word-aligned) */
typedef struct { u32 w[4]; } B16;
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void Motion_script_run(u8 *rec, u8 *sub);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

/* One step of a stage object's motion record (rec, with its flag group sub at +0x348): copies the previous values (the angle byte +0xAC to +0xAD,
 * sub +0x13 to +0x14, the 8-byte groups at +0x14 and +0x54 and the vector at +0x1C), runs the script step Motion_script_run when the countdown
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
        Motion_script_run(rec, sub);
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


/* A stage-object handler that only frees the record's slot of the 0x3C0-byte pool (func_80031824); the flag group `sub` is not used. */
void func_800153CC(u8 *rec, u8 *sub) {
    func_80031824(rec);
}

typedef void ActFn(u8 *rec, u8 *sub);
extern u32 D_80082104[]; /* per-kind handler addresses (PS1-layout: code addresses are u32) */

/* Runs the handler for the record's kind (byte at +8), passing the record and its flag group at +0x348. */
/* An ObjCall handler (D_800808A0[0], the +0x58 table): the slot is viewed as bytes inside. */
void func_800153EC(ObjHdr *h) {
    PS1_FN(ActFn, D_80082104[((u8 *)h)[8]])((u8 *)h, (u8 *)h + 0x348); /* PS1-layout: the group at +0x348 */
}

extern s16 D_80098A72[]; /* the fade-in countdown the title states wait on */
u8 *func_80031418(void);
void func_8002EE90(s32 a, s32 b);

/* The scene start object's sub-state machine (s16 at +0xA): step 0 (once D_80098A72 is 0) spawns 16 pool records and sets the
 * 0x12C-frame countdown (s16 at +6); step 1 counts it down, then plays a sound and advances the index at +8 (0..8); step 2 waits for
 * D_80098A72 and, for kinds 4, 5 and 6, goes back to step 0.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared scalar D_80098A72 (outside the gp
 * window), the form docs/compiler.md ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only
 * for that declaration. */
void func_80015428(u8 *obj) {
    s32 i;
    u8 *rec;
    s32 kind;

    switch (*(s16 *)(obj + 0xA)) { /* PS1-layout */
    case 0:
        if (D_80098A72[0] == 0) {
            for (i = 0; i < 16; i++) {
                rec = func_80031418();
                if (rec != 0) {
                    rec[0] = 1; /* PS1-layout */
                    rec[3] = i; /* PS1-layout */
                    rec[2] = 0; /* PS1-layout */
                    *(u16 *)(rec + 4) = 0; /* PS1-layout */
                    *(s32 *)(rec + 0xC) = 0; /* PS1-layout */
                    rec[0xC] = *(u16 *)(obj + 8); /* PS1-layout */
                }
            }
            *(s16 *)(obj + 6) = 0x12C; /* PS1-layout */
            *(s16 *)(obj + 0xA) += 1; /* PS1-layout */
        }
        break;
    case 1:
        if (*(s16 *)(obj + 6) == 0) { /* PS1-layout */
            func_8002EE90(2, 0x80);
            *(s16 *)(obj + 8) += 1; /* PS1-layout */
            if (*(s16 *)(obj + 8) >= 9) { /* PS1-layout */
                *(s16 *)(obj + 8) = 0; /* PS1-layout */
            }
            *(s16 *)(obj + 0xA) += 1; /* PS1-layout */
        } else {
            *(s16 *)(obj + 6) -= 1; /* PS1-layout */
        }
        break;
    case 2:
        if (D_80098A72[0] == 0) {
            kind = obj[0]; /* PS1-layout */
            /* kind 6 tested as a signed byte: without the (s8) cast, 8 differing lines, size 380 -> 372 B (formlint) */
            if ((u32)(kind - 4) < 2 || (s8)kind == 6) {
                *(s16 *)(obj + 0xA) = 0; /* PS1-layout */
            }
        }
        break;
    }
}
