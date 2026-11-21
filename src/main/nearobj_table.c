#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "nearobj.h"

extern s32 D_800988E0, D_80098798; /* -G0 file: reached by lui/lw per access, not $gp-relative */

/* Appends a record to the near-object table D_800A2F48 (the count D_800988E0, at most 0x40; returns 0 and changes nothing at 0x40): the 8 bytes at
 * `src` (loaded as two words before any store), the flags halfword (radius >> 2) | common_flags | shape_flags, and the link word
 * (link_high_byte << 24) | (the PS1 address owner & 0x7FFFFF) | link_flags. It stores entry_value in D_800A32E0[entry_index].
 * The word at owner + 4 is read after those stores and ANDed with D_80098798. After incrementing the count, the function clears the
 * low byte if mask 0x80 is set and stores the word with owner_bits ORed in. For each of the top 24 mask bits set, the 8 bytes at
 * `src` are reread and stored at D_800BE478[word_or_slot] + 0xBC. Returns 1. MATCHING at -G0 (docs/hard-ptrorder.md); its pc_functest test stays as the equivalence test. */
s32 func_800341BC(u8 *src, s32 radius, s32 common_flags, s32 shape_flags, s32 link_high_byte, u8 *owner, s32 entry_value, s32 link_flags, s32 owner_bits) {
    u32 entry_index = D_800988E0;
    NearRec *entry;
    u32 slot_bits;
    u32 word_or_slot;
    u32 owner_word;

    if (entry_index >= 0x40) {
        return 0;
    }
    entry = &D_800A2F48[entry_index];
    *(NearSrc8 *)entry = *(NearSrc8 *)src;
    PS1_ORDER();
    entry->flags = ((u32)radius >> 2) | common_flags | shape_flags;
    entry->link = ((u32)link_high_byte << 24) | (PS1_A(owner) & 0x7FFFFF) | link_flags;
    D_800A32E0[entry_index] = entry_value;
    PS1_ORDER();
    word_or_slot = *(u32 *)(owner + 4); /* PS1-layout: owner slot word at +4 */
    owner_word = word_or_slot;
    slot_bits = owner_word & D_80098798;
    PS1_ORDER();
    D_800988E0 = D_800988E0 + 1;
    PS1_ORDER();
    if (slot_bits & 0x80) {
        slot_bits &= ~0xFFu;
    }
    *(u32 *)(owner + 4) = slot_bits | owner_bits; /* PS1-layout: owner slot word at +4 */
    PS1_ORDER();
    if (slot_bits == 0) {
        return 1;
    }
    for (word_or_slot = 0; word_or_slot < 0x18; slot_bits <<= 1, word_or_slot++) {
        if (slot_bits > 0x7FFFFFFF) {
            *(NearSrc8 *)(PS1_P(u8, D_800BE478[word_or_slot]) + 0xBC) = *(NearSrc8 *)src;
            PS1_ORDER();
        }
    }
    return 1;
}

/* The two-record variant of func_800341BC: appends two records to the near-object table D_800A2F48 (the count D_800988E0; returns 0 and changes nothing
 * from 0x3F on): the 8 bytes at `first_src` and then at `second_src`, flags (each radius >> 2) | common_flags | shape_flags, the common link
 * (link_high_byte << 24) | (the PS1 address owner & 0x7FFFFF) | link_flags, and entry_value in D_800A32E0[entry_index] and [entry_index + 1].
 * The word at owner + 4 is read after those stores, ANDed with D_80098798 and stored with owner_bits ORed in after incrementing the count by 2.
 * For each of the top 24 mask bits set, the three source halfwords are reread and averaged (arithmetic shift by 1). The 8 bytes at midpoint[0..3]
 * are stored at D_800BE478[word_or_slot] + 0xBC. The fourth halfword midpoint[3] is never written (PS1_RESIDUE zeroes it on the host only).
 * MATCHING at -G0 (docs/hard-ptrorder.md); its pc_functest test stays as the equivalence test. */
s32 func_8003430C(u8 *first_src, s32 first_radius, u8 *second_src, s32 second_radius, s32 common_flags, s32 shape_flags, s32 link_high_byte, u8 *owner, s32 entry_value, s32 link_flags, s32 owner_bits) {
    u32 entry_index = D_800988E0;
    NearRec *entry;
    u32 slot_bits;
    u32 word_or_slot;
    u32 link;
    u32 owner_word;
    s16 midpoint[4];

    if (entry_index >= 0x3F) {
        return 0;
    }
    entry = &D_800A2F48[entry_index];
    *(NearSrc8 *)entry = *(NearSrc8 *)first_src;
    PS1_ORDER();
    link = ((u32)link_high_byte << 24) | (PS1_A(owner) & 0x7FFFFF) | link_flags;
    entry->flags = ((u32)first_radius >> 2) | common_flags | shape_flags;
    entry->link = link;
    D_800A32E0[entry_index] = entry_value;
    PS1_ORDER();
    entry_index++;
    entry = &D_800A2F48[entry_index];
    *(NearSrc8 *)entry = *(NearSrc8 *)second_src;
    PS1_ORDER();
    entry->flags = ((u32)second_radius >> 2) | common_flags | shape_flags;
    entry->link = link;
    D_800A32E0[entry_index] = entry_value;
    PS1_ORDER();
    word_or_slot = *(u32 *)(owner + 4); /* PS1-layout: owner slot word at +4 */
    owner_word = word_or_slot;
    slot_bits = owner_word & D_80098798;
    PS1_ORDER();
    D_800988E0 = D_800988E0 + 2;
    PS1_ORDER();
    *(u32 *)(owner + 4) = slot_bits | owner_bits; /* PS1-layout: owner slot word at +4 */
    PS1_ORDER();
    if (slot_bits == 0) {
        return 1;
    }
    PS1_RESIDUE(midpoint[3]);
    for (word_or_slot = 0; word_or_slot < 0x18; slot_bits <<= 1, word_or_slot++) {
        if (slot_bits > 0x7FFFFFFF) {
            midpoint[0] = (((s16 *)first_src)[0] + ((s16 *)second_src)[0]) >> 1;
            midpoint[1] = (((s16 *)first_src)[1] + ((s16 *)second_src)[1]) >> 1;
            midpoint[2] = (((s16 *)first_src)[2] + ((s16 *)second_src)[2]) >> 1;
            *(NearSrc8 *)(PS1_P(u8, D_800BE478[word_or_slot]) + 0xBC) = *(NearSrc8 *)midpoint;
            PS1_ORDER();
        }
    }
    return 1;
}
