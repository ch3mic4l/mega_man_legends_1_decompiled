#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "nearobj.h"

extern s32 Nearobj_count, Nearobj_slot_mask; /* -G0 file: reached by lui/lw per access, not $gp-relative */

/* Append one position, flags and an owner link to the near-object table.
 * At capacity (64 entries), return 0 before writing. Update the owner's
 * masked slot word, clearing its low byte when bit 0x80 is set. Reread the
 * eight source bytes for each active owner slot selected by the top 24 bits. */
s32 Nearobj_append_single(u8 *src, s32 radius, s32 common_flags, s32 shape_flags, s32 link_high_byte, u8 *owner, s32 entry_value, s32 link_flags, s32 owner_bits) {
    u32 entry_index = Nearobj_count;
    NearRec *entry;
    u32 slot_bits;
    u32 owner_word_or_slot;
    u32 owner_word;

    if (entry_index >= 0x40) {
        return 0;
    }
    entry = &Nearobj_table[entry_index];
    *(NearSrc8 *)entry = *(NearSrc8 *)src;
    PS1_ORDER();
    entry->flags = ((u32)radius >> 2) | common_flags | shape_flags;
    entry->link = ((u32)link_high_byte << 24) | (PS1_A(owner) & 0x7FFFFF) | link_flags;
    Nearobj_entry_value[entry_index] = entry_value;
    PS1_ORDER();
    owner_word_or_slot = *(u32 *)(owner + 4); /* PS1-layout: owner slot word at +4 */
    owner_word = owner_word_or_slot;
    slot_bits = owner_word & Nearobj_slot_mask;
    PS1_ORDER();
    Nearobj_count = Nearobj_count + 1;
    PS1_ORDER();
    if (slot_bits & 0x80) {
        slot_bits &= ~0xFFu;
    }
    *(u32 *)(owner + 4) = slot_bits | owner_bits; /* PS1-layout: owner slot word at +4 */
    PS1_ORDER();
    if (slot_bits == 0) {
        return 1;
    }
    for (owner_word_or_slot = 0; owner_word_or_slot < 0x18; slot_bits <<= 1, owner_word_or_slot++) {
        if (slot_bits > 0x7FFFFFFF) {
            *(NearSrc8 *)(PS1_P(u8, Nearobj_slot_records[owner_word_or_slot]) + 0xBC) = *(NearSrc8 *)src;
            PS1_ORDER();
        }
    }
    return 1;
}

/* Reserve two near-object entries and append the endpoints with one owner link.
 * Return 0 before writing if fewer than two entries are free. For each active
 * owner slot, reread both positions and copy their midpoint. The copy carries
 * the fourth halfword of PS1 stack residue along with the three coordinates. */
s32 Nearobj_append_pair(u8 *first_src, s32 first_radius, u8 *second_src, s32 second_radius, s32 common_flags, s32 shape_flags, s32 link_high_byte, u8 *owner, s32 entry_value, s32 link_flags, s32 owner_bits) {
    u32 entry_index = Nearobj_count;
    NearRec *entry;
    u32 slot_bits;
    u32 owner_word_or_slot;
    u32 link;
    u32 owner_word;
    s16 midpoint[4];

    if (entry_index >= 0x3F) {
        return 0;
    }
    entry = &Nearobj_table[entry_index];
    *(NearSrc8 *)entry = *(NearSrc8 *)first_src;
    PS1_ORDER();
    link = ((u32)link_high_byte << 24) | (PS1_A(owner) & 0x7FFFFF) | link_flags;
    entry->flags = ((u32)first_radius >> 2) | common_flags | shape_flags;
    entry->link = link;
    Nearobj_entry_value[entry_index] = entry_value;
    PS1_ORDER();
    entry_index++;
    entry = &Nearobj_table[entry_index];
    *(NearSrc8 *)entry = *(NearSrc8 *)second_src;
    PS1_ORDER();
    entry->flags = ((u32)second_radius >> 2) | common_flags | shape_flags;
    entry->link = link;
    Nearobj_entry_value[entry_index] = entry_value;
    PS1_ORDER();
    owner_word_or_slot = *(u32 *)(owner + 4); /* PS1-layout: owner slot word at +4 */
    owner_word = owner_word_or_slot;
    slot_bits = owner_word & Nearobj_slot_mask;
    PS1_ORDER();
    Nearobj_count = Nearobj_count + 2;
    PS1_ORDER();
    *(u32 *)(owner + 4) = slot_bits | owner_bits; /* PS1-layout: owner slot word at +4 */
    PS1_ORDER();
    if (slot_bits == 0) {
        return 1;
    }
    PS1_RESIDUE(midpoint[3]);
    for (owner_word_or_slot = 0; owner_word_or_slot < 0x18; slot_bits <<= 1, owner_word_or_slot++) {
        if (slot_bits > 0x7FFFFFFF) {
            midpoint[0] = (((s16 *)first_src)[0] + ((s16 *)second_src)[0]) >> 1;
            midpoint[1] = (((s16 *)first_src)[1] + ((s16 *)second_src)[1]) >> 1;
            midpoint[2] = (((s16 *)first_src)[2] + ((s16 *)second_src)[2]) >> 1;
            *(NearSrc8 *)(PS1_P(u8, Nearobj_slot_records[owner_word_or_slot]) + 0xBC) = *(NearSrc8 *)midpoint;
            PS1_ORDER();
        }
    }
    return 1;
}
