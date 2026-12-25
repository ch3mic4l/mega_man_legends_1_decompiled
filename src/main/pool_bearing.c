#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

extern u8 D_8009F108[], Pool_class40_records[], Pool_child_effect_records[], Pool_class60_records[], Pool_class80_records[], Pool_classE0_records[]; /* the pools, as bytes */
extern u32 Pool_class20_in_use, Pool_class40_in_use, Pool_child_effect_in_use, Pool_class60_in_use, Pool_classE0_in_use; /* each pool's in-use bits (bit 31 - n: slot n) */
extern u32 Pool_child_effect_pending, Pool_class40_pending, Pool_class60_pending; /* pending bits */
extern s32 Pool_class80_in_use[]; /* the 64-record pool's two in-use words */

/* Takes the first free record of the two banks of 32 records of 0x48 bytes at Pool_class80_records (in-use bits Pool_class80_in_use[0] and [1]): marks it used,
 * clears its header fields and returns it (0 when all 64 are used).
 * MATCHING (m7-farmperm4, a farm permuter form); its pc_functest test stays as the equivalence test. codegen: the bank's in-use word is read once into `in_use` ahead of the
 * scan, and the record address is computed after the bit is set. */
u8 *Pool_take_small_effect(void) {
    u32 in_use;
    s32 bank_index, slot_index;

    for (bank_index = 0; bank_index < 2; bank_index++) {
        in_use = Pool_class80_in_use[bank_index];
        for (slot_index = 0; slot_index < 0x20; slot_index++) {
            if ((s32)(in_use << slot_index) >= 0) {
                u8 *slot;

                Pool_class80_in_use[bank_index] |= (1u << 31) >> slot_index;
                slot = Pool_class80_records + (slot_index + ((u32)bank_index << 5)) * 0x48;
                *(s16 *)(slot + 2) = 0; /* PS1-layout */
                *(u32 *)(slot + 4) = 0;
                *(u32 *)(slot + 0xC) = 0;
                *(u32 *)(slot + 8) = 0;
                slot[6] = 3;
                *(u32 *)(slot + 0x10) = 0;
                PC_HOOK(key_take, slot, 0x14);
                return slot;
            }
        }
    }
    PC_HOOK(drop_give_way);
    return 0;
}

/* The head of a slot of the class 0xC0 and 0xE0 pools as the take functions clear it: the ObjHdr, the byte after it and three words.
 * Pool_take_classC0_object and Pool_take_classE0_object store f10 and hdr.mask through it (two fields, the 2026-11-10 view rule) and keep
 * the other clears as the PS1-layout lane stores of their sibling Pool_take_classE0_object_at: the asm moves only the +0x10 clear above the
 * in-use word's store (cc1 lets a record member's store pass a fixed scalar global, not a cast store); f08 and f0C as members as well move
 * too (7 lines, m7-promo1). */
typedef struct {
    ObjHdr hdr; /* 0x00..0x06 */
    u8 f07;     /* 0x07 */
    u32 f08;    /* 0x08 */
    u32 f0C;    /* 0x0C */
    u32 f10;    /* 0x10 */
} ObjSlotHdr;
PS1_LAYOUT(ObjSlotHdr, 0x14);

extern u8 Pool_classC0_records[]; /* 16 slots of 0x24 bytes (the pool Pool_reset_actor_pools empties) */
extern u32 Pool_classC0_in_use; /* the pool's in-use bits (bit 31 - n: slot n) */

/* Reserves the first free class 0xC0 slot, clears its header and returns it. A full 16-slot pool returns NULL.
 * Native test: src/pc/functest/Pool_take_classC0_object.c (the 16-slot pool: first-free slot of every word, the low 16 bits ignored and kept, the six fields). */
u8 *Pool_take_classC0_object(void) {
    s32 slot_index;
    u32 in_use = Pool_classC0_in_use;

    for (slot_index = 0; slot_index < 16; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = Pool_classC0_records + slot_index * 0x24;
            ObjSlotHdr *head = (ObjSlotHdr *)slot;

            head->f10 = 0;
            Pool_classC0_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            head->hdr.mask = 3;
            PC_HOOK(key_take, slot, 0);
            return slot;
        }
    }
    return 0;
}

/* Reserves the first free class 0xE0 object slot in Pool_classE0_records, clears its header and returns it. A full 32-slot pool returns NULL.
 * Native test: src/pc/functest/Pool_take_classE0_object.c (the 32-record pool: first-free record of every word, the whole word used, the six fields). */
u8 *Pool_take_classE0_object(void) {
    s32 slot_index;
    u32 in_use = Pool_classE0_in_use;

    for (slot_index = 0; slot_index < 0x20; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = Pool_classE0_records + slot_index * 0x50;
            ObjSlotHdr *head = (ObjSlotHdr *)slot;

            head->f10 = 0;
            Pool_classE0_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            head->hdr.mask = 3;
            PC_HOOK(key_take, slot, 0x14);
            return slot;
        }
    }
    return 0;
}

/* Reserves slot_index in the class 0xE0 pool and clears its header. Callers supply indices 0 through 31.
 * An occupied slot or index of 32 or above returns NULL. Native test: src/pc/functest/Pool_take_classE0_object_at.c. */
u8 *Pool_take_classE0_object_at(s32 slot_index) {
    extern u32 Pool_classE0_in_use;
    u8 *rec;

    if (slot_index < 0x20) {
        if ((s32)(Pool_classE0_in_use << slot_index) >= 0) {
            rec = Pool_classE0_records + slot_index * 0x50;
            Pool_classE0_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(rec + 2) = 0;
            *(u32 *)(rec + 4) = 0;
            *(u32 *)(rec + 0xC) = 0;
            *(u32 *)(rec + 8) = 0;
            rec[6] = 3;
            *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
            PC_HOOK(key_take, rec, 0x14);
            return rec;
        }
        return 0;
    }
    return 0;
}

extern u32 Pool_class20_pending;

/* Returns the record `rec` of the 0x3C0-byte pool to the pool: its bit goes into the pending word, which is then masked by the in-use bits.
 * Called with the pointer of address 0 too (a companion whose allocation failed, st05 St05_free_actor_and_companion): the index is then formed from the numeric
 * address as the original does (unsigned 32-bit subtraction; PS1_A_LOW keeps 0 at 0), and the variable shift uses its low five bits.
 * Native test: src/pc/functest/Pool_defer_class20_free.c. */
void Pool_defer_class20_free(u8 *rec) {
    u32 slot_index = (PS1_A_LOW(rec) - PS1_A(D_8009F108)) / 960;

    Pool_class20_pending |= (1u << 31) >> PS1_SHIFT_COUNT(slot_index);
    Pool_class20_pending &= Pool_class20_in_use;
    PC_HOOK(key_free, rec);
    *rec = 0;
}

/* Returns the record `rec` of the 0x5A4-byte pool to the pool: its bit goes into the pending word, which is then masked by the in-use bits. */
void Pool_defer_class40_free(u8 *rec) {
    u32 slot_index = (u32)(rec - Pool_class40_records) / 0x5A4;

    Pool_class40_pending |= (1u << 31) >> slot_index;
    Pool_class40_pending &= Pool_class40_in_use;
    PC_HOOK(key_free, rec);
    *rec = 0;
}

/* Returns the record `rec` of the 32-slot pool at Pool_class60_records (0x10C bytes each) to the pool: its bit goes into the pending word Pool_class60_pending, which is
 * then masked by the in-use word Pool_class60_in_use, and the slot's first byte is cleared.
 * Native test: src/pc/functest/Pool_defer_class60_free.c (every slot 0..31 at three byte offsets, the asm's magic-number division as the model). */
void Pool_defer_class60_free(u8 *rec) {
    u32 slot_index = (u32)(rec - Pool_class60_records) / 0x10C;

    Pool_class60_pending |= (1u << 31) >> PS1_SHIFT_COUNT(slot_index);
    Pool_class60_pending &= Pool_class60_in_use;
    PC_HOOK(key_free, rec);
    *rec = 0;
}

/* Queues a slot from the 16-record child-effect pool for release and clears its flag byte.
 * Records its pending bit only while its in-use bit is set. The pool sweep clears the
 * in-use bit later. Native test: src/pc/functest/Pool_defer_child_effect_free.c. */
void Pool_defer_child_effect_free(u8 *slot) {
    u32 slot_index = (u32)(slot - Pool_child_effect_records) / 0x10C;

    Pool_child_effect_pending |= (1u << 31) >> PS1_SHIFT_COUNT(slot_index);
    Pool_child_effect_pending &= Pool_child_effect_in_use;
    PC_HOOK(key_free, slot);
    *slot = 0;
}

extern u8 Pool_class80_records[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Pool_class80_pending[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Pool_class80_in_use[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Schedules a 0x48-byte effect slot to be freed and clears its first byte. Sets the slot's pending bit,
 * masks the pending word with the bank's in-use bits and leaves the final release to Pool_flush_pending_frees. */
void Pool_release_small_effect(u8 *rec) {
    s32 bank_offset;
    s32 *pending;
    s32 pending_bits;
    u32 slot_index;

    slot_index = (u32)(rec - Pool_class80_records) / 72;
    bank_offset = ((u32)(rec - Pool_class80_records) / 2304) * 4;
    pending = (s32 *)((u8 *)Pool_class80_pending + bank_offset);
    pending_bits = *pending | (0x80000000U >> (slot_index & 0x1F));
    *pending = pending_bits;
    *pending = pending_bits & *(s32 *)((u8 *)Pool_class80_in_use + bank_offset);
    PC_HOOK(key_free, rec);
    *rec = 0;
}


/* Frees a slot of the 0x24-byte pool at Pool_classC0_records: sets its bit in the free mask Pool_classC0_pending (from the top), masks it with Pool_classC0_in_use, clears the slot's first byte.
 * Native tests: src/pc/functest/Pool_defer_classC0_free.c and Pool_defer_classE0_free.c. */
void Pool_defer_classC0_free(u8 *rec) {
    extern u32 Pool_classC0_pending, Pool_classC0_in_use;
    u32 pending_bits;

    pending_bits = Pool_classC0_pending | ((1U << 31) >> ((u32)(rec - Pool_classC0_records) / 36));
    Pool_classC0_pending = pending_bits;
    Pool_classC0_pending = pending_bits & Pool_classC0_in_use;
    PC_HOOK(key_free, rec);
    *rec = 0;
}

/* Marks a 0x50-byte slot from Pool_classE0_records to be freed at the next pool sweep.
 * The pending word Pool_classE0_pending is masked by the in-use word Pool_classE0_in_use, and the slot's first byte is cleared. */
void Pool_defer_classE0_free(u8 *rec) {
    extern u32 Pool_classE0_pending, Pool_classE0_in_use;
    u32 pending_bits;

    pending_bits = Pool_classE0_pending | ((1U << 31) >> ((u32)(rec - Pool_classE0_records) / 80));
    Pool_classE0_pending = pending_bits;
    Pool_classE0_pending = pending_bits & Pool_classE0_in_use;
    PC_HOOK(key_free, rec);
    *rec = 0;
}

/* Pool_class80_pending and Pool_class80_in_use are the first words of two bit-set arrays (declared above). */
extern u32 Pool_child_effect_pending, Pool_class20_pending, Pool_class40_pending, Pool_class60_pending, Pool_class80_pending_high, Pool_classC0_pending, Pool_classE0_pending; /* pending bits */
extern u32 Pool_child_effect_in_use, Pool_class20_in_use, Pool_class40_in_use, Pool_class60_in_use, Pool_class80_in_use_high, Pool_classC0_in_use, Pool_classE0_in_use;  /* the words they are cleared from */

/* Flushes the deferred frees during stage frame housekeeping by taking and clearing all eight pending words, then clearing the corresponding in-use bits. */
#ifdef NON_MATCHING
void Pool_flush_pending_frees(void) {
    u32 pending_16x10c = Pool_child_effect_pending, pending_3c0 = Pool_class20_pending, pending_5a4 = Pool_class40_pending, pending_32x10c = Pool_class60_pending;
    u32 pending_48_bank0 = Pool_class80_pending[0], pending_48_bank1 = Pool_class80_pending_high, pending_24 = Pool_classC0_pending, pending_50 = Pool_classE0_pending;

    Pool_child_effect_pending = 0;
    Pool_class20_pending = 0;
    Pool_class40_pending = 0;
    Pool_class60_pending = 0;
    Pool_class80_pending[0] = 0;
    Pool_class80_pending_high = 0;
    Pool_classC0_pending = 0;
    Pool_classE0_pending = 0;
    Pool_child_effect_in_use &= ~pending_16x10c;
    Pool_class20_in_use &= ~pending_3c0;
    Pool_class40_in_use &= ~pending_5a4;
    Pool_class60_in_use &= ~pending_32x10c;
    Pool_class80_in_use[0] &= ~pending_48_bank0;
    Pool_class80_in_use_high &= ~pending_48_bank1;
    Pool_classC0_in_use &= ~pending_24;
    Pool_classE0_in_use &= ~pending_50;
}
#else
extern s32 Pool_class80_pending_word __asm__("Pool_class80_pending");
extern s32 Pool_class80_in_use_word __asm__("Pool_class80_in_use");

/* PS1EXACT(FM8-R R1/M6): scalar aliases of the two array heads give separate absolute accesses to bank zero. */
void Pool_flush_pending_frees(void) {
    u32 pending_16x10c = Pool_child_effect_pending, pending_3c0 = Pool_class20_pending, pending_5a4 = Pool_class40_pending, pending_32x10c = Pool_class60_pending;
    u32 pending_48_bank0 = Pool_class80_pending_word, pending_48_bank1 = Pool_class80_pending_high, pending_24 = Pool_classC0_pending, pending_50 = Pool_classE0_pending;

    Pool_child_effect_pending = 0;
    Pool_class20_pending = 0;
    Pool_class40_pending = 0;
    Pool_class60_pending = 0;
    Pool_class80_pending_word = 0;
    Pool_class80_pending_high = 0;
    Pool_classC0_pending = 0;
    Pool_classE0_pending = 0;
    Pool_child_effect_in_use &= ~pending_16x10c;
    Pool_class20_in_use &= ~pending_3c0;
    Pool_class40_in_use &= ~pending_5a4;
    Pool_class60_in_use &= ~pending_32x10c;
    Pool_class80_in_use_word &= ~pending_48_bank0;
    Pool_class80_in_use_high &= ~pending_48_bank1;
    Pool_classC0_in_use &= ~pending_24;
    Pool_classE0_in_use &= ~pending_50;
}
#endif

/* Return a signed yaw step from current_angle toward the target bearing.
 * Use the full residual when it is below twice the halfword step size.
 * At exactly half a turn, use the reverse residual test and a positive sign. */
s32 Bearing_step_yaw(SVECTOR *from, SVECTOR *to, s16 current_angle, s32 step_size) {
    s16 step = step_size;
    u32 delta = (Bearing_between_svec(from, to) - current_angle) & 0xFFF;

    if (delta < 0x800 && delta < ((u32)(s16)step_size << 1)) {
        step = delta;
    } else if (delta >= 0x800 && 0x1000 - delta < ((u32)(s32)step << 1)) {
        step = 0x1000 - delta;
    }
    if (delta < 0x801) {
        return step;
    }
    /* The return sign-extends a halfword after negation. Removing this cast differs by 6 lines. */
    return (s16)-step;
}

/* Return a signed pitch step toward the elevation of the second point.
 * As in Bearing_step_yaw, a residual below twice the step can replace it.
 * A half-turn residual takes the reverse test and keeps the positive sign. */
s32 Bearing_step_pitch(SVECTOR *a, SVECTOR *b, s16 base, s16 lim) {
    s16 step = lim;
    u32 d = (Math_pitch_between_positions(a, b) - base) & 0xFFF;

    if (d < 0x800 && d < ((u32)(s32)lim << 1)) {
        step = d;
    } else if (d >= 0x800 && 0x1000 - d < ((u32)(s32)step << 1)) {
        step = 0x1000 - d;
    }
    if (d < 0x801) {
        return step;
    }
    return (s16)-step; /* the (s16) cast is needed: without it 6 differing lines (formlint) */
}

/* Returns the signed step that turns the angle current toward target the short way round (0x1000 units a turn), at most limit
 * either way. All three arguments are used as halfwords. */
/* `step` is a register-only s16 copy of limit (the asm has no halfword load or store of it): all 209 direct calls, all in the overlays, pass a
 * sign-extended halfword or byte or the constant 0x40, and no data word holds the function's address, so the value fits (caller table:
 * docs/hard/hard-m7-opusform4.md, OF4-Q2). The functest covers both s16 extremes and one step outside them. */
/* FAKEMATCH(narrow-latch): register-only s16 copy of an s32 whose callers pass values that fit s16 (narrow copy refused 2026-11-01; P-Q1, user 2026-11-29; OF4-Q2 (a), user 2026-12-04) */
s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
    s16 step = limit;
    s16 delta; /* s16 NEEDED: the asm sign-extends the difference; s32 gives 10 differing lines, 96 B (formlint) */

    delta = target - current;
    if (delta < 0) {
        delta += 0x1000;
    }
    if (delta < 0x800) {
        if (delta < (s16)limit) {
            step = delta;
        }
    } else {
        if ((s16)limit > 0x1000 - delta) {
            step = delta - 0x1000;
        } else {
            step = -limit;
        }
    }
    return step;
}

/* Tests the bearing from the first VECTOR to the second against two angular windows, with the second centered half a turn back.
 * The unsigned differences wrap modulo 0x1000. Stage shot and contact tests call this helper. */
s32 Bearing_in_opposed_windows_vec(VECTOR *from, s32 first_center, s32 first_half_width, VECTOR *to, s32 second_center, s32 second_half_width) {
    u32 bearing = Bearing_between_vec(from, to);
    u32 opposed_center = (u32)second_center - 0x800;
    u32 second_delta = ((u32)second_half_width + (bearing - opposed_center)) & 0xFFF;
    u32 first_delta = ((u32)first_half_width + (bearing - (u32)first_center)) & 0xFFF;

    if ((s32)first_delta <= (s32)((u32)first_half_width << 0x10) >> 0xF) {
        if ((s32)second_delta <= (s32)((u32)second_half_width << 0x10) >> 0xF) {
            return 1;
        }
    }
    return 0;
}

/* Test the bearing from the first point to the second against both
 * supplied windows. Wrap each difference to one 0x1000-unit turn.
 * Stage enemies use this check to choose their next contact action. */
s32 Bearing_in_windows_vec(VECTOR *from, s32 first_center, s32 first_half_width, VECTOR *to, s32 second_center, s32 second_half_width) {
    u32 bearing = Bearing_between_vec(from, to);
    u32 second_delta = ((u32)second_half_width + (bearing - (u32)second_center)) & 0xFFF;
    u32 first_delta = ((u32)first_half_width + (bearing - (u32)first_center)) & 0xFFF;

    if ((s32)first_delta <= (s32)((u32)first_half_width << 0x10) >> 0xF) {
        if ((s32)second_delta <= (s32)((u32)second_half_width << 0x10) >> 0xF) {
            return 1;
        }
    }
    return 0;
}

/* The SVECTOR form of Bearing_in_opposed_windows_vec. The first window uses the supplied center, and the second center rotates back by half a turn.
 * Each unsigned difference wraps modulo 0x1000. */
s32 Bearing_in_opposed_windows_svec(SVECTOR *from, s32 first_center, s32 first_half_width, SVECTOR *to, s32 second_center, s32 second_half_width) {
    u32 bearing = Bearing_between_svec(from, to);
    u32 opposed_center = (u32)second_center - 0x800;
    u32 second_delta = ((u32)second_half_width + (bearing - opposed_center)) & 0xFFF;
    u32 first_delta = ((u32)first_half_width + (bearing - (u32)first_center)) & 0xFFF;

    if ((s32)first_delta <= (s32)((u32)first_half_width << 0x10) >> 0xF) {
        if ((s32)second_delta <= (s32)((u32)second_half_width << 0x10) >> 0xF) {
            return 1;
        }
    }
    return 0;
}

/* Returns a bearing rotated by its sector and encodes the sector in bits 16–17. The reference angle centers the sectors.
 * A zero low halfword in quadrants selects two sectors. Other values select four. The low bit of to->pad selects the supplied position pair,
 * with the fallback bearing taken from to to Bearing_default_target. Stage 5 actor turn code calls both modes. Proposed name: Bearing_turn_quadrant. */
extern u8 Bearing_default_target[]; /* not $gp in the asm: size over 32 or unsized */

/* `sectors` is a register-only u16 copy of quadrants (asm `andi v0,s1,0xffff`, no halfword load or store of it): all 40 direct calls in main
 * and the overlays pass 0 or 1 and no data word holds the function's address, so the value fits (P-Q1). The functest covers 0, 1, 0x7FFF,
 * 0xFFFF, 0x10000 and negative words. The plain `(quadrants & 0xFFFF) == 0` swaps s1 and s2 (5 differing lines). */
/* FAKEMATCH(narrow-latch, edited body): register-only u16 copy of an s32 whose callers pass 0 or 1 (narrow copy refused 2026-11-01; P-Q1, user 2026-11-29 09:4x) */
s32 Bearing_turn_quadrant(SVECTOR *from, SVECTOR *to, s16 angle, s32 quadrants) {
    s32 result = 0;
    s32 target_bearing;
    u16 sectors = quadrants; /* only the low halfword selects the mode (the old (quadrants & 0xFFFF) == 0 test) */

    if (to->pad & 1) {
        target_bearing = Bearing_between_svec(from, to);
    } else {
        target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
    }
    if (sectors == 0) {
        s32 bearing = (s16)target_bearing; /* (s16) NEEDED: without it 8 differing lines, 304 B (formlint) */

        if (((bearing - angle + 0x400) & 0xFFF) < 0x800) {
            result = (bearing + 0x800) & 0xFFF;
        } else {
            result = (target_bearing & 0xFFF) | 0x10000;
        }
    } else {
        s32 bearing = (s16)target_bearing; /* (s16) NEEDED: without it 16 differing lines, 304 B (formlint) */
        s32 angle_delta = bearing - angle;

        if (((angle_delta + 0x200) & 0xFFF) < 0x400) {
            result = (bearing + 0x800) & 0xFFF;
        } else if (((angle_delta + 0x600) & 0xFFF) < 0x400) {
            result = ((bearing - 0x400) & 0xFFF) | 0x30000;
        } else if (((angle_delta + 0xA00) & 0xFFF) < 0x400) {
            result = (target_bearing & 0xFFF) | 0x10000;
        } else if (((angle_delta + 0xE00) & 0xFFF) < 0x400) {
            result = ((bearing + 0x400) & 0xFFF) | 0x20000;
        }
    }
    return result;
}
