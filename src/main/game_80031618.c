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

extern u8 D_8009F108[], D_800C3580[], D_800BFB20[], D_8009CF88[], D_800A3B40[], D_800BF118[]; /* the pools, as bytes */
extern u32 D_800987E8, D_80098B20, D_800989F0, D_800987CC, D_800989CC; /* each pool's in-use bits (bit 31 - n: slot n) */
extern u32 D_80098A60, D_80098B64, D_80098808; /* pending bits */
extern s32 D_80098838[]; /* the 64-record pool's two in-use words */

/* Takes the first free record of the two banks of 32 records of 0x48 bytes at D_800A3B40 (in-use bits D_80098838[0] and [1]): marks it used,
 * clears its header fields and returns it (0 when all 64 are used).
 * MATCHING (m7-farmperm4, a farm permuter form); its pc_functest test stays as the equivalence test. codegen: the bank's in-use word is read once into `in_use` ahead of the
 * scan, and the record address is computed after the bit is set. */
u8 *func_80031618(void) {
    u32 in_use;
    s32 bank_index, slot_index;

    for (bank_index = 0; bank_index < 2; bank_index++) {
        in_use = D_80098838[bank_index];
        for (slot_index = 0; slot_index < 0x20; slot_index++) {
            if ((s32)(in_use << slot_index) >= 0) {
                u8 *slot;

                D_80098838[bank_index] |= (1u << 31) >> slot_index;
                slot = D_800A3B40 + (slot_index + ((u32)bank_index << 5)) * 0x48;
                *(s16 *)(slot + 2) = 0; /* PS1-layout */
                *(u32 *)(slot + 4) = 0;
                *(u32 *)(slot + 0xC) = 0;
                *(u32 *)(slot + 8) = 0;
                slot[6] = 3;
                *(u32 *)(slot + 0x10) = 0;
                return slot;
            }
        }
    }
    return 0;
}

/* The head of a slot of the class 0xC0 and 0xE0 pools as the take functions clear it: the ObjHdr, the byte after it and three words.
 * Pool_take_classC0_object and Pool_take_classE0_object store +0x10 through it and keep the other clears as the PS1-layout lane stores of
 * their sibling Pool_take_classE0_object_at: the asm moves only the +0x10 clear above the in-use word's store (cc1 lets a record member's
 * store pass a fixed scalar global, not a cast store); f08 and f0C as members as well move too (7 lines, m7-promo1). */
typedef struct {
    ObjHdr hdr; /* 0x00..0x06 */
    u8 f07;     /* 0x07 */
    u32 f08;    /* 0x08 */
    u32 f0C;    /* 0x0C */
    u32 f10;    /* 0x10 */
} ObjSlotHdr;
PS1_LAYOUT(ObjSlotHdr, 0x14);

extern u8 D_800A2D08[]; /* 16 slots of 0x24 bytes (the pool Pool_reset_actor_pools empties) */
extern u32 D_800987EC; /* the pool's in-use bits (bit 31 - n: slot n) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Pool_take_classC0_object.c (pc_functest: the 16-slot pool: first-free slot of every word, the low 16 bits ignored and kept, the six fields); the title-rung RAM compare (M7) is pending.
 * m7-retry41m: the in-use word read once before the loop and the slot indexed in the found arm: 3 differing lines in place (was 26), 120 / 120 B;
 * only the +0x10 clear is scheduled ahead of the in-use word's reload (farm permuter naep11np, 1500 s: no gain). */
/* Reserves the first free class 0xC0 slot, clears its header and returns it. A full 16-slot pool returns NULL. */
u8 *Pool_take_classC0_object(void) {
    s32 slot_index;
    u32 in_use = D_800987EC;

    for (slot_index = 0; slot_index < 16; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = D_800A2D08 + slot_index * 0x24;
            ((ObjSlotHdr *)slot)->f10 = 0;
            D_800987EC |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", Pool_take_classC0_object);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Pool_take_classE0_object.c (pc_functest: the 32-record pool: first-free record of every word, the whole word used, the six fields); the title-rung RAM compare (M7) is pending. Same
 * shape as Pool_take_classC0_object: 3 differing lines in place, 120 / 120 B with the same form and the same leftover (m7-retry41m). */
/* Reserves the first free class 0xE0 object slot in D_800BF118, clears its header and returns it. A full 32-slot pool returns NULL. */
u8 *Pool_take_classE0_object(void) {
    s32 slot_index;
    u32 in_use = D_800989CC;

    for (slot_index = 0; slot_index < 0x20; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = D_800BF118 + slot_index * 0x50;
            ((ObjSlotHdr *)slot)->f10 = 0;
            D_800989CC |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", Pool_take_classE0_object);
#endif

/* Reserves slot_index in the class 0xE0 pool and clears its header. Callers supply indices 0 through 31.
 * An occupied slot or index of 32 or above returns NULL. Native test: src/pc/functest/Pool_take_classE0_object_at.c. */
u8 *Pool_take_classE0_object_at(s32 slot_index) {
    extern u32 D_800989CC;
    u8 *rec;

    if (slot_index < 0x20) {
        if ((s32)(D_800989CC << slot_index) >= 0) {
            rec = D_800BF118 + slot_index * 0x50;
            D_800989CC |= (1u << 31) >> slot_index;
            *(s16 *)(rec + 2) = 0;
            *(u32 *)(rec + 4) = 0;
            *(u32 *)(rec + 0xC) = 0;
            *(u32 *)(rec + 8) = 0;
            rec[6] = 3;
            *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
            return rec;
        }
        return 0;
    }
    return 0;
}

extern u32 D_8009880C;

/* Returns the record `rec` of the 0x3C0-byte pool to the pool: its bit goes into the pending word, which is then masked by the in-use bits.
 * Called with the pointer of address 0 too (a companion whose allocation failed, st05 St05_free_actor_and_companion): the index is then formed from the numeric
 * address as the original does (unsigned 32-bit subtraction; PS1_A_LOW keeps 0 at 0), and the variable shift uses its low five bits.
 * Native test: src/pc/functest/func_80031824.c. */
void func_80031824(u8 *rec) {
    u32 slot_index = (PS1_A_LOW(rec) - PS1_A(D_8009F108)) / 960;

    D_8009880C |= (1u << 31) >> PS1_SHIFT_COUNT(slot_index);
    D_8009880C &= D_800987E8;
    *rec = 0;
}

/* Returns the record `rec` of the 0x5A4-byte pool to the pool: its bit goes into the pending word, which is then masked by the in-use bits. */
void Pool_defer_class40_free(u8 *rec) {
    u32 slot_index = (u32)(rec - D_800C3580) / 0x5A4;

    D_80098B64 |= (1u << 31) >> slot_index;
    D_80098B64 &= D_80098B20;
    *rec = 0;
}

/* Returns the record `rec` of the 32-slot pool at D_8009CF88 (0x10C bytes each) to the pool: its bit goes into the pending word D_80098808, which is
 * then masked by the in-use word D_800987CC, and the slot's first byte is cleared.
 * Native test: src/pc/functest/func_800318D8.c (every slot 0..31 at three byte offsets, the asm's magic-number division as the model). */
void func_800318D8(u8 *rec) {
    u32 slot_index = (u32)(rec - D_8009CF88) / 0x10C;

    D_80098808 |= (1u << 31) >> PS1_SHIFT_COUNT(slot_index);
    D_80098808 &= D_800987CC;
    *rec = 0;
}

/* Queues a slot from the 16-record child-effect pool for release and clears its flag byte.
 * Records its pending bit only while its in-use bit is set. The pool sweep clears the
 * in-use bit later. Native test: src/pc/functest/Pool_defer_child_effect_free.c. */
void Pool_defer_child_effect_free(u8 *slot) {
    u32 slot_index = (u32)(slot - D_800BFB20) / 0x10C;

    D_80098A60 |= (1u << 31) >> PS1_SHIFT_COUNT(slot_index);
    D_80098A60 &= D_800989F0;
    *slot = 0;
}

extern u8 D_800A3B40[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800988C8[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_80098838[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Schedules a 0x48-byte effect slot to be freed and clears its first byte. Sets the slot's pending bit,
 * masks the pending word with the bank's in-use bits and leaves the final release to Pool_flush_pending_frees. */
void func_80031988(u8 *rec) {
    s32 bank_offset;
    s32 *pending;
    s32 pending_bits;
    u32 slot_index;

    slot_index = (u32)(rec - D_800A3B40) / 72;
    bank_offset = ((u32)(rec - D_800A3B40) / 2304) * 4;
    pending = (s32 *)((u8 *)D_800988C8 + bank_offset);
    pending_bits = *pending | (0x80000000U >> (slot_index & 0x1F));
    *pending = pending_bits;
    *pending = pending_bits & *(s32 *)((u8 *)D_80098838 + bank_offset);
    *rec = 0;
}


/* Frees a slot of the 0x24-byte pool at D_800A2D08: sets its bit in the free mask D_80098818 (from the top), masks it with D_800987EC, clears the slot's first byte.
 * Native tests: src/pc/functest/func_800319F4.c and func_80031A4C.c. */
void func_800319F4(u8 *rec) {
    extern u32 D_80098818, D_800987EC;
    u32 pending_bits;

    pending_bits = D_80098818 | ((1U << 31) >> ((u32)(rec - D_800A2D08) / 36));
    D_80098818 = pending_bits;
    D_80098818 = pending_bits & D_800987EC;
    *rec = 0;
}

/* Marks a 0x50-byte slot from D_800BF118 to be freed at the next pool sweep.
 * The pending word D_80098A4C is masked by the in-use word D_800989CC, and the slot's first byte is cleared. */
void func_80031A4C(u8 *rec) {
    extern u32 D_80098A4C, D_800989CC;
    u32 pending_bits;

    pending_bits = D_80098A4C | ((1U << 31) >> ((u32)(rec - D_800BF118) / 80));
    D_80098A4C = pending_bits;
    D_80098A4C = pending_bits & D_800989CC;
    *rec = 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/Pool_flush_pending_frees.c (pc_functest: the pending-bit words cleared and the in-use words and-not'ed pair by pair, every other byte kept). */
/* Matching stopped at 94 differing lines: every access of the target is a full address pair, nothing shared (docs/hard.md). */
/* D_800988C8 and D_80098838 are the first words of two bit-set arrays (declared above). */
extern u32 D_80098A60, D_8009880C, D_80098B64, D_80098808, D_800988CC, D_80098818, D_80098A4C; /* pending bits */
extern u32 D_800989F0, D_800987E8, D_80098B20, D_800987CC, D_8009883C, D_800987EC, D_800989CC;  /* the words they are cleared from */

/* Flushes the deferred frees during stage frame housekeeping by taking and clearing all eight pending words, then clearing the corresponding in-use bits. */
void Pool_flush_pending_frees(void) {
    u32 pending_16x10c = D_80098A60, pending_3c0 = D_8009880C, pending_5a4 = D_80098B64, pending_32x10c = D_80098808;
    u32 pending_48_bank0 = D_800988C8[0], pending_48_bank1 = D_800988CC, pending_24 = D_80098818, pending_50 = D_80098A4C;

    D_80098A60 = 0;
    D_8009880C = 0;
    D_80098B64 = 0;
    D_80098808 = 0;
    D_800988C8[0] = 0;
    D_800988CC = 0;
    D_80098818 = 0;
    D_80098A4C = 0;
    D_800989F0 &= ~pending_16x10c;
    D_800987E8 &= ~pending_3c0;
    D_80098B20 &= ~pending_5a4;
    D_800987CC &= ~pending_32x10c;
    D_80098838[0] &= ~pending_48_bank0;
    D_8009883C &= ~pending_48_bank1;
    D_800987EC &= ~pending_24;
    D_800989CC &= ~pending_50;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", Pool_flush_pending_frees);
#endif

/* Return a signed yaw step from current_angle toward the target bearing.
 * Use the full residual when it is below twice the halfword step size.
 * At exactly half a turn, use the reverse residual test and a positive sign. */
s32 func_80031BEC(SVECTOR *from, SVECTOR *to, s16 current_angle, s32 step_size) {
    s16 step = step_size;
    u32 delta = (func_80031198(from, to) - current_angle) & 0xFFF;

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
 * As in func_80031BEC, a residual below twice the step can replace it.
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

#ifdef NON_MATCHING
/* FUNCTIONAL: the best measured form scored 25 with the result in a3 instead of v1.
 * Returns the signed step from current to target on a 0x1000-unit turn, clamped to limit.
 * Reuses the angle arguments to compute the wrapped delta. The s32 result is sign-extended
 * from a halfword, which callers can store directly. */
s32 func_80031D5C(s32 target, s32 current, s32 limit) {
    s32 step = limit;

    target -= current;
    current = target;
    if ((s16)target < 0) {
        current = target + 0x1000;
    }
    target = (s16)current;
    if (target < 0x800) {
        if (target < (s16)limit) {
            step = current;
        }
    } else {
        s32 signed_limit = (s16)limit;

        step = current - 0x1000;
        if (0x1000 - target >= signed_limit) {
            step = -limit;
        }
    }
    return (s16)step;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031D5C);
#endif

/* Tests the bearing from the first VECTOR to the second against two angular windows, with the second centered half a turn back.
 * The unsigned differences wrap modulo 0x1000. Stage shot and contact tests call this helper. */
s32 func_80031DCC(VECTOR *from, s32 first_center, s32 first_half_width, VECTOR *to, s32 second_center, s32 second_half_width) {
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

/* The SVECTOR form of func_80031DCC. The first window uses the supplied center, and the second center rotates back by half a turn.
 * Each unsigned difference wraps modulo 0x1000. */
s32 func_80031EF0(SVECTOR *from, s32 first_center, s32 first_half_width, SVECTOR *to, s32 second_center, s32 second_half_width) {
    u32 bearing = func_80031198(from, to);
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

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (func_80031F84); not matched: 12 differing lines, all one register swap (the asm keeps angle in s2 and flag in s1, cc1
 * the reverse). The call written in each arm (duplicated if/else arms, 2026-11-02 ruling) puts the prologue in the asm's order. With `u16 flag` it matches (plain build, 2026-11-03), but
 * the shared prototype is `s32 flag` in 20 declarations: open question in docs/hard-m7-retry10d.md. */
/* Returns a bearing rotated by its sector and encodes the sector in bits 16–17. The reference angle centers the sectors.
 * A zero low halfword in quadrants selects two sectors. Other values select four. The low bit of to->pad selects the supplied position pair,
 * with the fallback bearing taken from to to D_80097CF4. Stage 5 actor turn code calls both modes. Proposed name: Bearing_turn_quadrant. */
extern u8 D_80097CF4[]; /* not $gp in the asm: size over 32 or unsized */

s32 func_80031F84(SVECTOR *from, SVECTOR *to, s16 angle, s32 quadrants) {
    s32 result = 0;
    s32 target_bearing;

    if (to->pad & 1) {
        target_bearing = func_80031198(from, to);
    } else {
        target_bearing = func_80031198(to, (SVECTOR *)D_80097CF4);
    }
    if ((quadrants & 0xFFFF) == 0) {
        s32 bearing = (s16)target_bearing;

        if (((bearing - angle + 0x400) & 0xFFF) < 0x800) {
            result = (bearing + 0x800) & 0xFFF;
        } else {
            result = (target_bearing & 0xFFF) | 0x10000;
        }
    } else {
        s32 bearing = (s16)target_bearing;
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
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031F84);
#endif
