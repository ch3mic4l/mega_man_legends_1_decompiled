#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "mojislot.h"
#include "debugtext.h"
#include "playerpos.h"
#include "scene.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhit.h"
#include "stgmove.h"
#include "startscr.h"

extern s32 D_800987F0; /* the menu's step (low byte): a small scalar, so $gp-relative at -G32 */
extern s32 D_800987F4[]; /* extent unknown; incomplete array preserves absolute addressing */
/* the same symbol read as a byte: with one C name cc1 shares the base register of the two stores (a different object code), a second name for the
 * symbol keeps each store on its own lui/$at as the original has them */
extern s8 D_800987F4b[] __asm__("D_800987F4");
extern s8 D_800C1B62[];

/* Resets the state-8 menu: clears the step word (D_800987F0) and the word at D_800987F4, then sets its low byte (the menu mode) to 0 when the
 * signed byte D_800C1B62 is below 9, else 1. */
void func_8006259C(void) {
    D_800987F0 = 0;
    D_800987F4[0] = 0;
    if (D_800C1B62[0] < 9) {
        D_800987F4b[0] = 0;
    } else {
        D_800987F4b[0] = 1;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_800625DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_800627D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062880);

extern s32 D_800C4C10[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the word D_800C4C10. */
void func_800629E0(void) {
    D_800C4C10[0] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_800629F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062A50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062B04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062C6C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062CF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063058);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063334);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063604);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_800638D8);

extern s32 D_800987B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800987B4[];
extern s32 D_800987B8[];

/* Clears the three words of the 12-byte request record at D_800987B0. */
void func_80063BA8(void) {
    D_800987B0[0] = 0;
    D_800987B4[0] = 0;
    D_800987B8[0] = 0;
}

extern s8 D_800C1B10[]; /* Game_work: the state byte */
extern u8 D_800987B1[];
extern s16 D_800987B2[];

/* Posts a request into the 12-byte record at D_800987B0 while the state byte of Game_work is 3: the flag byte at +1 is flags, bit 1 of it sets the
 * halfword at +2 to 2 (else 0), arg_a and arg_b go to the bytes at +4 and +5, value to the word at +8 (PS1-layout). */
void func_80063BC8(s32 value, s32 flags, s32 arg_a, s32 arg_b) {
    u8 *rec = (u8 *)D_800987B0;

    if (D_800C1B10[0] == 3) {
        /* the byte at D_800987B0, written absolute as the original does: written as D_800987B0[0] cc1 reuses the register rec holds (a different object
         * code); the object's relocation names D_800987B1-1 for it (tools/diff.py: 2 lines, relocation names only), the linked bytes are the original's */
        D_800987B1[-1] = 1;
        D_800987B1[0] = flags;
        if (flags & 2) {
            D_800987B2[0] = 2;
        } else {
            D_800987B2[0] = 0;
        }
        rec[4] = arg_a;
        rec[5] = arg_b;
        *(s16 *)(rec + 6) = 0;
        *(s32 *)(rec + 8) = value;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_8008DD54[]; /* per request: the D_80098A58 bits that hold it off */

/* Steps the two-phase request in the block D_800987B0 (PS1-layout bytes: +0 active, +1 flags, +2 phase 0..3, +4 and +5 the arguments for
 * func_80053A08), applied to the first player's record. Phases 0 and 2 start the request: phase 0 also sets the record's state bytes (+9 = 0x10,
 * +0xA = 0, +0x449 = 1 when flag 0x10), both clear the words +0x184 and +0x44D, call func_80053A08 and move on to phase 1 / 3. Phases 1 and 3 set
 * or clear bit 1 of the record's flag byte by flag 1 (calling func_80053A30 when the record's +9 is 0xB or 0xC) and, unless D_80098A58
 * holds the request off, finish: phase 1 also sets bit 1 again unless flag 4, bumps +0xA when +9 is 0x10 unless flag 8 and clears +0x449 on
 * flag 0x10; phase 3 sets bit 1; both clear the active byte. */
void func_80063C30(void) {
    u8 *st = (u8 *)D_800987B0; /* PS1-layout */
    u8 *pl = D_800B51B0;

    if ((s8)st[0] == 0) {
        return;
    }
    switch ((s8)st[2]) {
    case 0:
        pl[9] = 0x10;
        pl[0xA] = 0;
        *(u32 *)(pl + 0x184) = 0; /* PS1-layout */
        pl[0x44D] = 0;
        st[2] = 1;
        func_80053A08(st[4], st[5]);
        if ((st[1] & 0x10) != 0) {
            pl[0x449] = 1;
        }
        break;
    case 1:
        if ((st[1] & 1) != 0) {
            pl[0] &= 0xFD;
        } else {
            pl[0] |= 2;
        }
        if ((u8)(pl[9] - 0xB) < 2) {
            func_80053A30();
        }
        if ((D_80098A58 & D_8008DD54[st[4]]) != 0) {
            break;
        }
        if ((st[1] & 4) == 0) {
            pl[0] |= 2;
        }
        if ((st[1] & 8) == 0 && pl[9] == 0x10) {
            pl[0xA]++;
        }
        if ((st[1] & 0x10) != 0) {
            pl[0x449] = 0;
        }
        st[0] = 0;
        break;
    case 2:
        *(u32 *)(pl + 0x184) = 0; /* PS1-layout */
        pl[0x44D] = 0;
        st[2] = 3;
        func_80053A08(st[4], st[5]);
        break;
    case 3:
        if ((st[1] & 1) != 0) {
            pl[0] &= 0xFD;
        } else {
            pl[0] |= 2;
        }
        if ((u8)(pl[9] - 0xB) < 2) {
            func_80053A30();
        }
        if ((D_80098A58 & D_8008DD54[st[4]]) != 0) {
            break;
        }
        pl[0] |= 2;
        st[0] = 0;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063C30);
#endif

extern s32 Screen_fx_slot[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the four 12-byte records at Screen_fx_slot. */
void func_80063EF0(void) {
    s32 *rec = Screen_fx_slot;
    s32 i = 0; /* the first update through an index, as the original schedules it */

    do {
        i++;
        rec[0] = 0;
        rec[1] = 0;
        rec[2] = 0;
        rec += 3;
    } while (i < 4);
}

/* The 12-byte records at Screen_fx_slot: with a negative index, ORs every record's byte at +1 into a counter until it reaches 4 (a negative byte restarts it),
 * calls func_8002EE90 and func_80063EF0; with an index, clears that record's byte at +0 and calls func_8002EE90 if its byte at +1 is set. */
void func_80063F28(s32 idx) {
    s8 *rec;
    s32 i;

    if (idx < 0) {
        rec = (s8 *)Screen_fx_slot;
        i = 0;
        do {
            i |= rec[1];
            i++;
            rec += 12;
        } while (i < 4);
        if (i != 0) {
            func_8002EE90(0x3FF, 2);
        }
        func_80063EF0();
        return;
    }
    rec = (s8 *)Screen_fx_slot + idx * 12;
    rec[0] = 0;
    if (rec[1] != 0) {
        func_8002EE90(0x3FF, 2);
    }
}

/* The table of effect presets, 8 bytes a row: the handler kind and a parameter as halfwords, then a word (three symbols, one per field: the code adds the row offset to each) */
extern u8 D_8008ECDC[], D_8008ECDE[], D_8008ECE0[];

/* Starts the screen effect `slot` (0..3) from the preset `preset_mode & 0xFF` of the table D_8008ECDC: marks the slot active and fills its kind, parameter and word from the row and its mode byte from `preset_mode >> 16`.
 * With a non-negative `preset_mode` it also marks the slot started and calls func_8002EE90(0x3FF, 1); a negative `preset_mode` leaves it unstarted. The START screen's first step calls it with (0, 0x20006). */
/* PS1-layout: the preset row is addressed by its byte offset */
void Screen_fx_start(s32 slot, s32 preset_mode) {
    EffectRec *rec = (EffectRec *)Screen_fx_slot + slot;
    u32 off = (preset_mode & 0xFF) * 8;

    rec->active = 1;
    rec->mode = preset_mode >> 16;
    rec->param = *(u16 *)(D_8008ECDE + off);
    rec->kind = *(u16 *)(D_8008ECDC + off);
    rec->word = *(s32 *)(D_8008ECE0 + off);
    if (preset_mode >= 0) {
        rec->started = 1;
        func_8002EE90(0x3FF, 1);
    } else {
        rec->started = 0;
    }
}
