#include "common.h"
#include "gamehelpers.h"
#include "ps1ptr.h"
#include "actorhelpers.h"
#include "actoranim.h"
#include "nearobj.h"
#include "stgqueue.h"
#include "plwork.h"

typedef void ObjFn(u8 *rec);

extern u32 D_8008A08C[]; /* per signed record byte +0x170: PS1 code address of its handler */

/* A table dispatch on a player record: runs the handler D_8008A08C[mode] on it, where mode is the signed byte at +0x170 of the record (the table has one
 * entry per mode value, no bounds check). Called by the player's per-frame step func_8003C88C when (flag byte +0x174 & 0xC0) is 0x40 or 0xC0
 * (the masked value 0x80 goes to func_80042734, the same dispatch by the byte +0x171). What the mode byte means is not known, so the name stays. */
void func_800426F8(u8 *rec) {
    PS1_FN(ObjFn, D_8008A08C[*(s8 *)(rec + 0x170)])(rec); /* PS1-layout: byte 0x170 of the record */
}

extern u32 D_8008A0C4[]; /* per signed record byte +0x171, PS1 code address of its handler */

/* Runs the handler D_8008A0C4[+0x171] (a signed byte) on the record. */
void func_80042734(u8 *rec) {
    PS1_FN(ObjFn, D_8008A0C4[*(s8 *)(rec + 0x171)])(rec); /* PS1-layout: byte 0x171 of the record */
}

extern u8 D_80089A84[], D_80089A85[], D_80089A86[], D_80089A87[]; /* 12-byte rows by the record byte +0x170 / +0x171: the bytes +0..+3 */
extern u8 D_800C1B93[]; /* inside Game_work (+0x83): a flag byte (outside the gp window) */

/* One per-frame step of a timed action on a player record, the sibling of func_80042F78 (that one is keyed on the signed byte +0x171, this on +0x170, and the
 * two differ in the flag bit they raise, the pad mask and the result code; see D_8008A08C / func_800426F8 for how this byte is used). PS1-layout: the phase is the signed
 * byte +0x178, the row the signed byte +0x170 into the 12-byte rows of D_80089A84 (bytes +0..+3 are animation-frame thresholds compared with the animation byte +0x100;
 * +3 is a flag). Phase 0: the animation reaches row byte +0; the phase goes up by 2 and bit 4 of +0x174 is set. Phase 1: Actor_anim_start unless +0x174 has bit 2, then
 * func_80042458 gives the animation +0x104 and Actor_anim_select starts it; the phase goes up by 1 and bit 4 is set. Phase 2: bits 4 and 5 of +0x174 are cleared; with row byte +3 set
 * and the slot halfword at +0x4FA + 8 * row above 0 the phase goes up by 1 once the animation reaches row byte +1 plus func_80037664 and phase 3's test runs, else it goes up
 * by 2. Phase 3: the animation reaches row byte +2, the phase goes up by 1; otherwise, if the pad word +0x13C meets the held word +0x11C and +0x175 has bits 0 and 1,
 * +0x174 = 0 and +0x177 = 2. Phase 4: +0x103 = -1 clears +0x174 and +0x177 (row other than 0 ends there, row 0 sets the turn +0x44 = 0). For row 0 every step ends with the turn +0x44:
 * D_800C1B93 set clears it; otherwise -0x300 when +0x198 is set (it is not cleared), else +0x80 up to at most 0; func_80041E90 gets it. What the action is is not known
 * (the row table holds no names), so the name stays. */
void func_80042770(u8 *rec) {
    s32 phase = *(s8 *)(rec + 0x178);
    s32 row = *(s8 *)(rec + 0x170);
    u16 held = *(u16 *)(rec + 0x11C);
    s32 anim;
    u8 *slots; /* only steers the register choice */

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[row * 12]) {
            rec[0x178] += 2;
            rec[0x174] |= 0x10;
        }
        break;
    case 1:
        if (!(rec[0x174] & 4)) {
            Actor_anim_start(rec, rec[0xAC], D_80089A84[row * 12]);
        }
        anim = func_80042458(rec);
        rec[0x104] = anim;
        Actor_anim_select(rec, rec[0x174] & 3, (u8)anim, D_80089A84[row * 12]);
        rec[0x178] += 1;
        rec[0x174] |= 0x10;
        break;
    case 2:
        rec[0x174] &= 0xCF;
        if (D_80089A87[row * 12] != 0 && *(s16 *)((slots = rec + 0x4FA) + row * 8) > 0) {
            u8 cur = rec[0x100];

            if (cur != D_80089A85[row * 12] + func_80037664(rec, row)) {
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
        if (rec[0x100] == D_80089A86[row * 12]) {
            rec[0x178] += 1;
        } else if ((*(u16 *)(rec + 0x13C) & held) && (rec[0x175] & 3) == 3) {
            rec[0x174] = 0;
            rec[0x177] = 2;
        }
        break;
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) {
            rec[0x174] = 0;
            rec[0x177] = 0;
            if (row != 0) {
                return;
            }
            *(s16 *)(rec + 0x44) = 0;
        }
        break;
    }
    if (row == 0) {
        if (D_800C1B93[0] == 0) {
            if (*(s32 *)(rec + 0x198) != 0) {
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


/* A shorter sibling of func_80042770 on a player record (PS1-layout): phase = the signed byte +0x178, row = the signed byte +0x170 into the 12-byte rows of D_80089A84. Phase 0: when the animation byte +0x100 reaches
 * row byte +0, the phase goes up by 2, bit 4 of +0x174 is set and the turn +0x44 becomes -0x300 (0 when D_800C1B93 is 1); else the turn is 0. Phases 1 and 2: bits 4 and 5 of +0x174 are cleared and the phase goes up
 * by 1. Phase 3: +0x103 = -1 clears +0x174 and +0x177. Every step then adds 0xE0 to the turn: a negative turn goes to func_80041E90(rec, turn, 0, 0), else the turn is 0. */
void func_80042A40(u8 *rec) {
    /* PS1-layout: phase +0x178, row +0x170, animation +0x100, +0x103, flags +0x174, +0x177, turn +0x44 */
    s32 phase = *(s8 *)(rec + 0x178);
    s32 row = *(s8 *)(rec + 0x170);
    s32 turn;

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[row * 12]) { /* PS1-layout */
            rec[0x178] += 2; /* PS1-layout */
            rec[0x174] |= 0x10; /* PS1-layout */
            if (D_800C1B93[0] == 1) {
                *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
            } else {
                *(s16 *)(rec + 0x44) = -0x300; /* PS1-layout */
            }
        } else {
            *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
        }
        break;
    case 1:
    case 2:
        rec[0x174] &= 0xCF; /* PS1-layout */
        rec[0x178]++; /* PS1-layout */
        break;
    case 3:
        if (*(s8 *)(rec + 0x103) == -1) { /* PS1-layout */
            rec[0x174] = 0; /* PS1-layout */
            rec[0x177] = 0; /* PS1-layout */
        }
        break;
    }
    *(s16 *)(rec + 0x44) += 0xE0; /* PS1-layout */
    turn = *(s16 *)(rec + 0x44); /* PS1-layout */
    if (turn < 0) {
        func_80041E90(rec, turn, 0, 0);
    } else {
        *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
    }
}

/* A five-phase step of the same family (PS1-layout: phase = the signed byte +0x178, row = the signed byte +0x170 into the 12-byte rows of D_80089A84, animation byte +0x100, flags +0x174,
 * turn +0x44, the byte +0x110 a request that is cleared to end the action). Phase 0: when the animation reaches row byte +0 the phase goes up by 2 and bit 4 of +0x174 is set. Phases 1 and 2: bits 4 and 5
 * of +0x174 are cleared; from row byte +2 on, the animation +0x104 is started (row byte +1) and selected; then, unless the pad word +0x13C meets the held word +0x11C with the slot halfword at +0x4FA + 8 * row
 * above 0, +0x110 is cleared and the phase goes up. Phase 3: the same start and select with row byte +2, then the same exit. Phase 4: +0x103 = -1 clears +0x174, +0x177 and +0x110. For row 12 the step ends
 * with the turn: D_800C1B93 set clears it; otherwise the hit bits in +0x44C (bit 1: turn = -0x280, bit 0: +0x110 = -1) are consumed, and while the object state +9 is 0, 4 or 0xE the turn
 * rises by 0x80 up to at most 0 (at 0, +0x110 is cleared), then func_80041E90 gets it. A nonzero byte +0x74 resets the animation flags (func_800423A0) and clears +0x110. */
void func_80042B58(u8 *rec) {
    s32 phase = *(s8 *)(rec + 0x178); /* PS1-layout */
    s32 row = *(s8 *)(rec + 0x170); /* PS1-layout */
    /* held is u16: as u32 or s32, 1 differing line, same size (formlint) */
    u16 held = *(u16 *)(rec + 0x11C); /* PS1-layout */

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[row * 12]) { /* PS1-layout */
            rec[0x178] += 2; /* PS1-layout */
            rec[0x174] |= 0x10; /* PS1-layout */
        }
        break;
    case 1:
    case 2: {
        s32 off;

        rec[0x174] &= 0xCF; /* PS1-layout */
        off = row * 12;
        if (rec[0x100] >= D_80089A86[off]) { /* PS1-layout */
            Actor_anim_start(rec, rec[0xAC], D_80089A85[off]); /* PS1-layout */
            /* PS1-layout: the bytes +0x174 and +0x104 */
            Actor_anim_select(rec, rec[0x174] & 3, rec[0x104], D_80089A85[off]);
        }
        if (!(held & *(u16 *)(rec + 0x13C)) || *(s16 *)(rec + ((u32)row << 3) + 0x4FA) <= 0) { /* PS1-layout */
            rec[0x110] = 0; /* PS1-layout */
            rec[0x178] += 1; /* PS1-layout */
        }
        break;
    }
    case 3: {
        s32 off = row * 12;

        Actor_anim_start(rec, rec[0xAC], D_80089A86[off]); /* PS1-layout */
        /* PS1-layout: the bytes +0x174 and +0x104 */
        Actor_anim_select(rec, rec[0x174] & 3, rec[0x104], D_80089A86[off]);
        rec[0x110] = 0; /* PS1-layout */
        rec[0x178] += 1; /* PS1-layout */
        break;
    }
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) { /* PS1-layout */
            rec[0x174] = 0; /* PS1-layout */
            rec[0x177] = 0; /* PS1-layout */
            rec[0x110] = 0; /* PS1-layout */
        }
        break;
    }
    if (row == 12) {
        if (D_800C1B93[0] == 0) {
            if (*(s8 *)(rec + 0x44C) != 0) { /* PS1-layout */
                if (*(s8 *)(rec + 0x44C) & 2) { /* PS1-layout */
                    *(s16 *)(rec + 0x44) = -0x280; /* PS1-layout */
                }
                if (rec[0x44C] & 1) { /* PS1-layout */
                    *(s8 *)(rec + 0x110) = -1; /* PS1-layout */
                }
                rec[0x44C] = 0; /* PS1-layout */
            }
            if (rec[9] == 0 || rec[9] == 4 || rec[9] == 0xE) { /* PS1-layout */
                *(s16 *)(rec + 0x44) += 0x80; /* PS1-layout */
                if (*(s16 *)(rec + 0x44) > 0) { /* PS1-layout */
                    *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
                    rec[0x110] = 0; /* PS1-layout */
                }
            }
            func_80041E90(rec, *(s16 *)(rec + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
        }
    }
    if (*(s8 *)(rec + 0x74) != 0) { /* PS1-layout */
        func_800423A0(rec);
        rec[0x110] = 0; /* PS1-layout */
    }
}

/* Another sibling of func_80042A40: a four-phase record step (PS1-layout: phase = the signed byte +0x178, row = the signed byte +0x170 into the 12-byte rows of D_80089A84, animation byte +0x100, flags +0x174,
 * turn +0x44). Phase 0: when the animation reaches row byte +0, the phase goes to 1 and bit 4 of +0x174 is set; the turn is 0 when D_800C1B93 is 1, else 0x90. Phase 1: bits 4 and 5 of +0x174 are cleared;
 * at row byte +1 the turn is 0 and the phase goes up. Phase 2: from row byte +2 on, the turn is 0 (D_800C1B93 is 1) or 0x60, and the phase goes up. Phase 3: +0x103 = -1 clears +0x174, +0x177 and the turn.
 * Every step passes the turn to func_80041E90(rec, turn, 0, 0). */
void func_80042DF8(u8 *rec) {
    /* PS1-layout: the record's bytes +0x100, +0x103, +0x170, +0x174, +0x177, +0x178 and the halfword +0x44 */
    s8 state = rec[0x178]; /* codegen: a signed byte; as s32 it is 26 differing lines, 384 -> 380 B */
    s32 row = (s8)rec[0x170]; /* codegen: the cast reads the signed byte; without it 1 differing line */

    switch (state) {
    case 0:
        if (rec[0x100] == D_80089A84[row * 12]) { /* PS1-layout */
            rec[0x178] = state + 1; /* PS1-layout */
            rec[0x174] |= 0x10; /* PS1-layout */
        }
        if (D_800C1B93[0] == 1) {
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
        } else {
            *(s16 *)&rec[0x44] = 0x90; /* PS1-layout */
        }
        break;
    case 1:
        rec[0x174] &= 0xCF; /* PS1-layout */
        if (rec[0x100] == D_80089A85[row * 12]) { /* PS1-layout */
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
            rec[0x178]++; /* PS1-layout */
        }
        break;
    case 2:
        if (rec[0x100] >= D_80089A86[row * 12]) { /* PS1-layout */
            if (D_800C1B93[0] == 1) {
                *(s16 *)&rec[0x44] = 0; /* PS1-layout */
            } else {
                *(s16 *)&rec[0x44] = 0x60; /* PS1-layout */
            }
            rec[0x178]++; /* PS1-layout */
        }
        break;
    case 3:
        if ((s8)rec[0x103] == -1) { /* PS1-layout */
            rec[0x174] = 0; /* PS1-layout */
            rec[0x177] = 0; /* PS1-layout */
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
        }
        break;
    }
    func_80041E90(rec, *(s16 *)&rec[0x44], 0, 0); /* PS1-layout */
}

/* A phase machine on a player record (PS1-layout; the phase is the signed byte +0x178, the row the signed byte +0x171 into the 12-byte rows of D_80089A84,
 * and the animation byte +0x100 is compared with the row's bytes +0..+2). Phase 0: at row byte +0 the phase goes up by 2 and bit 5 of +0x174 is set. Phase 1:
 * Actor_anim_start unless +0x174 has bit 2, then func_800423DC gives +0x104 and Actor_anim_select starts it; the phase goes up by 1 and bit 5 is set. Phase 2: bits 4 and 5
 * of +0x174 are cleared; with row byte +3 set and the slot halfword at +0x4FA + 8 * row above 0, the phase goes up by 1 and runs phase 3's test at row byte +1
 * plus func_80037664, else up by 2. Phase 3: at row byte +2 the phase goes up by 1; else, if the edge word +0x13A meets the held word +0x11C and +0x175 has bits 0
 * and 2, +0x174 = 0 and +0x177 = 1. Phase 4: +0x103 = -1 clears +0x174 and +0x177 (row other than 0 stops there, row 0 sets +0x44 = 0). For row 0 every step ends
 * with the turn +0x44: D_800C1B93 set clears it; else -0x300 when +0x198 was set (which it clears), or +0x80 up to at most 0; func_80041E90 gets it. */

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
            Actor_anim_start(rec, rec[0xAC], D_80089A84[idx * 12]);
        }
        r = func_800423DC(rec);
        rec[0x104] = r;
        Actor_anim_select(rec, rec[0x174] & 3, (u8)r, D_80089A84[idx * 12]);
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


/* Returns 1 when the record has any of the top two bits of its byte 0x174 set or a non-zero byte 0x177, else 0. */
s32 func_8004324C(s8 *rec) {
    if ((rec[0x174] & 0xC0) || rec[0x177]) { /* PS1-layout: byte view of a player record */
        return 1;
    }
    return 0;
}

extern u32 D_800C1B2C[]; /* inside Game_work (+0x1C) */ /* extent unknown; incomplete array preserves absolute addressing */
/* Returns -1 when the Zenny (Game_work + 0x1C) are fewer than the amount -`delta` (`delta` is a negative change), else 0: whether that payment cannot be made. */
s32 func_8004327C(s32 delta) {
    return -(D_800C1B2C[0] < (u32)-delta);
}

extern s32 D_800C1B30[], D_800C1B34[]; /* inside Game_work (+0x20, +0x24) */
/* Adds amount to the Zenny (Game_work + 0x1C) when mode is 0 and nothing else is done for any other mode. A gain (amount above 0) caps the Zenny at 999,999. A cost (amount 0 or below) wraps the unsigned
 * Zenny, and one that came out above 999,999 (a payment of more than the Zenny held) sets them to 0; the cost is also added up in the spend counter Game_work + 0x20 (which 0) or + 0x24 (which not 0): the counters
 * count the Zenny spent. The result is a scratch value (the declaration in gamehelpers.h says why it is s32). */
s32 Game_zenny_add(s32 amount, s32 mode, s32 which) {
    if (mode == 0) {
        if (amount > 0) {
            D_800C1B2C[0] += amount;
            if (D_800C1B2C[0] > 999999) {
                D_800C1B2C[0] = 999999;
            }
        } else {
            D_800C1B2C[0] += amount;
            if (D_800C1B2C[0] > 999999) {
                D_800C1B2C[0] = 0;
            }
            if (which != 0) {
                D_800C1B34[0] = Zenny_spent_sub(D_800C1B34[0], amount);
            } else {
                D_800C1B30[0] = Zenny_spent_sub(D_800C1B30[0], amount);
            }
        }
    }
}

extern s32 D_800C1B5C[]; /* inside Game_work (+0x4C) */

/* Adds `amount` (the amount of a picked-up item, func_80046A0C; also negative) to the halfword +0x6E of the player record `mode` (0 or 1, Player_work + mode * 0x5F4) and caps it at the
 * halfword +0xB0 (PL_WORK fB0, signed). A negative amount for the first record also adds its magnitude to the Game_work word D_800C1B5C, a running total of what was taken off. The gauge is
 * probably the life but that is not confirmed, so the name stays. */
void func_80043340(s32 amount, s32 mode) {
    u8 *rec = D_800B51B0 + mode * 0x5F4; /* PS1-layout: the player records are 0x5F4 apart */
    u16 v = *(u16 *)(rec + 0x6E) + amount; /* PS1-layout: the player record's halfword +0x6E (not a PL_WORK field) */

    *(u16 *)(rec + 0x6E) = v; /* PS1-layout: the player record's halfword +0x6E (not a PL_WORK field) */
    if ((s16)v > ((PL_WORK *)rec)->fB0) {
        *(u16 *)(rec + 0x6E) = ((PL_WORK *)rec)->fB0; /* PS1-layout: the same halfword */
    }
    if (amount < 0 && mode == 0) {
        D_800C1B5C[0] -= amount;
    }
}

extern u32 D_8008A0CC[]; /* per record byte, PS1 code address of its handler */

/* Runs the handler D_8008A0CC[byte 8] on the record. */
void func_800433C0(u8 *rec) {
    PS1_FN(ObjFn, D_8008A0CC[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
}

/* The first state (record byte +8 = 0, one of the handlers of D_8008A0CC, run by func_800433C0) of a stage effect record, PS1-layout: the byte +0xE takes the low byte of the halfword
 * +0x1A (a side selector), the object of the near-object id in +0xC (func_80036294) has its word +0x198 cleared, Nearobj_mask_clear gets the signed byte +0xD, the action byte +0xB
 * becomes 0xB, the words +0xC4, +0xC8 and +0x78 are cleared and the state byte +8 goes up by one. The position +0x2C is then copied from one of two 8-byte positions of the
 * object (+0x400 when the side selector is nonzero, else +0x418) and on to +0x14; func_800435F8 follows and the sound/effect id 0x96 is queued at +0x14 (func_8001A050).
 * Which effect this is is not known, so the name stays. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (direct fixture added in m7-mainfix1). */
/* m7-mainfix1: 0 differing lines, 244/244 B; independent assembly model
 * and mutant checks in src/pc/functest/func_800433FC.c. */
void func_800433FC(u8 *rec) {
    u8 *obj;
    s32 pad[6]; /* unused: the original frame has 24 bytes of locals here */

    rec[0xE] = *(u16 *)(rec + 0x1A);
    obj = func_80036294(rec[0xC]);
    *(s32 *)(obj + 0x198) = 0;
    Nearobj_mask_clear(*(s8 *)(rec + 0xD));
    rec[0xB] = 0xB;
    *(s32 *)(rec + 0xC4) = 0;
    *(s32 *)(rec + 0xC8) = 0;
    *(s32 *)(rec + 0x78) = 0;
    rec[8] += 1;
    if (*(s8 *)(rec + 0xE) != 0) {
        *(StgPos *)(rec + 0x2C) = *(StgPos *)(obj + 0x400);
    } else {
        *(StgPos *)(rec + 0x2C) = *(StgPos *)(obj + 0x418);
    }
    *(StgPos *)(rec + 0x14) = *(StgPos *)(rec + 0x2C);
    func_800435F8(rec);
    func_8001A050(0x96, (StgPos *)(rec + 0x14));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800426F8", func_800433FC);
#endif

/* The per-frame step of the stage effect that func_800433FC starts (PS1-layout): the position +0x2C follows the position +0x14 of the near-object of id +0xC (func_80036294,
 * which the original calls twice: the first result is kept for the end), the countdown byte +0xB goes down by one, and at 0 the record is freed (func_80031930). While it runs:
 * func_80037694 (the hit test of the record, flag 0) hit: func_80043740 queues the code-0x84 effect at the record's position, the state byte +8 goes up by one and the
 * object's word +0x198 is set to 1; no hit: func_800435F8 (the queue entry). Which effect this is is not known, so the name stays. */
void func_800434F0(u8 *rec) {
    u8 *obj = func_80036294(rec[0xC]);
    u8 *src = func_80036294(rec[0xC]);

    *(StgPos *)(rec + 0x2C) = *(StgPos *)(src + 0x14);
    rec[0xB] -= 1;
    if (rec[0xB] == 0) {
        func_80031930(rec);
        return;
    }
    if (func_80037694(rec, 0) != 0) {
        func_80043740(rec);
        rec[8] += 1;
        *(s32 *)(obj + 0x198) = 1;
        return;
    }
    func_800435F8(rec);
}

/* State 2 (entry 2 of D_8008A0CC, run by func_800433C0) of the stage effect record that func_800433FC sets up (PS1-layout): clears the word +0x198 of the near-object of id +0xC (func_80036294) and frees the record (func_80031930). */
void func_800435BC(u8 *rec) {
    u8 *obj = func_80036294(rec[0xC]);

    *(s32 *)(obj + 0x198) = 0;
    func_80031930(rec);
}

/* The second step of the stage effect that func_800433FC starts (PS1-layout): the position +0x14 is copied from one of the two 8-byte positions of the near-object
 * of id +0xC (func_80036294): +0x400 when the signed byte +0xE is nonzero, else +0x418. The record is then added to the near-object table with func_8003430C (the two-record
 * variant: this record's position +0x14 and its copy +0x2C, both 0x20, the sizes 0x200, the class 0x6000 when the id is nonzero and 0x4000 when it is 0, the byte +1, the
 * words +0xC4, then 0x28000008, 0 and 0x80), and the position +0x14 is copied to +0x2C. Which effect this is is not known, so the name stays. The source repeats the call in
 * both copy branches (cc1 tail-duplicates the id test into each, as the original does): a macro keeps the four call sites in one place. */
#define QUEUE_CALL(d) func_8003430C((u8 *)(rec + 0x14), 0x20, rec + 0x2C, 0x20, 0x200, d, rec[1], rec + 0xC4, 0x28000008, 0, 0x80)
void func_800435F8(u8 *rec) {
    s32 id = *(s8 *)(rec + 0xC);
    u8 *obj = func_80036294(id & 0xFF);

    if (*(s8 *)(rec + 0xE) != 0) {
        *(StgPos *)(rec + 0x14) = *(StgPos *)(obj + 0x400);
        if (id != 0) {
            QUEUE_CALL(0x6000);
        } else {
            QUEUE_CALL(0x4000);
        }
    } else {
        *(StgPos *)(rec + 0x14) = *(StgPos *)(obj + 0x418);
        if (id != 0) {
            QUEUE_CALL(0x6000);
        } else {
            QUEUE_CALL(0x4000);
        }
    }
    *(StgPos *)(rec + 0x2C) = *(StgPos *)(rec + 0x14);
}
#undef QUEUE_CALL

u8 *func_80031618(void);

/* Takes a record p from func_80031618; when there is one: sets p[0] to 1, p[2] to 0x84, p[3] to 0
 * and copies the three halfwords at +0x14, +0x16, +0x18 of rec to +0x1C, +0x1E, +0x20 of p. */
void func_80043740(u8 *rec) {
    u8 *p = func_80031618();

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0x84;
        p[3] = 0;
        *(u16 *)(p + 0x1C) = *(u16 *)(rec + 0x14);
        *(u16 *)(p + 0x1E) = *(u16 *)(rec + 0x16);
        *(u16 *)(p + 0x20) = *(u16 *)(rec + 0x18);
    }
}

extern u32 D_8008A0D8[]; /* per record byte 8, PS1 code address of its handler */
void func_80051BAC(u8 *rec);

/* Runs the handler D_8008A0D8[byte 8] on the record, then func_80051BAC on it. */
void func_800437A8(u8 *rec) {
    PS1_FN(ObjFn, D_8008A0D8[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
    func_80051BAC(rec);
}

extern u8 D_80097DCC[], D_80097DD4[];
extern u32 D_80097DAC[];
extern u8 D_80097DA0[];
void func_80043DF8(u8 *rec, MATRIX *m);
void func_80043E78(u8 *);

/* Initialises a 0x2E-code (textured quad) effect record, PS1-layout (byte offsets): flag bits |= 0x2A / 0x20, the unit vector (0, 0, -0x1000) turned by the yaw
 * (func_80039B80, the record's +0x64 & 0xFFF) scaled by D_80097DD4[player +0x4FE] / 16 into the velocity +0x44..+0x48, the colour words +0x88 / +0x8C
 * (+0x88 then replaced by D_80097DAC[player +0x4FC]), the position +0x14 (halfwords of +0x1C..+0x26) and its copies, the frame (+0x1A / +0x32 = 0x6208 when +0xA
 * is set, else 0x4208), then func_80043E78 and the sound 0x9A at +0x14. The copy of the 8-byte vector `sv` to +0xA4 takes the stack residue of its pad
 * halfword to +0xAA (as the original does). */
void func_800437F8(u8 *rec) {
    SVECTOR sv;
    VECTOR v;
    MATRIX m;
    s32 k;
    u32 a;
    u32 t22, t26, t1e;

    rec[0] |= 0x2A;
    rec[6] |= 0x20;
    func_8005D97C();
    *(s32 *)(rec + 0xC4) = 0;
    *(s32 *)(rec + 0xC8) = 0;
    *(u32 *)(rec + 0x78) = PS1_A(D_80097DA0);
    sv.vx = func_80039B80();
    sv.vy = *(u16 *)(rec + 0x64) & 0xFFF;
    sv.vz = 0;
    RotMatrixYXZ(&sv, &m);
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix(&m, &sv, &v);
    sv.vy = v.vy;
    sv.vx = v.vx;
    sv.vz = v.vz;
    k = D_80097DD4[((PL_WORK *)D_800B51B0)->f4F4.f4FE];
    *(s16 *)(rec + 0x44) = (sv.vx * k) >> 4;
    *(s16 *)(rec + 0x46) = (sv.vy * k) >> 4;
    *(s16 *)(rec + 0x48) = (sv.vz * k) >> 4;
    *(StgPos *)(rec + 0xA4) = *(StgPos *)&sv;
    *(s16 *)(rec + 0x4C) = 0;
    *(s16 *)(rec + 0x4E) = 0;
    *(s16 *)(rec + 0x50) = 0;
    *(u32 *)(rec + 0x88) = 0x3D48002E;
    t22 = *(u16 *)(rec + 0x22);
    t26 = *(u16 *)(rec + 0x26);
    a = D_80097DAC[((PL_WORK *)D_800B51B0)->f4F4.f4FC];
    t1e = *(u16 *)(rec + 0x1E);
    *(u32 *)(rec + 0x8C) = 0x2E808080;
    *(u16 *)(rec + 0x16) = t22;
    *(u16 *)(rec + 0x92) = t22;
    *(u16 *)(rec + 0x18) = t26;
    *(u16 *)(rec + 0x94) = t26;
    *(u16 *)(rec + 0x14) = t1e;
    *(u16 *)(rec + 0x90) = t1e;
    *(u32 *)(rec + 0x88) = a;
    *(StgPos32 *)(rec + 0x34) = *(StgPos32 *)(rec + 0x1C);
    *(StgPos *)(rec + 0x2C) = *(StgPos *)(rec + 0x14);
    rec[0x96] = 0xC0;
    rec[0x97] = 0x60;
    *(s16 *)(rec + 0x98) = D_80097DCC[((PL_WORK *)D_800B51B0)->f4F4.f4FC]; /* PS1-layout: halfword 0x98 of the record */
    *(s16 *)(rec + 0x7C) = 0;
    rec[0xB] = 0;
    func_80043DF8(rec, &m);
    rec[9] = 0;
    rec[8] += 1;
    if (rec[0xA] != 0) {
        *(u16 *)(rec + 0x1A) = 0x6208;
        *(u16 *)(rec + 0x32) = 0x6208;
    } else {
        *(u16 *)(rec + 0x1A) = 0x4208;
        *(u16 *)(rec + 0x32) = 0x4208;
    }
    if (rec[3] >= 0x80 && (*(s32 *)(rec + 0xBC) | *(s32 *)(rec + 0xC0)) == 0) {
        Nearobj_mask_clear(*(s8 *)(rec + 0xD));
        rec[3] = 0;
    }
    func_80043E78(rec);
    func_8001A050(0x9A, (StgPos *)(rec + 0x14));
}

extern s8 D_800B56AE[]; /* not $gp in the asm: size over 32 or unsized */
void func_80043E00(u8 *rec, s32 flag);

/* Per frame. r = func_80037694(rec, 0). When r is nonzero or the halfword at +0x7C is nonzero:
 * func_80043E00(rec, 0) if r is 0x7FFF, else func_80043E00(rec, 1); then func_80031930(rec),
 * Nearobj_mask_clear(s8 at +0xD) if the byte at +3 is >= 0x80, and return. Otherwise copies +0x1C to
 * +0x34 and +0x14 to +0x2C. When the byte at +0xB (post-incremented) was < func_80037634(D_800B51B0, 1):
 * if the byte at +3 is >= 0x80 and the words +0xBC, +0xC0 are not both zero, d = (halfwords +0xBC..+0xC0 minus
 * +0x14..+0x18), each axis shifted right by 2 when any lies outside -0x687E..0x687E; then VectorNormalS(d) and
 * func_80033F04 on it with constants chosen by the new byte at +0xB (below 4, below 9, else; the else case also clears
 * the mask and zeroes the byte at +3), the result is stored at +0xA4 and the halfwords +0x44..+0x48 = (result
 * D_80097DD4[D_800B56AE[0]]) >> 4; with both words zero it clears the mask and zeroes the byte at +3 instead. Then,
 * whether or not the byte at +3 was >= 0x80, it adds 256 times the halfwords +0x44..+0x48 to the words +0x1C..+0x24,
 * copies the
 * halfwords +0x1E/+0x22/+0x26 to +0x14..+0x18 and +0x90..+0x94, adds 5 to the halfword +0x9A and calls
 * func_80043E78(rec). Otherwise func_80031930(rec), the same mask clear, and return. */
void func_80043A8C(u8 *rec) {
    SVECTOR a;
    SVECTOR b;
    VECTOR d;
    s32 r;
    s32 k;

    r = func_80037694(rec, 0);
    if (r != 0 || *(s16 *)(rec + 0x7C) != 0) {
        if (r == 0x7FFF) {
            func_80043E00(rec, 0);
        } else {
            func_80043E00(rec, 1);
        }
        func_80031930(rec);
        if (rec[3] >= 0x80) {
            Nearobj_mask_clear(*(s8 *)(rec + 0xD));
        }
        return;
    }
    *(StgPos32 *)(rec + 0x34) = *(StgPos32 *)(rec + 0x1C);
    *(StgPos *)(rec + 0x2C) = *(StgPos *)(rec + 0x14);
    if (rec[0xB]++ < func_80037634(D_800B51B0, 1)) {
        if (rec[3] >= 0x80) {
            if ((*(s32 *)(rec + 0xBC) | *(s32 *)(rec + 0xC0)) != 0) {
                d.vx = *(s16 *)(rec + 0xBC) - *(s16 *)(rec + 0x14);
                d.vy = *(s16 *)(rec + 0xBE) - *(s16 *)(rec + 0x16);
                d.vz = *(s16 *)(rec + 0xC0) - *(s16 *)(rec + 0x18);
                if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
                    d.vx >>= 2;
                    d.vy >>= 2;
                    d.vz >>= 2;
                }
                VectorNormalS(&d, &b);
                if (rec[0xB] < 4) {
                    func_80033F04(&a, &b, (SVECTOR *)(rec + 0xA4), 0x424, 0x0F746EA4);
                } else if (rec[0xB] < 9) {
                    func_80033F04(&a, &b, (SVECTOR *)(rec + 0xA4), 0x8F, 0x0FFD813C);
                } else {
                    func_80033F04(&a, &b, (SVECTOR *)(rec + 0xA4), 0x47, 0x0FFF604C);
                    Nearobj_mask_clear(*(s8 *)(rec + 0xD));
                    rec[3] = 0;
                }
                *(StgPos *)(rec + 0xA4) = *(StgPos *)&a;
                k = D_80097DD4[D_800B56AE[0]];
                *(s16 *)(rec + 0x44) = (a.vx * k) >> 4;
                *(s16 *)(rec + 0x46) = (a.vy * k) >> 4;
                *(s16 *)(rec + 0x48) = (a.vz * k) >> 4;
            } else {
                Nearobj_mask_clear(*(s8 *)(rec + 0xD));
                rec[3] = 0;
            }
        }
        *(s32 *)(rec + 0x1C) += 256 * (s32)*(s16 *)(rec + 0x44);
        *(s32 *)(rec + 0x20) += 256 * (s32)*(s16 *)(rec + 0x46);
        *(s32 *)(rec + 0x24) += 256 * (s32)*(s16 *)(rec + 0x48);
        *(u16 *)(rec + 0x90) = *(u16 *)(rec + 0x14) = *(u16 *)(rec + 0x1E);
        *(u16 *)(rec + 0x92) = *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x22);
        *(u16 *)(rec + 0x94) = *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x26);
        *(u16 *)(rec + 0x9A) += 5;
    } else {
        func_80031930(rec);
        if (rec[3] >= 0x80) {
            Nearobj_mask_clear(*(s8 *)(rec + 0xD));
        }
        return;
    }
    func_80043E78(rec);
}

/* Empty body: takes (rec, m) and does nothing. */
void func_80043DF8(u8 *rec, MATRIX *m) {
}

/* Starts a 0x10C-byte pool record (func_80031618; none free: nothing): type byte 9, byte +2 = 0x82, byte +3 = 1, byte +0xC = flag, and the position halfwords
 * +0x14/+0x16/+0x18 of rec copied to +0x1C/+0x1E/+0x20. */
void func_80043E00(u8 *rec, s32 flag) {
    u8 *p = func_80031618();

    if (p != 0) {
        p[0] = 9;
        p[2] = 0x82;
        *(u16 *)(p + 0x1C) = *(u16 *)(rec + 0x14);
        *(u16 *)(p + 0x1E) = *(u16 *)(rec + 0x16);
        *(u16 *)(p + 0x20) = *(u16 *)(rec + 0x18);
        p[3] = 1;
        p[0xC] = flag;
    }
}

/* Calls func_8003430C with the record's position +0x14 and its copy +0x2C, the halfword +0x98 for both, the flag 0x6000 (0x4000 when the signed byte +0xC is 0),
 * the byte +1, the area +0xC4 and the player's table value (func_800375D4, slot 1) | 0x08000000 (PS1-layout record offsets). */
void func_80043E78(u8 *rec) {
    s32 a = *(u16 *)(rec + 0x98);
    s32 t = func_800375D4(D_800B51B0, 1);

    if (*(s8 *)(rec + 0xC) != 0) {
        func_8003430C(rec + 0x14, a, rec + 0x2C, a, 0x200, 0x6000, rec[1], rec + 0xC4, t | 0x08000000, 0, 0x80);
    } else {
        func_8003430C(rec + 0x14, a, rec + 0x2C, a, 0x200, 0x4000, rec[1], rec + 0xC4, t | 0x08000000, 0, 0x80);
    }
}
