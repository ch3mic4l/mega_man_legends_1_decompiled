#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

extern s32 Nearobj_slot_mask; /* -G0 file: reached by lui/lw per access, not $gp-relative */

/* MATCHING (farm permuter form); its pc_functest test src/pc/functest/Nearobj_slot_take.c stays as the equivalence test. codegen: the mask word is read again per slot, through an
 * s32 local, and the result is an s32 (an s8 result adds a sign extension at the return).
 *
 * Takes one slot of the near-object table for the record `effect` (Player_start_hit_effect passes the effect record it just made): finds the first clear bit among the top 24 of Nearobj_slot_mask (bit 31 is
 * slot 0), sets it there, sets the same bit in the word at row address + 4 (`row_addr`, a KUSEG address with its top bits masked: the row of D_800A2F50, whose word +4 is a mask of the slots
 * its objects use), stores the record's PS1 address in Nearobj_slot_records[slot] and returns the slot. When the top 24 bits are all set it returns -1 without a store. The row word is read
 * before the mask store and written after it, the table entry last (a row over the entry loses its mask bit to the record address).
 * Counterpart of Nearobj_mask_clear, which releases a slot. */
s32 Nearobj_slot_take(u8 *effect, s32 row_addr) {
    s32 signed_mask;
    u32 bit;
    s32 slot_index = 0;
    u32 in_use;

    if (Nearobj_slot_mask >= (u32) -0x100) {
        return -1;
    }
    for (bit = 1u << 31; slot_index < 0x18; slot_index++, bit >>= 1) {
        signed_mask = Nearobj_slot_mask; /* codegen: the mask is read again per slot, through an s32 local */
        in_use = signed_mask;
        if (!(in_use & bit)) {
            u32 row_mask = *PS1_KUSEG_P(u32, row_addr + 4);

            in_use |= bit;
            Nearobj_slot_mask = in_use;
            *PS1_KUSEG_P(u32, row_addr + 4) = row_mask | bit;
            Nearobj_slot_records[slot_index] = PS1_A(effect);
            return slot_index;
        }
    }
    return -1;
}

/* Takes one slot out of the near-object mask: clears bit (31 - id) of Nearobj_slot_mask (the 24 top bits select near objects, Nearobj_append_single reads the mask), id the signed byte the caller
 * passes (the object's id, the byte +0xD of a stage record); the shift uses the low 5 bits (the PS1 instruction; PS1_SHIFT_COUNT masks the count on the host only, a count of 32 or
 * more or a negative one being undefined in C, and the test covers all 256 byte values). MATCHING at -G0 (lui/lw and lui/sw per access; at -G32 the scalar
 * would be $gp-relative); its pc_functest test stays as the equivalence test. */
void Nearobj_mask_clear(s8 id) {
    Nearobj_slot_mask &= ~((1u << 31) >> PS1_SHIFT_COUNT(id));
}

/* Loads the GTE rotation matrix and control registers 0-7 from the eight scratchpad words at 0x08..0x24, then for each of the
 * 24 objects whose bit (31 - n of Nearobj_slot_mask, low byte ignored) is set transforms the vertex at object+0xBC with RTPS and clears the
 * two words at +0xBC and +0xC0. The original also leaves SZ3 / 4 and SXY2 in two stack slots no one reads (z, sxy); the object's
 * address is read from Nearobj_slot_records again after each store, as the asm does. */
/* FAKEMATCH(frame-pad): the unused pad word sxy[1] gives the empty frame word between SXY2 (sp+0) and the depth (sp+8); no same-file sibling frame covers it (unused pad locals, refused 2026-11-03 / 11-07) */
void Nearobj_project_and_clear_vertices(void) {
    s32 sxy[2]; /* sxy[1] is never used: the frame pad the marker names */
    s32 z;
    u32 bits;
    s32 i;

    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
    gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
    bits = Nearobj_slot_mask & ~0xFF;
    if (bits == 0) {
        return;
    }
    for (i = 0; i < 0x18; bits <<= 1, i++) {
        if (bits > 0x7FFFFFFF) {
            gte_ldv0(PS1_P(u8, Nearobj_slot_records[i]) + 0xBC);
            gte_ld_wait();
            gte_rtps();
            *(s32 *)(PS1_P(u8, Nearobj_slot_records[i]) + 0xBC) = 0; /* PS1-layout */
            *(s32 *)(PS1_P(u8, Nearobj_slot_records[i]) + 0xC0) = 0; /* PS1-layout */
            gte_mfc2_sz3q(&z);
            gte_swc2(14, &sxy, 0);
        }
    }
}

extern u16 D_800B5206[], D_800B52C6[]; /* the player records' angle halfwords, 0x5F4 apart (PS1-layout) */

/* Build the view transform for a player slot. The X rotation uses the
 * negated pitch argument. The Y rotation adds the slot's halfwords at
 * +0x56 and +0x116 and a half turn. Transpose the resulting rotation
 * and use it to transform (-x, 0x96 - y, -z) for translation. No caller
 * is known in main or the overlays (the address is never referenced). */
MATRIX *Player_build_view_matrix(MATRIX *out, s32 player_slot, s32 pitch) {
    SVECTOR angles;
    VECTOR eye_offset;
    MATRIX rotation;
    MATRIX view;
    s32 player_offset = player_slot * 0x5F4;

    angles.vx = -pitch & 0xFFF;
    angles.vy = (*(u16 *)((u8 *)D_800B5206 + player_offset) + *(u16 *)((u8 *)D_800B52C6 + player_offset) + 0x800) & 0xFFF; /* PS1-layout */
    angles.vz = 0;
    RotMatrixYXZ(&angles, &rotation);
    TransposeMatrix(&rotation, &view);
    eye_offset.vx = -*(s16 *)((u8 *)Player_work_pos + player_offset);
    eye_offset.vy = 0x96 - *(s16 *)((u8 *)D_800B51C6 + player_offset);
    eye_offset.vz = -*(s16 *)((u8 *)D_800B51C8 + player_offset);
    ApplyMatrixLV(&view, &eye_offset, (VECTOR *)&view.t[0]);
    *out = view;
    return out;
}

/* Starts a hit effect for one side of the player record passed by Nearobj_collide_pairs. A nonnegative row index selects a near-object slot from D_800A2F50.
 * The side selects the hit slot and position. The hit slot selects the effect type and the counter to decrement, except for the sentinel value 0x7FFF and slots 4, 7, 0xC and 0xD.
 * Stores the side, owner byte, position in halfwords and 16.16 words, and the player halfword at +0x56 (PS1-layout).
 * The counter step is written in each arm, as the original has it: both arms stay whole in its code, and its frame holds the 16 unused bytes that two halfword
 * decrements in memory leave with this compiler (8 each). One shared copy after the arms gives 432 B against 452 and 15 differing lines.
 * NEEDED: the row offset is a local of each arm's own block. Written inside the two dereferences, the address is built with the product first
 * (2 differing lines); as one local of the function set in both arms, 11 lines differ and the size is 436 B (m7-fablepass8).
 * Test `src/pc/functest/Player_start_hit_effect.c`. */
extern u32 D_800A2F50[]; /* 12-byte rows: the first word's low 23 bits are an address argument of Nearobj_slot_take */
extern u8 Weapon_hit_effect_types[]; /* the 12-byte rows of Weapon_attack_start_frames, byte +7 */

void Player_start_hit_effect(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side) {
    u8 *fx = Pool_take_child_effect_slot();
    s32 hit_slot;
    s8 nearobj_slot; /* NEEDED: the byte it is stored as; as s32, 8 lines differ and the size is 448 B against 452 (formlint) */

    if (fx != NULL) {
        fx[3] = 0;
        if (index >= 0) {
            nearobj_slot = Nearobj_slot_take(fx, D_800A2F50[index * 3] & 0x7FFFFF);
            fx[0xD] = nearobj_slot; /* PS1-layout: signed near-object slot byte */
            if (nearobj_slot >= 0) {
                fx[3] = 0x80;
            }
        }
        fx[0] = 1;
        if (side != 0) {
            hit_slot = *(s8 *)(rec + 0x170); /* PS1-layout: side 1 hit slot */
            fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
            {
                s32 row = hit_slot * 8; /* the slot's 8-byte row from +0x4F4, its hit counter the halfword at +6; NEEDED as a local of this block (above) */

                if (*(s16 *)(rec + row + 0x4FA) != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) { /* PS1-layout */
                    (*(s16 *)(rec + row + 0x4FA))--; /* PS1-layout */
                }
            }
        } else {
            hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
            fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
            {
                s32 row = hit_slot * 8; /* the slot's 8-byte row from +0x4F4, its hit counter the halfword at +6; NEEDED as a local of this block (above) */

                if (*(s16 *)(rec + row + 0x4FA) != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) { /* PS1-layout */
                    (*(s16 *)(rec + row + 0x4FA))--; /* PS1-layout */
                }
            }
        }
        *(s16 *)(fx + 0x1A) = side;
        fx[0xC] = rec[1];
        *(s32 *)(fx + 0x1C) = (s32)((u32)*(s16 *)(fx + 0x14) << 16);
        *(s32 *)(fx + 0x20) = (s32)((u32)*(s16 *)(fx + 0x16) << 16);
        *(s32 *)(fx + 0x24) = (s32)((u32)*(s16 *)(fx + 0x18) << 16);
        *(u16 *)(fx + 0x64) = *(u16 *)(rec + 0x56);
    }
}

/* Empty function: does nothing. */
void func_800358E8(void) {
}
