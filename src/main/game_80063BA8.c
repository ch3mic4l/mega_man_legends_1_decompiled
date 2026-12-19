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
#include "reqrec.h"


extern ReqRec D_800987B0[1]; /* addressed by lui/%lo, not $gp: `absolute_externs` in config/compilers.yaml (D1, user 2026-11-19) */

/* Clears the three words of the 12-byte request record at D_800987B0 (the named field macros: one word store each on PS1; include/reqrec.h). */
void Player_clear_request(void) {
    PS1_SET_BYTE_QUAD(D_800987B0[0].active, D_800987B0[0].flags, D_800987B0[0].phase, D_800987B0[0].f03, 0, 0, 0, 0);
    PS1_SET_BYTE_BYTE_HALF(D_800987B0[0].arg_a, D_800987B0[0].arg_b, D_800987B0[0].f06, 0, 0, 0);
    D_800987B0[0].value = 0;
}

extern s8 D_800C1B10[]; /* Game_work: the state byte */

/* Posts a request into the record D_800987B0 while the state byte of Game_work is 3: the flags byte, the phase 2 when flags bit 1 is set
 * (else 0) with +3 cleared, the two arguments, the halfword +6 cleared, the value; the active byte is set first. */
void Player_post_request(s32 value, s32 flags, s32 arg_a, s32 arg_b) {
    ReqRec *req = D_800987B0; /* the record address the asm holds in $t0 from the top, for the four later fields */

    if (D_800C1B10[0] == 3) {
        D_800987B0[0].active = 1;
        D_800987B0[0].flags = flags;
        if (flags & 2) {
            PS1_SET_BYTE_PAIR(D_800987B0[0].phase, D_800987B0[0].f03, 2, 0);
        } else {
            PS1_SET_BYTE_PAIR(D_800987B0[0].phase, D_800987B0[0].f03, 0, 0);
        }
        req->arg_a = arg_a;
        req->arg_b = arg_b;
        req->f06 = 0;
        req->value = value;
    }
}

/* The message-window flags (bit 30: a window has an answer). An unsized array, not the scalar of include/startscr.h: the scalar is addressed
 * gp-relative, the code here loads it with lui+lw. */
extern s32 D_80098A58[];

#ifdef NON_MATCHING
/* FUNCTIONAL (m7-ubfree2fix r1): this body builds byte-identical with the D1 amendment (tools/diff.py MATCH, 704 B), but the original
 * indexes Player_request_hold_bits (a 16-byte symbol, four words; Screen_fx_handlers after it is the effect dispatch table of game_80064060.c) with the
 * request's unchecked u8 arg_a, and no caller invariant bounding arg_a is proven (Player_post_request has 292 C call sites). So that indexed
 * form builds for the PS1 only (the PS1-exact arm below, [P21]), and this PC body reads the hold-off word the original reads, at the
 * table's address + 4 * arg_a in the RAM image
 * (inside main RAM for every u8: defined C). Equivalence test: src/pc/functest/Player_step_request.c. */
extern u32 Player_request_hold_bits[]; /* per request: the D_80098A58 bits that hold it off */
/* PS1-layout: the word at Player_request_hold_bits + 4 * i through the RAM image, for any u8 i (the extent past the 16-byte symbol is unproven). */
#define REQ_HOLD_BITS(i) (*PS1_P(u32, PS1_A(Player_request_hold_bits) + (u32)(i) * 4))

/* Steps the two-phase request that Player_post_request posts in D_800987B0, on the first player's record: phase 0 and 2 set the record's state bytes and
 * call Moji_start_stage_message with the request's two arguments, phase 1 and 3 hold bit 1 of the record's flag byte (set or cleared by request flag 1) until
 * D_80098A58 no longer holds the request off, then apply the flags (4, 8, 0x10: bit 1, +0xA, +0x449) and clear the active byte. */
void Player_step_request(void) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    ReqRec *req = D_800987B0;

    if ((s8)req->active == 0) {
        return;
    }
    switch ((s8)req->phase) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        pl->f184 = 0;
        pl->f44D = 0;
        req->phase++;
        Moji_start_stage_message(req->arg_a, req->arg_b);
        if ((req->flags & 0x10) != 0) {
            pl->f449 = 1;
        }
        break;
    case 1:
        if ((req->flags & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
            break;
        }
        if ((req->flags & 4) == 0) {
            pl->f00 |= 2;
        }
        if ((req->flags & 8) == 0 && pl->f09 == 0x10) {
            pl->f0A++;
        }
        if ((req->flags & 0x10) != 0) {
            pl->f449 = 0;
        }
        req->active = 0;
        break;
    case 2:
        pl->f184 = 0;
        pl->f44D = 0;
        req->phase++;
        Moji_start_stage_message(req->arg_a, req->arg_b);
        break;
    case 3:
        if ((req->flags & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
            break;
        }
        pl->f00 |= 2;
        req->active = 0;
        break;
    }
}
#undef REQ_HOLD_BITS
#else
extern u32 Player_request_hold_bits[];
/* PS1EXACT(P5 bound-overrun): indexes the four-word Player_request_hold_bits by the unchecked u8 arg_a, as the original */
void Player_step_request(void) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    ReqRec *req = D_800987B0;

    if ((s8)req->active == 0) {
        return;
    }
    switch ((s8)req->phase) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        pl->f184 = 0;
        pl->f44D = 0;
        req->phase++;
        Moji_start_stage_message(req->arg_a, req->arg_b);
        if ((req->flags & 0x10) != 0) {
            pl->f449 = 1;
        }
        break;
    case 1:
        if ((req->flags & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58[0] & Player_request_hold_bits[req->arg_a]) != 0) {
            break;
        }
        if ((req->flags & 4) == 0) {
            pl->f00 |= 2;
        }
        if ((req->flags & 8) == 0 && pl->f09 == 0x10) {
            pl->f0A++;
        }
        if ((req->flags & 0x10) != 0) {
            pl->f449 = 0;
        }
        req->active = 0;
        break;
    case 2:
        pl->f184 = 0;
        pl->f44D = 0;
        req->phase++;
        Moji_start_stage_message(req->arg_a, req->arg_b);
        break;
    case 3:
        if ((req->flags & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58[0] & Player_request_hold_bits[req->arg_a]) != 0) {
            break;
        }
        pl->f00 |= 2;
        req->active = 0;
        break;
    }
}
#endif

extern EffectRec Screen_fx_slot[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the four 12-byte records at Screen_fx_slot. */
void Screen_fx_clear_slots(void) {
    s32 *slot_words = (s32 *)Screen_fx_slot;
    s32 slots_cleared = 0; /* the loop counts up before the stores */

    do {
        slots_cleared++;
        slot_words[0] = 0;
        slot_words[1] = 0;
        slot_words[2] = 0;
        slot_words += 3;
    } while (slots_cleared < 4);
}

/* The 12-byte records at Screen_fx_slot: with a negative index, ORs every record's byte at +1 into a counter until it reaches 4 (a negative byte restarts it),
 * calls Pool_apply_flags and Screen_fx_clear_slots; with an index, clears that record's byte at +0 and calls Pool_apply_flags if its byte at +1 is set. */
void Screen_fx_stop(s32 slot) {
    EffectRec *slot_bytes;
    s32 slot_or_started;

    if (slot < 0) {
        slot_bytes = Screen_fx_slot;
        slot_or_started = 0;
        do {
            slot_or_started |= slot_bytes->started;
            slot_or_started++;
            slot_bytes++;
        } while (slot_or_started < 4);
        if (slot_or_started != 0) {
            Pool_apply_flags(0x3FF, 2);
        }
        Screen_fx_clear_slots();
        return;
    }
    slot_bytes = Screen_fx_slot + slot;
    slot_bytes->active = 0;
    if (slot_bytes->started != 0) {
        Pool_apply_flags(0x3FF, 2);
    }
}

/* The table of effect presets, 8 bytes a row: the handler kind and a parameter as halfwords, then a word (three symbols, one per field: the code adds the row offset to each) */
extern u8 Screen_fx_preset_kinds[], Screen_fx_preset_params[], Screen_fx_preset_words[];

/* Starts the screen effect `slot` (0..3) from the preset `preset_mode & 0xFF` of the table Screen_fx_preset_kinds: marks the slot active and fills its kind, parameter and word from the row and its mode byte from `preset_mode >> 16`.
 * With a non-negative `preset_mode` it also marks the slot started and calls Pool_apply_flags(0x3FF, 1); a negative `preset_mode` leaves it unstarted. The START screen's first step calls it with (0, 0x20006). */
/* PS1-layout: the preset row is addressed by its byte offset */
void Screen_fx_start(s32 slot, s32 preset_mode) {
    EffectRec *rec = Screen_fx_slot + slot;
    u32 off = (preset_mode & 0xFF) * 8;

    rec->active = 1;
    rec->mode = preset_mode >> 16;
    rec->param = *(u16 *)(Screen_fx_preset_params + off);
    rec->kind = *(u16 *)(Screen_fx_preset_kinds + off);
    rec->word = *(s32 *)(Screen_fx_preset_words + off);
    if (preset_mode >= 0) {
        rec->started = 1;
        Pool_apply_flags(0x3FF, 1);
    } else {
        rec->started = 0;
    }
}
