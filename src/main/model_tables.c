#include "common.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libc.h"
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
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"
#include "jointdraw.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

void Actor_texture_apply_uv_offset(u8 *block, u32 offset);

/* Selects an atlas cell for each of the actor's two texture blocks.
 * Actor_frame_update supplies the pair of cell indices. Each step to the right
 * adds 0x2A to U and each step down adds 0x33 to V in the six-column grid. */
void Actor_texture_select_cells(s32 unused_actor_addr, u32 cell_a, u32 cell_b) {
    u32 row, column;

    row = cell_a / 6;
    column = cell_a % 6;
    row *= 0x33;
    column *= 0x2A;
    Actor_texture_apply_uv_offset(MEMMAP_PTR(SHIFT_BLOCK_A), row << 8 | column);
    row = cell_b / 6;
    column = cell_b % 6;
    row *= 0x33;
    column *= 0x2A;
    Actor_texture_apply_uv_offset(MEMMAP_PTR(SHIFT_BLOCK_B), row << 8 | column);
}

/* Applies a packed U/V offset to the texture words in two packet lists.
 * Each entry holds a pair of flat-textured triangles or quads. The two counts
 * and list addresses come from the block. Reads base coordinates from the
 * original copies stored behind the lists. */
void Actor_texture_apply_uv_offset(u8 *block, u32 uv_offset) {
    u32 header_or_packet = ((u32 *)block)[0]; /* PS1-layout */
    u32 triangles_addr = ((u32 *)block)[1];
    u32 triangle_pairs = header_or_packet & 0xFF;
    u32 quad_pairs = (header_or_packet >> 8) & 0xFF;
    u32 base_triangles_addr = triangles_addr + triangle_pairs * 0x44 + quad_pairs * 0x54; /* the pristine copies behind each array */
    u32 quads_addr, base_quads_addr;
    u32 pair;

    /* NEEDED: the inner loops count in header_or_packet, dead once triangle_pairs and quad_pairs are taken from it (a separate counter: the header word in v0 instead of a2,
     * 3 differing lines). The word index is written out at each access, and each array is translated where it is used (PS1_P), so nothing is
     * dereferenced for a count of 0. */
    for (pair = 0; pair < triangle_pairs; pair++) {
        for (header_or_packet = 0; header_or_packet < 2; header_or_packet++) {
            PS1_P(u32, triangles_addr)[pair * 0x11 + header_or_packet * 8 + 3] = PS1_P(u32, base_triangles_addr)[pair * 0x11 + header_or_packet * 8 + 3] + uv_offset;
            PS1_P(u32, triangles_addr)[pair * 0x11 + header_or_packet * 8 + 5] = PS1_P(u32, base_triangles_addr)[pair * 0x11 + header_or_packet * 8 + 5] + uv_offset;
            PS1_P(u32, triangles_addr)[pair * 0x11 + header_or_packet * 8 + 7] = PS1_P(u32, base_triangles_addr)[pair * 0x11 + header_or_packet * 8 + 7] + uv_offset;
        }
    }
    quads_addr = ((u32 *)block)[2]; /* PS1-layout: read AFTER loop A, as the asm does (loop A's stores may land on this word) */
    base_quads_addr = quads_addr + triangle_pairs * 0x44 + quad_pairs * 0x54;
    for (pair = 0; pair < quad_pairs; pair++) {
        for (header_or_packet = 0; header_or_packet < 2; header_or_packet++) {
            PS1_P(u32, quads_addr)[pair * 0x15 + header_or_packet * 0xA + 3] = PS1_P(u32, base_quads_addr)[pair * 0x15 + header_or_packet * 0xA + 3] + uv_offset;
            PS1_P(u32, quads_addr)[pair * 0x15 + header_or_packet * 0xA + 5] = PS1_P(u32, base_quads_addr)[pair * 0x15 + header_or_packet * 0xA + 5] + uv_offset;
            PS1_P(u32, quads_addr)[pair * 0x15 + header_or_packet * 0xA + 7] = PS1_P(u32, base_quads_addr)[pair * 0x15 + header_or_packet * 0xA + 7] + uv_offset;
            PS1_P(u32, quads_addr)[pair * 0x15 + header_or_packet * 0xA + 9] = PS1_P(u32, base_quads_addr)[pair * 0x15 + header_or_packet * 0xA + 9] + uv_offset;
        }
    }
}

/* Finds a 12-byte entry of a model's packed table. `model` is the model's address as a word (C1), `index` packs four byte indices: the top byte picks
 * a word of the model at +0x70, which holds the address of a block of 0x14-byte rows; byte 1 picks the row and byte 2 a word in it (+0x18),
 * the address that word holds is the base of the entries, byte 0 picks the entry. Returns the entry's address.
 * codegen (MATCHING since m7-swfix16; was FUNCTIONAL at 2 differing lines, the `& 0x3FC` of the third index placed right after its shift where
 * the original has it after the row multiply): the sibling Model_table_entry_set's form, a first, unmasked read at the row word's address whose value is
 * not used, ahead of the masked one, gives the asm's order. On the PS1 the compiler drops that load; on the PC it is a translation of an address
 * at most 0x3FFFF bytes past the row (the unmasked shift), which the game's tables keep inside the RAM, read as a byte: bits 14 and 15 of the
 * index stay in the unmasked shift, so a word load there can be misaligned (make pc-san-test: a runtime error in this function's test).
 * `.venv/bin/python tools/diff.py Model_table_entry`: MATCH with the byte read and with a word read; without the first read, 2 differing lines. */
u8 *Model_table_entry(u32 model, u32 index) {
    u32 block = *PS1_P(u32, model + (index >> 24) * 4 + 0x70); /* PS1-layout: the word table at +0x70 */
    u32 entries = *PS1_P(u8, block + ((index >> 8) & 0xFF) * 0x14 + (index >> 14) + 0x18); /* PS1-layout; unused, see the codegen note */

    entries = *PS1_P(u32, block + ((index >> 8) & 0xFF) * 0x14 + ((index >> 14) & 0x3FC) + 0x18); /* PS1-layout: row, then the word at +0x18 */
    return PS1_P(u8, entries + (index & 0xFF) * 0xC);
}

/* Writes an 8-byte value into a 12-byte entry of a model's packed table: the entry is found as in Model_table_entry (`model` is the model's address
 * as a word, `index` packs four byte indices: the top byte picks a word of the model's table at +0x70, byte 1 a 0x14-byte row of that block, byte 2 a word of
 * the row at +0x18, whose value is the base of the entries; byte 0 picks the entry), and the first two words of `value` (a native buffer) are stored at its start.
 * codegen: the original is matched only with a first, unmasked read of the row word (`entries`, the shift of `index` without the 0x3FC mask; the value is not used)
 * ahead of the masked one: it gives the asm's order of the shifts and masks (found with the permuter). On the PS1 the compiler drops that load; on the PC it is
 * a translation of an address at most 0x3FFFF bytes past the row (the unmasked shift), which the game's tables keep inside the RAM, read as a byte (since
 * m7-swfix17, as in Model_table_entry): bits 14 and 15 of the index stay in the unmasked shift, so a word load there can be misaligned.
 * `.venv/bin/python tools/diff.py Model_table_entry_set`: MATCH with the byte read and with a word read. */
void Model_table_entry_set(u32 model, u32 index, u8 *value) {
    u32 block = *PS1_P(u32, model + (index >> 24) * 4 + 0x70); /* PS1-layout: the word table at +0x70 */
    u32 *slot;
    u32 entries = *PS1_P(u8, block + ((index >> 8) & 0xFF) * 0x14 + (index >> 14) + 0x18); /* PS1-layout; unused, see the codegen note */
    slot = PS1_P(u32, *PS1_P(u32, block + ((index >> 8) & 0xFF) * 0x14 + ((index >> 14) & 0x3FC) + 0x18) + (index & 0xFF) * 0xC); /* PS1-layout: row, then the word at +0x18 */
    slot[0] = ((u32 *)value)[0]; /* PS1-layout: two words of the caller's 8-byte buffer */
    slot[1] = ((u32 *)value)[1];
}

/* Finds an 8-byte entry in the model's secondary table.
 * The top byte selects a block through the model's +0x70 table.
 * Byte 1 selects the 0x14-byte row, whose +0x24 word points to the entries.
 * Byte 0 selects the entry within that array. */
u8 *Model_secondary_table_entry(u32 model_addr, u32 index) {
    u32 block = *PS1_P(u32, model_addr + (index >> 24) * 4 + 0x70); /* PS1-layout: the word table at +0x70 */
    u32 entries = *PS1_P(u32, block + ((index >> 8) & 0xFF) * 0x14 + 0x24); /* PS1-layout: row, then the word at +0x24 */

    return PS1_P(u8, entries + (index & 0xFF) * 8);
}

/* Empty function: does nothing. */
void func_8002D318(void) {
}

/* The low and high halves of keys select the target and source model rows.
 * Take both list lengths from the target row. For each 12-byte entry,
 * add delta to the first two source words and write the target words. */
void Model_rows_copy_with_delta(u32 model_addr, u32 keys, s32 delta) {
    u32 *rows = PS1_P(u32, *(u32 *)(PS1_P(u8, model_addr) + 0x70)); /* PS1-layout */
    u32 target_row = keys & 0xFFFF; /* the target record: the low half alone (unmasked, the source index in the high half would add in) */
    u32 source_row = keys >> 16;
    u32 word_index = rows[target_row * 5 + 5]; /* the count word; its variable then counts the loops (dead-variable reuse, 10-23) */
    u32 words_a = (word_index & 0xFF) * 3;
    u32 words_b = ((word_index >> 8) & 0xFF) * 3;
    u32 target_a = rows[target_row * 5 + 6]; /* Keep the addresses as words (C1). Translate them only when a list is read. */
    u32 source_a = rows[source_row * 5 + 6];
    u32 target_b = rows[target_row * 5 + 7];
    u32 source_b = rows[source_row * 5 + 7];

    for (word_index = 0; word_index < words_a; word_index += 3) {
        PS1_P(s32, target_a)[word_index] = PS1_P(s32, source_a)[word_index] + delta;
        PS1_P(s32, target_a)[word_index + 1] = PS1_P(s32, source_a)[word_index + 1] + delta;
    }
    for (word_index = 0; word_index < words_b; word_index += 3) {
        PS1_P(s32, target_b)[word_index] = PS1_P(s32, source_b)[word_index] + delta;
        PS1_P(s32, target_b)[word_index + 1] = PS1_P(s32, source_b)[word_index + 1] + delta;
    }
}

/* Split value into a quotient and remainder using divisor, then scale
 * each independently. The stage scripts use the alternating quotient
 * and remainder bytes as a delta for Model_rows_copy_with_delta. */
s32 Math_pack_divmod_scaled(u32 value, s32 remainder_scale, s32 quotient_scale, u32 divisor) {
    u32 quotient = value / divisor;
    u32 scaled_quotient = quotient * quotient_scale;
    u32 scaled_remainder = (value - quotient * divisor) * remainder_scale;

    return (scaled_quotient << 24) | (scaled_remainder << 16) | (scaled_quotient << 8) | scaled_remainder;
}

extern u32 Effect_sprite_queue[]; /* the queued effect records (addresses; 256 entries) */

/* Takes the next 0x28-byte primitive (the cursor at scratchpad 0x70, a PS1 address) for an effect record, queues its address in Effect_sprite_queue for Effect_draw_queued_sprites and returns
 * it; 0 when the queue (count Effect_sprite_queue_count) already holds 0x100. The queue is drawn and emptied by Effect_draw_queued_sprites. */
u32 *Effect_take_sprite_primitive(void) {
    s32 count = Effect_sprite_queue_count;
    u32 *cursor;
    u32 prim;

    if ((u32)count >= 0x100) {
        return PS1_P_LOW(u32, 0); /* the caller never tests it: on the PS1 it then writes low RAM */
    }
    cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
    prim = *cursor;
    Effect_sprite_queue_count = count + 1;
    Effect_sprite_queue[count] = prim;
    *cursor = prim + 0x28;
    PC_HOOK(key_prim, count, PS1_P(u32, prim));
    return PS1_P(u32, prim);
}

/* Takes a 0x20-byte slot for a shaded line from the scratchpad cursor at 0x70.
 * Appends its address to Effect_sprite_queue and advances the cursor and queue count.
 * When the queue holds 256 entries, returns the mapped PS1 address zero.
 * The trail and spark callers write through the result in either case. */
u32 *Effect_take_line_primitive(void) {
    s32 count = Effect_sprite_queue_count;
    u32 *cursor;
    u32 primitive_address;

    if ((u32)count >= 0x100) {
        return PS1_P_LOW(u32, 0);
    }
    cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
    primitive_address = *cursor;
    Effect_sprite_queue_count = count + 1;
    Effect_sprite_queue[count] = primitive_address;
    *cursor = primitive_address + 0x20;
    PC_HOOK(key_prim, count, PS1_P(u32, primitive_address));
    return PS1_P(u32, primitive_address);
}

extern u8 Fog_depth_factors[]; /* a 32-entry byte table: the fog factor by depth */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws the effect records queued in Effect_sprite_queue (count in Effect_sprite_queue_count, reset to 0) as primitives built in place in the records themselves. The
 * identity matrix is stored at scratchpad 0x100 and the camera matrix and translation (scratchpad 0x08..0x24) loaded into the GTE. Per record:
 * type 1 (top three bits of byte 7): the position (words +8, +0x10) is rotated, dropped when its depth is beyond the limit (halfword at scratchpad 6,
 * times 4) or under 0xC0 or its projection is off the 0x400 x 0x400 window; otherwise the record becomes a POLY_FT4 whose corners come from
 * projecting the position -+ the radius (+0x18) with the identity matrix (so the radius is in screen units), linked at depth / 8 (tag length 9),
 * with the colour depth-cued through DPCS and the fog word at scratchpad 0xE0 or-ed into +0xC unless the flag word +0x20 has bit 3.
 * Any other type: the records' two vectors (+8/+0x10 and +0) are projected and the record becomes a line (tag length 4, linked at the mean depth / 16)
 * preceded by the two-word primitive at +0x14. */
#ifdef NON_MATCHING
/* The PC supplies a defined third vertex on the line path. See src/pc/functest/Effect_draw_queued_sprites.c. */
void Effect_draw_queued_sprites(void) {
    s32 mac[3];   /* MAC1..3 (a sprite), SZ1..3 (a line) */
    SVECTOR v[3]; /* the three corners for RTPT */
    s16 sxy[2];   /* SXY2: the projected position, then the first corner */
    s16 sxy1[2];  /* the second corner */
    u32 rgb;      /* the depth-cued colour */
    u32 n;
    u32 i;
    u32 *id;
    u8 *rec;
    u32 *slot;
    s32 r, x, y, z;
    u32 xy, zw;

    n = Effect_sprite_queue_count;
    id = SPAD(0x100);
    id[0] = 0x1000;
    id[1] = 0;
    id[2] = 0x1000;
    id[3] = 0;
    id[4] = 0x1000;
    id[5] = 0;
    id[6] = 0;
    id[7] = 0;
    Effect_sprite_queue_count = 0;
    gte_ctc2_rt(SPAD(8));
    gte_ctc2_tr(SPAD(8));
    for (i = 0; i < n; i++) {
        rec = PS1_P(u8, Effect_sprite_queue[i]);
        PC_HOOK(key_element, 8, i, rec);
        if ((rec[7] >> 5) == 1) {
            xy = *(u32 *)(rec + 8); /* PS1-layout */
            zw = *(u32 *)(rec + 0x10); /* PS1-layout */
            *(u32 *)&v[0] = xy;
            *(u32 *)&v[0].vz = zw;
            gte_lwc2(0, v, 0);
            gte_lwc2(1, v, 4);
            gte_ld_wait();
            gte_mvmva(1, 0, 0, 0, 0);
            gte_swc2_mac(mac);
            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < 0xC0) {
                PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, mac[2], 0, 0);
                continue;
            }
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, sxy, 0);
            if ((u16)(sxy[0] + 0x160) > 0x400) {
                continue;
            }
            if ((u16)(sxy[1] + 0x88) > 0x400) {
                continue;
            }
            gte_ctc2_rt(id);
            gte_ctc2_tr(id);
            r = *(s32 *)(rec + 0x18); /* PS1-layout */
            x = mac[0];
            y = mac[1];
            z = mac[2];
            v[0].vx = x - r;
            v[0].vy = y - r;
            v[1].vx = x + r;
            v[1].vy = y + r;
            v[2].vx = x;
            v[2].vy = y;
            v[0].vz = v[1].vz = v[2].vz = z;
            gte_lwc2(0, v, 0);
            gte_lwc2(1, v, 4);
            gte_lwc2(2, v, 8);
            gte_lwc2(3, v, 12);
            gte_lwc2(4, v, 16);
            gte_lwc2(5, v, 20);
            gte_ld_wait();
            gte_rtpt();
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (z >> 3);
            if (*(u32 *)(rec + 0x20) & 8) { /* PS1-layout */
                addPrimLen(slot, rec, 9);
            } else {
                *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 0x200) & 0x1F] << 16;
                gte_lwc2(6, rec + 4, 0); /* PS1-layout */
                gte_ld_wait();
                gte_dpcs();
                addPrimLen(slot, rec, 9);
                gte_swc2(22, &rgb, 0);
                *(u32 *)(rec + 4) = rgb; /* PS1-layout */
                *(u32 *)(rec + 0xC) |= *(u32 *)SPAD(0xE0); /* PS1-layout */
            }
            gte_swc2(12, rec + 8, 0); /* PS1-layout */
            gte_swc2(12, sxy, 0);
            gte_swc2(13, rec + 0x20, 0); /* PS1-layout */
            gte_swc2(13, sxy1, 0);
            *(u32 *)(rec + 0x10) = ((u32)(s32)sxy[1] << 16) | (u16)sxy1[0]; /* PS1-layout */
            *(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)sxy[0]; /* PS1-layout */
            PC_HOOK(precise_splice, rec);
            gte_ctc2_rt(SPAD(8));
            gte_ctc2_tr(SPAD(8));
        } else {
            xy = *(u32 *)(rec + 8); /* PS1-layout */
            zw = *(u32 *)(rec + 0x10); /* PS1-layout */
            *(u32 *)&v[0] = xy;
            *(u32 *)&v[0].vz = zw;
            *(u32 *)&v[1] = *(u32 *)rec;
            v[1].vz = v[0].pad;
            /* RTPT uses all three components of V2 on this path. The VZ loads skip the pads. */
            v[2].vx = v[2].vy = v[2].vz = 0;
            gte_lwc2(0, v, 0);
            gte_lwc2(1, v, 4);
            gte_lwc2(2, v, 8);
            gte_lwc2(3, v, 12);
            gte_lwc2(4, v, 16);
            gte_lwc2(5, v, 20);
            gte_ld_wait();
            gte_rtpt();
            PSX_TAG_WORD(rec + 0x14) = (2 << PSX_TAG_LEN_SHIFT) | PSX_LINK(rec); /* PS1-layout */
            *(u32 *)(rec + 0x1C) = 0; /* PS1-layout */
            gte_swc2(17, mac, 0);
            gte_swc2(18, mac, 4);
            gte_swc2(19, mac, 8);
            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[0] || mac[0] < 0xC0) {
                PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, mac[0], 0, 0);
                continue;
            }
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + ((mac[0] + mac[1]) >> 4);
            addPrimsLen(slot, rec + 0x14, rec, 4); /* PS1-layout */
            gte_swc2(12, rec + 8, 0); /* PS1-layout */
            gte_swc2(13, rec + 0x10, 0); /* PS1-layout */
        }
    }
    PC_HOOK(key_end);
}
#else
/* PS1EXACT(FP5-Q5 / P5 unset-local): the line path leaves all three components of the third RTPT vertex unset. */
void Effect_draw_queued_sprites(void) {
    s32 mac[3];   /* MAC1..3 (a sprite), SZ1..3 (a line) */
    SVECTOR v[3]; /* the three corners for RTPT */
    s16 sxy[2];   /* SXY2: the projected position, then the first corner */
    s16 sxy1[2];  /* the second corner */
    u32 rgb;      /* the depth-cued colour */
    u32 n;
    u32 i;
    u32 *id;
    u8 *rec;
    u32 *slot;
    s32 r, x, y, z;
    u32 xy, zw;

    n = Effect_sprite_queue_count;
    id = SPAD(0x100);
    id[0] = 0x1000;
    id[1] = 0;
    id[2] = 0x1000;
    id[3] = 0;
    id[4] = 0x1000;
    id[5] = 0;
    id[6] = 0;
    id[7] = 0;
    Effect_sprite_queue_count = 0;
    gte_ctc2_rt(SPAD(8));
    gte_ctc2_tr(SPAD(8));
    for (i = 0; i < n; i++) {
        rec = PS1_P(u8, Effect_sprite_queue[i]);
        PC_HOOK(key_element, 8, i, rec);
        if ((rec[7] >> 5) == 1) { /* PS1-layout */
            xy = *(u32 *)(rec + 8); /* PS1-layout */
            zw = *(u32 *)(rec + 0x10); /* PS1-layout */
            *(u32 *)&v[0] = xy;
            *(u32 *)&v[0].vz = zw;
            gte_ldv0(v);
            gte_ld_wait();
            gte_mvmva(1, 0, 0, 0, 0);
            gte_swc2_mac(mac);
            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < 0xC0) {
                PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, mac[2], 0, 0);
                continue;
            }
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, sxy, 0);
            if ((u16)(sxy[0] + 0x160) > 0x400) {
                continue;
            }
            if ((u16)(sxy[1] + 0x88) > 0x400) {
                continue;
            }
            gte_ctc2_rt(id);
            gte_ctc2_tr(id);
            r = *(s32 *)(rec + 0x18); /* PS1-layout */
            x = mac[0];
            y = mac[1];
            z = mac[2];
            v[0].vx = x - r;
            v[0].vy = y - r;
            v[1].vx = x + r;
            v[1].vy = y + r;
            v[2].vx = x;
            v[2].vy = y;
            v[0].vz = v[1].vz = v[2].vz = z;
            gte_ldv3(v);
            gte_ld_wait();
            gte_rtpt();
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (z >> 3);
            if (*(u32 *)(rec + 0x20) & 8) { /* PS1-layout */
                addPrimLen(slot, rec, 9);
            } else {
                *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 0x200) & 0x1F] << 16;
                gte_lwc2(6, rec + 4, 0); /* PS1-layout */
                gte_ld_wait();
                gte_dpcs();
                addPrimLen(slot, rec, 9);
                gte_swc2(22, &rgb, 0);
                *(u32 *)(rec + 4) = rgb; /* PS1-layout */
                *(u32 *)(rec + 0xC) |= *(u32 *)SPAD(0xE0); /* PS1-layout */
            }
            gte_swc2(12, rec + 8, 0); /* PS1-layout */
            gte_swc2(12, sxy, 0);
            gte_swc2(13, rec + 0x20, 0); /* PS1-layout */
            gte_swc2(13, sxy1, 0);
            *(u32 *)(rec + 0x10) = ((u32)(s32)sxy[1] << 16) | (u16)sxy1[0]; /* PS1-layout */
            *(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)sxy[0]; /* PS1-layout */
            gte_ctc2_rt(SPAD(8));
            gte_ctc2_tr(SPAD(8));
        } else {
            xy = *(u32 *)(rec + 8); /* PS1-layout */
            zw = *(u32 *)(rec + 0x10); /* PS1-layout */
            *(u32 *)&v[0] = xy;
            *(u32 *)&v[0].vz = zw;
            *(u32 *)&v[1] = *(u32 *)rec;
            v[1].vz = v[0].pad;
            /* RTPT takes V2 from the previous sprite or whatever was already on the stack. */
            PS1_RESIDUE(v[2].vx);
            PS1_RESIDUE(v[2].vy);
            PS1_RESIDUE(v[2].vz);
            gte_ldv3(v);
            gte_ld_wait();
            gte_rtpt();
            PSX_TAG_WORD(rec + 0x14) = (2 << PSX_TAG_LEN_SHIFT) | PSX_LINK(rec); /* PS1-layout */
            *(u32 *)(rec + 0x1C) = 0; /* PS1-layout */
            gte_swc2(17, mac, 0);
            gte_swc2(18, mac, 4);
            gte_swc2(19, mac, 8);
            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[0] || mac[0] < 0xC0) {
                PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, mac[0], 0, 0);
                continue;
            }
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + ((mac[0] + mac[1]) >> 4);
            addPrimsLen(slot, rec + 0x14, rec, 4); /* PS1-layout */
            gte_swc2(12, rec + 8, 0); /* PS1-layout */
            gte_swc2(13, rec + 0x10, 0); /* PS1-layout */
        }
    }
    PC_HOOK(key_end);
}
#endif
#undef SPAD

extern MATRIX Effect_square_matrix[];
typedef struct {
    u32 tag;
    u32 colour; /* the first corner's colour and the primitive code; the fog-blended colour when drawn with fog */
    u32 xy;     /* in: the centre's x and y halfwords; out: the first corner's screen x and y */
    u32 fC;     /* the fog factor is ORed in */
    u32 z;      /* in: the centre's z halfword; out: the second corner's screen x and y */
    u32 f14;
    u32 radius; /* in: half the side; out: the third corner's screen x and y */
    u32 f1C;
    u32 flags;  /* in: bit 3 = no fog; out: the fourth corner's screen x and y */
    u32 f24;
} EffectSquare;
PS1_LAYOUT(EffectSquare, 0x28);

typedef struct {
    s16 vx, vy;
} EffectScreenXY;

/* Consumes and clears the queued square count, projecting each record.
 * Applies depth culling and optional fog, then links visible packets
 * through the scratchpad ordering table and writes their screen corners. */
/* FAKEMATCH(ps1-split, edited body): scratchpad accesses, the packet's tag link and the centre's two word stores through split macros (R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02); two vertex pads unset (R2, user 2026-11-19). Functest Effect_draw_queued_squares. */
void Effect_draw_queued_squares(void) {
    VECTOR centre;
    SVECTOR corners[3];
    EffectScreenXY sxy0, sxy1;
    u32 colour;
    u32 count = Effect_sprite_queue_count;
    u32 i;

    PS1_RESIDUE(corners[1].pad);
    PS1_RESIDUE(corners[2].pad);

    Effect_sprite_queue_count = 0;
    for (i = 0; i < count; i++) {
        EffectSquare *rec;
        s32 depth, x, y;
        u32 radius;
        u32 *slot;

        gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
        gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
        PC_HOOK(key_element, 10, i, PS1_P(EffectSquare, Effect_sprite_queue[i]));
        PS1_SET_HALF_PAIR_WORD(corners[0].vx, corners[0].vy, PS1_P(EffectSquare, Effect_sprite_queue[i])->xy);
        PS1_SET_HALF_PAIR_WORD(corners[0].vz, corners[0].pad, PS1_P(EffectSquare, Effect_sprite_queue[i])->z);
        gte_ldv0(&corners[0]);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2_mac(&centre);
        depth = centre.vz;
        if (PS1_GET_SCRATCH_HALF(6) * 4 < depth || depth < 0xC0) {
            PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, depth, 0, 0);
            continue;
        }
        gte_ctc2_rt(Effect_square_matrix);
        gte_ctc2_tr(Effect_square_matrix);
        rec = PS1_P(EffectSquare, Effect_sprite_queue[i]);
        x = centre.vx;
        y = centre.vy;
        radius = rec->radius;
        corners[2].vx = x;
        corners[2].vy = y;
        corners[0].vz = corners[1].vz = corners[2].vz = depth;
        corners[0].vx = x - radius;
        corners[0].vy = y - radius;
        corners[1].vx = x + radius;
        corners[1].vy = y + radius;
        gte_ldv3(corners);
        gte_ld_wait();
        gte_rtpt();
        slot = PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + (depth >> 3);
        if (PS1_P(EffectSquare, Effect_sprite_queue[i])->flags & 8) {
            PS1_ADD_PRIM_LEN(slot, rec, 9);
        } else {
            PS1_SET_SCRATCH_WORD(0xE0, (u32)Fog_depth_factors[(depth / 512) & 31] << 16);
            gte_lwc2(6, &PS1_P(EffectSquare, Effect_sprite_queue[i])->colour, 0);
            gte_ld_wait();
            gte_dpcs();
            PS1_ADD_PRIM_LEN(slot, rec, 9);
            gte_swc2(22, &colour, 0);
            rec->colour = colour;
            rec->fC |= PS1_GET_SCRATCH_WORD(0xE0);
        }
        gte_swc2(12, &rec->xy, 0);
        gte_swc2(12, &sxy0, 0);
        gte_swc2(13, &rec->flags, 0);
        gte_swc2(13, &sxy1, 0);
        rec->z = ((u32)(s32)sxy0.vy << 16) | (u16)sxy1.vx;
        rec->radius = ((u32)(s32)sxy1.vy << 16) | (u16)sxy0.vx;
        PC_HOOK(precise_splice, rec);
    }
    PC_HOOK(key_end);
}

/* Reads pair number `pair` of sublist number `sub` of a stage node (`node` is the node's address, StgNode in include/stagedata.h: the sublist address is the word at
 * +0x18 + 4 * sub; a sublist is a head word whose low byte is the count of header words that follow, then 8-byte pairs of packed pointers, tag in the top byte,
 * address in the low 24 bits) and writes four words to `out`: the head word, the tag of the pair's second pointer, then the two addresses as KSEG0 pointers
 * (low 24 bits | 0x80000000). The original builds them in a 16-byte stack record (first the head word, the first address, then the tag and the second address)
 * and block-copies it to out, which it returns (v0). `rec` walks from the head word to the pair, and `w` holds the head word, then the pair's second word
 * (one register each in the asm; a local per value is 17 to 18 differing lines). */
typedef struct {
    u32 w[4];
} Word4;

/* Builds a Word4 at out and returns out. The sublist record is the word pointer stored at node +
 * sub * 4 + 0x18; its head word's low byte (a word count) offsets to pair number pair (two words at
 * index pair * 2 + 1 past that offset). Stores: the head word, the pair's second word >> 24, the
 * pair's first word masked to an address with the KSEG0 base, and the second word likewise masked
 * with the KSEG0 base. */
s32 *Stage_node_pair_read(s32 *out, s32 node, s32 sub, s32 pair) {
    Word4 sp;
    u32 *rec = PS1_P(u32, *PS1_P(u32, (u32)node + (u32)sub * 4 + 0x18)); /* PS1-layout: the sublist word of the node */
    u32 w;

    w = rec[0];
    rec = &(rec + (w & 0xFF))[pair * 2 + 1]; /* past the head word and its header words, to the pair (a signed index: same bytes on PC as on PS1) */
    sp.w[0] = w;
    sp.w[2] = (rec[0] & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE;
    w = rec[1];
    sp.w[1] = w >> 24;
    sp.w[3] = (w & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE;
    *(Word4 *)out = sp;
    return out;
}

typedef struct { u32 w[2]; } Row8;

/* Copies one aligned texture-coordinate row to a possibly unaligned packet buffer.
 * Stage callers pass the table as a stored PS1 address. */
/* FAKEMATCH(carry-temp, edited body): the second word is carried across the store of the first (refused 2026-11-02). */
u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
    Row8 *tbl = PS1_P(Row8, table);
    Row8 row;
    u32 second = tbl[i].w[1];

    row.w[0] = tbl[i].w[0];
    row.w[1] = second;
    memcpy(dst, &row, sizeof(row));
    return dst;
}

typedef struct { u8 b[4]; } Bytes4; /* byte-aligned: copied with lwl/lwr/swl/swr */
typedef struct { u32 w; u8 pad[12]; } Row16;

/* Copies the first word of row `i` of the 16-byte-row table `tbl` to `dst` (which need not be word-aligned) and returns `dst`. Nothing calls it by name (no jal to it in main or the overlays).
 * The word goes through a stack temporary (an aligned store, then the byte-aligned struct copy), as the asm does. */
Bytes4 *Table_copy_row16_first_word(Bytes4 *dst, Row16 *tbl, s32 i) {
    u32 t = tbl[i].w;

    *dst = *(Bytes4 *)&t;
    return dst;
}

typedef struct { u8 b[12]; } Bytes12; /* byte-aligned: three lwl/lwr/swl/swr pairs */
typedef struct { u32 w[4]; } Row16x4;

/* Copies words 1..3 of row `i` of the 16-byte-row table `tbl` to `dst` (which need not be word-aligned) and returns `dst`: Table_copy_row16_first_word's twin for the last three words of the row.
 * The words go through a stack temporary as in Table_copy_row16_first_word. `word1` (carry Q2, user 2026-11-11): word 1 is read through `tbl` before the
 * store `t.b` through the address-taken stack temporary `t`, which cc1 treats as a may-alias store; no temp-free order of the three stores
 * matches (abc 7 lines/435, acb 10/448, bac 7/429, bca 9/447, cab 10/443, cba 9/448; a 12-byte struct copy 8/283). */
Bytes12 *Table_copy_row16_last_words(Bytes12 *dst, Row16x4 *tbl, s32 i) {
    u32 word1 = tbl[i].w[1];
    struct { u32 a, b, c; } t;

    t.b = tbl[i].w[2];
    t.c = tbl[i].w[3];
    t.a = word1;
    *dst = *(Bytes12 *)&t;
    return dst;
}

/* Copies the two words at src into row `row` of `table` (rows of two words). */
void Table_set_row8(s32 (*table)[2], s32 row, s32 *src) {
    table[row][0] = src[0];
    table[row][1] = src[1];
}

/* Stores the word *src into word 0 of row `row` of `table` (rows of four words). */
void Table_set_row16_first_word(s32 (*table)[4], s32 row, s32 *src) {
    table[row][0] = *src;
}

/* Copies three words from src into words 1 to 3 of row `row` of `table` (rows of four words). */
void Table_set_row16_last_words(s32 (*table)[4], s32 row, s32 *src) {
    table[row][1] = src[0];
    table[row][2] = src[1];
    table[row][3] = src[2];
}
