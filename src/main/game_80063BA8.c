#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ps1ops.h"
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
#include "islandmap.h"
#include "cdqueue.h"
#include "dbgmenu.h"
#include "cornerrec.h"


/* The request record D_800987B0 (PS1-layout, 12 bytes) that func_80063BC8 posts and func_80063C30 steps: the active byte (+0), the request
 * flags (+1), the phase (+2; func_80063C30 steps its low byte), the two arguments of func_80053A08 (+4, +5), a halfword cleared with the
 * post (+6) and the posted value (+8). */
typedef struct {
    u8 active;  /* 0x00 */
    u8 flags;   /* 0x01 */
    s16 phase;  /* 0x02 */
    u8 arg_a;   /* 0x04 */
    u8 arg_b;   /* 0x05 */
    s16 f06;    /* 0x06 */
    s32 value;  /* 0x08 */
} ReqRec;
PS1_LAYOUT(ReqRec, 12);
extern ReqRec D_800987B0; /* addressed by lui/%lo, not $gp: `absolute_externs` in config/compilers.yaml (D1, user 2026-11-19) */

/* Clears the three words of the 12-byte request record at D_800987B0 (the named field macros: one word store each on PS1). */
void func_80063BA8(void) {
    PS1_SET_BYTE_BYTE_HALF(D_800987B0.active, D_800987B0.flags, D_800987B0.phase, 0, 0, 0);
    PS1_SET_BYTE_BYTE_HALF(D_800987B0.arg_a, D_800987B0.arg_b, D_800987B0.f06, 0, 0, 0);
    D_800987B0.value = 0;
}

extern s8 D_800C1B10[]; /* Game_work: the state byte */

/* Posts a request into the record D_800987B0 while the state byte of Game_work is 3: the flags byte, the phase 2 when flags bit 1 is set
 * (else 0), the two arguments, the halfword +6 cleared, the value; the active byte is set first. */
void func_80063BC8(s32 value, s32 flags, s32 arg_a, s32 arg_b) {
    ReqRec *req = &D_800987B0; /* the record address the asm holds in $t0 from the top, for the four later fields */

    if (D_800C1B10[0] == 3) {
        D_800987B0.active = 1;
        D_800987B0.flags = flags;
        if (flags & 2) {
            D_800987B0.phase = 2;
        } else {
            D_800987B0.phase = 0;
        }
        req->arg_a = arg_a;
        req->arg_b = arg_b;
        req->f06 = 0;
        req->value = value;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: the active byte D_800987B0[0] is loaded by its own lui+lb in the original, while cc1 shares the register req holds for any defined read of it
 * (req[0], D_800987B0[0], a record view; tools/diff.py --nonmatching: this form 31 differing lines, score 823, 704 B expected; the best defined variants 11-12 lines,
 * scores 728-923; docs/hard-m7-mainseventh1.md). Only the read D_800987B1[-1], before the start of
 * its array object (undefined C), matched. Equivalence test: src/pc/functest/func_80063C30.c. */
extern u32 D_8008DD54[]; /* per request: the D_80098A58 bits that hold it off */
/* The message-window flags (bit 30: a window has an answer). An unsized array, not the scalar of include/startscr.h: the scalar is addressed
 * gp-relative, the code here loads it with lui+lw. */
extern s32 D_80098A58[];

/* Steps the two-phase request that func_80063BC8 posts in D_800987B0, on the first player's record: phase 0 and 2 set the record's state bytes and
 * call func_80053A08 with the request's two arguments, phase 1 and 3 hold bit 1 of the record's flag byte (set or cleared by request flag 1) until
 * D_80098A58 no longer holds the request off, then apply the flags (4, 8, 0x10: bit 1, +0xA, +0x449) and clear the active byte. */
void func_80063C30(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *req = (u8 *)&D_800987B0; /* PS1-layout */

    if ((s8)req[0] == 0) {
        return;
    }
    switch ((s8)req[2]) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        pl->f184 = 0;
        pl->f44D = 0;
        req[2]++;
        func_80053A08(req[4], req[5]);
        if ((req[1] & 0x10) != 0) {
            pl->f449 = 1;
        }
        break;
    case 1:
        if ((req[1] & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58[0] & D_8008DD54[req[4]]) != 0) {
            break;
        }
        if ((req[1] & 4) == 0) {
            pl->f00 |= 2;
        }
        if ((req[1] & 8) == 0 && pl->f09 == 0x10) {
            pl->f0A++;
        }
        if ((req[1] & 0x10) != 0) {
            pl->f449 = 0;
        }
        req[0] = 0;
        break;
    case 2:
        pl->f184 = 0;
        pl->f44D = 0;
        req[2]++;
        func_80053A08(req[4], req[5]);
        break;
    case 3:
        if ((req[1] & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58[0] & D_8008DD54[req[4]]) != 0) {
            break;
        }
        pl->f00 |= 2;
        req[0] = 0;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80063BA8", func_80063C30);
#endif

extern EffectRec Screen_fx_slot[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the four 12-byte records at Screen_fx_slot. */
void func_80063EF0(void) {
    s32 *rec = (s32 *)Screen_fx_slot;
    s32 i = 0; /* the loop counts up before the stores */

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
            i |= rec[1]; /* PS1-layout */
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
    rec[0] = 0; /* PS1-layout */
    if (rec[1] != 0) { /* PS1-layout */
        func_8002EE90(0x3FF, 2);
    }
}

/* The table of effect presets, 8 bytes a row: the handler kind and a parameter as halfwords, then a word (three symbols, one per field: the code adds the row offset to each) */
extern u8 D_8008ECDC[], D_8008ECDE[], D_8008ECE0[];

/* Starts the screen effect `slot` (0..3) from the preset `preset_mode & 0xFF` of the table D_8008ECDC: marks the slot active and fills its kind, parameter and word from the row and its mode byte from `preset_mode >> 16`.
 * With a non-negative `preset_mode` it also marks the slot started and calls func_8002EE90(0x3FF, 1); a negative `preset_mode` leaves it unstarted. The START screen's first step calls it with (0, 0x20006). */
/* PS1-layout: the preset row is addressed by its byte offset */
void Screen_fx_start(s32 slot, s32 preset_mode) {
    EffectRec *rec = Screen_fx_slot + slot;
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
