#include "common.h"
#include "ovl/stgrec.h"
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

extern u32 D_800BE6D8[]; /* the queued effect records (addresses; 256 entries) */

/* Takes the next 0x28-byte primitive (the cursor at scratchpad 0x70, a PS1 address) for an effect record, queues its address in D_800BE6D8 for Effect_draw_queued_sprites and returns
 * it; 0 when the queue (count D_800988FC) already holds 0x100. The queue is drawn and emptied by Effect_draw_queued_sprites. */
u32 *Effect_take_sprite_primitive(void) {
    s32 count = D_800988FC;
    u32 *cursor;
    u32 prim;

    if ((u32)count >= 0x100) {
        return PS1_P_LOW(u32, 0); /* the caller never tests it: on the PS1 it then writes low RAM */
    }
    cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
    prim = *cursor;
    D_800988FC = count + 1;
    D_800BE6D8[count] = prim;
    *cursor = prim + 0x28;
    return PS1_P(u32, prim);
}

/* Takes a 0x20-byte slot for a shaded line from the scratchpad cursor at 0x70.
 * Appends its address to D_800BE6D8 and advances the cursor and queue count.
 * When the queue holds 256 entries, returns the mapped PS1 address zero.
 * The trail and spark callers write through the result in either case. */
u32 *Effect_take_line_primitive(void) {
    s32 count = D_800988FC;
    u32 *cursor;
    u32 primitive_address;

    if ((u32)count >= 0x100) {
        return PS1_P_LOW(u32, 0);
    }
    cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
    primitive_address = *cursor;
    D_800988FC = count + 1;
    D_800BE6D8[count] = primitive_address;
    *cursor = primitive_address + 0x20;
    return PS1_P(u32, primitive_address);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: the line's RTPT consumes a third vertex left over on the original stack.
 * Supply a defined third vertex. Equivalence test: src/pc/functest/Effect_draw_queued_sprites.c. */
extern u8 D_800C0DC0[];

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws the effect records queued in D_800BE6D8 (count in D_800988FC, reset to 0) as primitives built in place in the records themselves. The
 * identity matrix is stored at scratchpad 0x100 and the camera matrix and translation (scratchpad 0x08..0x24) loaded into the GTE. Per record:
 * type 1 (top three bits of byte 7): the position (words +8, +0x10) is rotated, dropped when its depth is beyond the limit (halfword at scratchpad 6,
 * times 4) or under 0xC0 or its projection is off the 0x400 x 0x400 window; otherwise the record becomes a POLY_FT4 whose corners come from
 * projecting the position -+ the radius (+0x18) with the identity matrix (so the radius is in screen units), linked at depth / 8 (tag length 9),
 * with the colour depth-cued through DPCS and the fog word at scratchpad 0xE0 or-ed into +0xC unless the flag word +0x20 has bit 3.
 * Any other type: the records' two vectors (+8/+0x10 and +0) are projected and the record becomes a line (tag length 4, linked at the mean depth / 16)
 * preceded by the two-word primitive at +0x14. */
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

    n = D_800988FC;
    id = SPAD(0x100);
    id[0] = 0x1000;
    id[1] = 0;
    id[2] = 0x1000;
    id[3] = 0;
    id[4] = 0x1000;
    id[5] = 0;
    id[6] = 0;
    id[7] = 0;
    D_800988FC = 0;
    gte_ctc2_rt(SPAD(8));
    gte_ctc2_tr(SPAD(8));
    for (i = 0; i < n; i++) {
        rec = PS1_P(u8, D_800BE6D8[i]);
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
                *(u32 *)SPAD(0xE0) = D_800C0DC0[(z / 0x200) & 0x1F] << 16;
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
                continue;
            }
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + ((mac[0] + mac[1]) >> 4);
            addPrimsLen(slot, rec + 0x14, rec, 4); /* PS1-layout */
            gte_swc2(12, rec + 8, 0); /* PS1-layout */
            gte_swc2(13, rec + 0x10, 0); /* PS1-layout */
        }
    }
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Effect_draw_queued_sprites);
#endif

/* Consumes and clears the queued square count, projecting each record.
 * Applies depth culling and optional fog, then links visible packets
 * through the scratchpad ordering table and writes their screen corners. */
#ifdef NON_MATCHING
/* FUNCTIONAL: projects queued square effects, with optional depth colour.
 * Equivalence test: src/pc/functest/Effect_draw_queued_squares.c. */
extern MATRIX D_80097CD4[];
void Effect_draw_queued_squares(void) {
    u32 count = (u32)D_800988FC, i;
    D_800988FC = 0;
    for (i = 0; i < count; i++) {
        u8 *rec;
        s32 center[3], depth;
        u32 radius, sxy0, sxy1, fog;
        u32 *slot;
        SVECTOR corners[3] = {0};
        gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
        gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
        rec = PS1_P(u8, D_800BE6D8[i]);
        /* PS1-layout: centre XY +8, Z +10, radius +18, flags +20. */
        gte_lwc2(0, rec + 8, 0);
        gte_lwc2(1, rec + 0x10, 0);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2_mac(center);
        depth = center[2];
        if (depth > *(u16 *)MEMMAP_PTR(SCRATCHPAD(6)) * 4 || depth < 0xC0) continue;
        gte_ctc2_rt(D_80097CD4);
        gte_ctc2_tr(D_80097CD4);
        rec = PS1_P(u8, D_800BE6D8[i]);
        radius = *(u32 *)(rec + 0x18);
        /* VZ upper halves are ignored by the GTE; initialize their C storage. */
        corners[0].vx = (u32)center[0] - radius;
        corners[0].vy = (u32)center[1] - radius;
        corners[0].vz = depth;
        corners[1].vx = (u32)center[0] + radius;
        corners[1].vy = (u32)center[1] + radius;
        corners[1].vz = depth;
        corners[2].vx = center[0];
        corners[2].vy = center[1];
        corners[2].vz = depth;
        gte_lwc2(0, corners, 0);
        gte_lwc2(1, corners, 4);
        gte_lwc2(2, corners, 8);
        gte_lwc2(3, corners, 12);
        gte_lwc2(4, corners, 16);
        gte_lwc2(5, corners, 20);
        gte_ld_wait();
        gte_rtpt();
        slot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + (depth >> 3);
        if (*(u32 *)(PS1_P(u8, D_800BE6D8[i]) + 0x20) & 8) {
            addPrimLen(slot, rec, 9);
        } else {
            fog = (u32)D_800C0DC0[(depth / 512) & 31] * 65536;
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)) = fog;
            gte_lwc2(6, PS1_P(u8, D_800BE6D8[i]) + 4, 0);
            gte_ld_wait();
            gte_dpcs();
            addPrimLen(slot, rec, 9);
            /* PS1-layout: 40-byte square: color +4, screen corners +8/+10/+18/+20 and fog/UV word +C. */
            gte_swc2(22, rec + 4, 0);
            *(u32 *)(rec + 0xC) |= *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        }
        /* PS1-layout: 40-byte square: color +4, screen corners +8/+10/+18/+20 and fog/UV word +C. */
        gte_swc2(12, rec + 8, 0);
        sxy0 = gte_mfc2(12);
        gte_swc2(13, rec + 0x20, 0);
        sxy1 = gte_mfc2(13);
        *(u32 *)(rec + 0x10) = (sxy0 & 0xFFFF0000) | (sxy1 & 0xFFFF);
        *(u32 *)(rec + 0x18) = (sxy1 & 0xFFFF0000) | (sxy0 & 0xFFFF);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Effect_draw_queued_squares);
#endif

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

typedef struct { u8 b[8]; } Bytes8; /* byte-aligned: copied with two lwl/lwr pairs */
typedef struct { u32 w[2]; } Row8;

/* Copies row `i` of the 8-byte-row table at the PS1 address `table` to `dst` (which need not be word-aligned) and returns `dst`: Table_copy_row16_first_word's twin for two words (that one takes the first word of 16-byte rows).
 * The overlay callers pass the table address as they read it from a record (a stored PS1 address, an s32 there), so it is translated here (PS1_P, rule C1).
 * The two words are read first, then stored to a stack struct and copied from there as bytes, as the asm does; with the struct assignment `Row8 t = tbl[i]` the stack frame is allocated before the loads (2 differing lines, score 60). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. It matched at commit 359cd9866 and has a native regression test in src/pc/functest/Table_copy_row8.c. */
/* Copies the 8-byte row `i` of the table at the PS1 address `table` to `dst` (any alignment) and returns `dst`; the overlays'
 * packet builders (st00, st13, st17, st1b, st1e) copy a texture-coordinate row with it. */
u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
    Row8 *tbl = PS1_P(Row8, table);
    u32 t0 = tbl[i].w[0];
    u32 t1 = tbl[i].w[1];
    struct { u32 a, b; } t;

    t.a = t0;
    t.b = t1;
    *(Bytes8 *)dst = *(Bytes8 *)&t;
    return dst;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Table_copy_row8);
#endif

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

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Model_draw_jointed_unflagged.c. Hands every 0x560-byte record whose flag byte has bit 1 set to the jointed model drawer
 * Model_draw_jointed_unflagged: 4 records below JOINTREC_A_END, then 16 below JOINTREC_B_END, each sweep highest first. No caller in the PS1 image. The original builds
 * both end addresses as lui/ori pairs that cc1 folds into lui/addiu (docs/hard/hard-m7-lane4d.md), the only difference. Stays FUNCTIONAL (user 2026-11-27, mainpromo6 Q2):
 * an end pointer decremented before the flag test leaves 1 line, the counter `li` assembled as `ori` where GAS gives `addiu`; with its sibling Model_draw_jointed_pools'
 * lui/ori/addu load, a form no maspsx emits (likely an object built by an older aspsx), so no assembler setting or file split is tried (docs/hard/hard-m7-mainq1.md). */
void Model_draw_jointed_unflagged(u8 *obj);
void Model_draw_jointed_pools_unflagged(void) {
    u8 *rec;
    s32 n;

    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END) - 0x560; /* PS1-layout: the record stride */
    n = 4;
    do {
        n--;
        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
            Model_draw_jointed_unflagged(rec);
        rec -= 0x560; /* PS1-layout */
    } while (n != 0);
    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END) - 0x560; /* PS1-layout */
    n = 16;
    do {
        n--;
        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
            Model_draw_jointed_unflagged(rec);
        rec -= 0x560; /* PS1-layout */
    } while (n != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Model_draw_jointed_pools_unflagged);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Model_draw_jointed_unflagged.c. 6 differing lines, score 125, 1,248 B against 1,252 B (tools/diff.py --nonmatching;
 * 29 lines, 645 before gte_swc2_mac and the call's add order). Left: one instruction of the fog-table load. The original reads D_800C0DC0[idx]
 * as `lui $at; ori $at, 0xDC0; addu $at, $at, idx; lbu 0($at)`, an assembler expansion through $at with the low half by ori, which cc1 2.7.2 and
 * maspsx (any --aspsx-version) never emit: the symbol form gives `lui $at, %hi; addu; lbu %lo($at)` (one instruction short), an absolute address
 * the GNU as form `addu $at, idx, $at`. It is the only such load in main, and its caller Model_draw_jointed_pools_unflagged keeps `lui/ori` address pairs that
 * cc1 folds (docs/hard/hard-m7-lane4d.md): most likely this object was assembled by an older aspsx. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
extern u8 D_800C0DC0[]; /* a 32-entry byte table (the fog factor by depth) */
void Model_block_draw(ModelHead *arg0);
/* The joint offsets of the records Model_draw_jointed_unflagged draws (PS1-layout; the view's extent up to the end of the offsets): one SVECTOR per joint, its
 * pad halfword the joint's colour. */
typedef struct {
    u8 head[0x438];
    SVECTOR ofs[13];
} JointOfsB;
PS1_LAYOUT(JointOfsB, 0x4A0);

/* The jointed model drawer of the 0x560-byte records Model_draw_jointed_pools_unflagged walks (PS1-layout; +0x0C the position vector, +0x80 the address of the
 * table of model block addresses (words +0x70 near, +0x74 mid, +0x78 far), +0x138 the joint matrices (0x20 apart), +0x438 each joint's offset
 * vector (8 apart), +0x43E its colour, +0x55E the base colour, +0x4F9 the joint count, +0x4F8 / +0x4FB the model block index and the skip flag
 * of each joint (4 apart)). Model_draw_jointed's body without the record's flag byte (no on-screen bit, no always-draw bypass), with no mid-to-far
 * lift and no second matrix base: projects the position, returns when its depth is outside the scratchpad's limits or its screen xy outside the
 * window, picks the block by depth, then turns each joint through the world matrix into the scratchpad matrix 0xC0 and hands its block to
 * Model_block_draw. A joint's own colour (when the base colour is 0) is mixed with IR0 set to the scratchpad address 0x1F8000EC, as in
 * Model_draw_jointed_st17. */
void Model_draw_jointed_unflagged(u8 *obj) {
    s32 tv[6];   /* the joint offset turned by the world rotation (MAC1..3); tv[3..5] unused, as in Model_draw_jointed */
    u16 sxy[2];  /* the screen xy of the position */
    s32 z;       /* its depth, then the joint count */
    s32 i;
    s32 col;       /* the base colour (0: each joint has its own) */
    s32 joint_col;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tv(SPAD(0x30));
    gte_lwc2(0, obj + 0xC, 0); /* PS1-layout */
    gte_lwc2(1, obj + 0xC, 4); /* PS1-layout */
    gte_ld_wait();
    gte_rtps();
    gte_swc2(8, SPAD(0xEC), 0);
    gte_swc2(14, sxy, 0);
    gte_mfc2_sz3q(&z);
    if (*(u16 *)SPAD(6) < z) {
        return;
    }
    if (z < (0x30 >> *(u8 *)SPAD(0x74))) {
        return;
    }
    if ((u16)(sxy[0] + 0x160) > 0x400) {
        return;
    }
    if ((u16)(sxy[1] + 0x88) > 0x400) {
        return;
    }
    *(u32 *)SPAD(0xE0) = D_800C0DC0[(z / 128) & 0x1F] << 16;
    /* PS1-layout: obj + 0x80 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
    if (z >= 0x709) {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x80)) + 0x78) + 0x14; /* PS1-layout */
    } else if (z >= 0x2BD) {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x80)) + 0x74) + 0x14; /* PS1-layout */
    } else {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x80)) + 0x70) + 0x14; /* PS1-layout */
    }
    col = *(s16 *)(obj + 0x55E); /* PS1-layout */
    z = *(s8 *)(obj + 0x4F9); /* PS1-layout: the joint count */
    JOINT_COLOR_WORD(col);
    JOINT_COLOR_DPCS();
    for (i = 0; i < z; i++) {
        if (*(s8 *)(obj + 0x4FB + i * 4) >= 0) { /* PS1-layout */
            JOINT_TURN(obj + 0x138 + i * 0x20); /* PS1-layout: the joint matrices, 0x20 bytes apart */
            gte_ctc2_rt(SPAD(0x08));
            gte_lwc2(0, obj + 0x438 + i * 8, 0); /* PS1-layout */
            gte_lwc2(1, obj + 0x438 + i * 8, 4); /* PS1-layout */
            gte_ld_wait();
            gte_rtv0();
            gte_swc2_mac(tv);
            *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + tv[0];
            *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + tv[1];
            *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + tv[2];
            gte_ctc2_rt(SPAD(0xC0));
            gte_ctc2_tr(SPAD(0xC0));
            if (col == 0) {
                joint_col = ((JointOfsB *)obj)->ofs[i].pad;
                JOINT_COLOR_WORD(joint_col);
                gte_mtc2(8, SCRATCHPAD(0xEC)); /* IR0 = the scratchpad ADDRESS (low half 0xEC), not the word stored there */
                JOINT_COLOR_DPCS();
            }
            /* PS1-layout: the block index times the 0x14-byte head, added to the list's address (in that order: the original's operands) */
            Model_block_draw(PS1_P(ModelHead, obj[0x4F8 + i * 4] * 20 + *(u32 *)SPAD(0xE8)));
        }
    }
}

#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Model_draw_jointed_unflagged);
#endif

/* Draws one model block (a ModelHead) for Model_draw_jointed_unflagged: projects its vertices through the GTE into the
 * scratchpad (screen xy at 0x100, depth at 0x300), then adds each front-facing triangle (code 0x24) and quad (code 0x2C) to the ordering table
 * as a textured polygon in the primitive buffer. The polygon colour is the word at scratchpad 0xE4; the head's word w only carries texture state
 * (its high half is or-ed into the CLUT field, its low half into the texture-page field). Nothing is drawn when the block has no vertices. */
#ifdef NON_MATCHING
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
typedef struct {
    u16 uv0, uv1, uv2, uv3; /* texture words of the corners (the quad uses all four) */
    u32 idx;                /* vertex indices: bytes 0..2 (and 3 for a quad) */
} ModelFace;
PS1_LAYOUT(ModelFace, 0x0C);

/* Complete 0x100-byte render-control block, before the projected buffers. */
typedef struct {
    u8 reserved00[0x3C]; u32 ordering_table;
    u8 reserved40[0x30]; u32 packet;
    u8 reserved74[0x6C]; u32 clut, colour;
    u8 reservedE8[0x18];
} ModelDrawControl;
PS1_LAYOUT(ModelDrawControl, 0x100);
void Model_block_draw(ModelHead *blk) {
    ModelDrawControl *work = SPAD(0);
    /* Byte indices address the scratch buffers directly, including their overlap;
     * do not impose an artificial 128-element C member boundary. */
    u32 *sxy = SPAD(0x100);
    u16 *sz = SPAD(0x300);
    u32 texture_state = blk->w;
    u32 i, nvert;
    u32 depth;
    u32 *ot;
    u32 *prim;
    ModelFace *face;
    u32 *vtx_in;
    u32 corners;
    u32 next0, next1, next2, next3, next4, next5;

    nvert = blk->nvert;
    if (nvert != 0) {
        vtx_in = PS1_P(u32, blk->vtx);
        gte_lwc2(0, vtx_in, 0);
        gte_lwc2(1, vtx_in, 4);
        gte_lwc2(2, vtx_in, 8);
        gte_lwc2(3, vtx_in, 12);
        gte_lwc2(4, vtx_in, 16);
        gte_lwc2(5, vtx_in, 20);
        for (i = 0; i < nvert; i += 3) {
            gte_rtpt();
            vtx_in += 6;
            next0 = vtx_in[0];
            next1 = vtx_in[1];
            next2 = vtx_in[2];
            next3 = vtx_in[3];
            next4 = vtx_in[4];
            next5 = vtx_in[5];
            gte_swc2(12, sxy, 0);
            gte_swc2(13, sxy, 4);
            gte_swc2(14, sxy, 8);
            sz[0] = gte_mfc2_nd(17);
            sz[1] = gte_mfc2_nd(18);
            sz[2] = gte_mfc2_nd(19);
            gte_mtc2(0, next0);
            gte_mtc2(1, next1);
            gte_mtc2(2, next2);
            gte_mtc2(3, next3);
            gte_mtc2(4, next4);
            gte_mtc2(5, next5);
            sxy += 3;
            sz += 3;
        }
        sxy = SPAD(0x100);
        sz = SPAD(0x300);
        face = PS1_P(ModelFace, blk->tri);
        for (i = blk->ntri; i != 0; i--, face++) {
            corners = face->idx;
            gte_lwc2(12, &sxy[corners & 0xFF], 0);
            gte_lwc2(14, &sxy[(corners >> 16) & 0xFF], 0);
            gte_lwc2(13, &sxy[(corners >> 8) & 0xFF], 0);
            gte_nclip();
            if ((s32)gte_mfc2(24) > 0) {
                prim = PS1_P(u32, work->packet);
                work->packet += 0x20;
                gte_swc2(12, prim, 8);
                gte_swc2(13, prim, 0x10);
                gte_swc2(14, prim, 0x18);
                gte_mtc2(17, sz[corners & 0xFF]);
                gte_mtc2(18, sz[(corners >> 8) & 0xFF]);
                gte_mtc2(19, sz[(corners >> 16) & 0xFF]);
                gte_avsz3();
                gte_swc2(7, &depth, 0);
                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
                addPrimLen(ot, prim, 7);
                prim[1] = work->colour | 0x24000000;
                prim[3] = (texture_state & 0xFFFF0000) | face->uv0 | work->clut;
                prim[5] = (texture_state << 16) | face->uv1 | 0x200000;
                prim[7] = face->uv2;
            }
        }
        face = PS1_P(ModelFace, blk->quad);
        for (i = blk->nquad; i != 0; i--, face++) {
            corners = face->idx;
            gte_lwc2(12, &sxy[corners & 0xFF], 0);
            gte_lwc2(14, &sxy[(corners >> 16) & 0xFF], 0);
            gte_lwc2(13, &sxy[(corners >> 8) & 0xFF], 0);
            gte_nclip();
            if ((s32)gte_mfc2(24) > 0) {
                prim = PS1_P(u32, work->packet);
                work->packet += 0x28;
                gte_swc2(12, prim, 8);
                gte_swc2(13, prim, 0x10);
                gte_swc2(14, prim, 0x18);
                prim[8] = sxy[corners >> 24];
                gte_mtc2(16, sz[corners & 0xFF]);
                gte_mtc2(17, sz[(corners >> 8) & 0xFF]);
                gte_mtc2(18, sz[(corners >> 16) & 0xFF]);
                gte_mtc2(19, sz[corners >> 24]);
                gte_avsz4();
                gte_swc2(7, &depth, 0);
                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
                addPrimLen(ot, prim, 9);
                prim[1] = work->colour | 0x2C000000;
                prim[3] = (texture_state & 0xFFFF0000) | face->uv0 | work->clut;
                prim[5] = (texture_state << 16) | face->uv1 | 0x200000;
                prim[7] = face->uv2;
                prim[9] = face->uv3;
            }
        }
    }
}

#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Model_block_draw);
#endif

extern u8 D_800BFB20[], D_8009F108[], D_800C3580[], D_8009CF88[], D_800A3B40[], D_800A2D08[], D_800BF118[], D_800BBA90[];
extern u32 D_800989F0[], D_800987E8[], D_80098B20[], D_800987CC[], D_800987EC[], D_800989CC[]; /* [] externs: the original reads them by lui/lw (this file has no $gp access) */
extern s32 D_80098838[]; /* the 64-record pool's two in-use words */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Pool_reset_actor_pools.c (pc_functest); the boot-rung RAM compare (M7) is pending. Remains FUNCTIONAL after the mainretry5 inline pool reset retry. Empties the actor pools (the player pool only when with_players is nonzero) and numbers their slots:
 * each slot's byte at +1 holds the pool's kind in the high bits and its index in the low ones. Their allocation counters and pending bits
 * are cleared too. */
extern u32 D_80098A60, D_8009880C, D_80098B64, D_80098808, D_800988CC, D_80098818, D_80098A4C, D_8009883C;
extern s32 D_800988C8[];

/* Each row is one complete pool slot; byte +1 is its kind/index. */
typedef struct { u8 state, slot; u8 rest[0x10A]; } PoolSlot10C;
PS1_LAYOUT(PoolSlot10C, 0x10C);
typedef struct { u8 state, slot; u8 rest[0x3BE]; } PoolSlot3C0;
PS1_LAYOUT(PoolSlot3C0, 0x3C0);
typedef struct { u8 state, slot; u8 rest[0x5A2]; } PoolSlot5A4;
PS1_LAYOUT(PoolSlot5A4, 0x5A4);
typedef struct { u8 state, slot; u8 rest[0x46]; } PoolSlot48;
PS1_LAYOUT(PoolSlot48, 0x48);
typedef struct { u8 state, slot; u8 rest[0x22]; } PoolSlot24;
PS1_LAYOUT(PoolSlot24, 0x24);
typedef struct { u8 state, slot; u8 rest[0x4E]; } PoolSlot50;
PS1_LAYOUT(PoolSlot50, 0x50);
void Pool_reset_actor_pools(s32 with_players) {
    u32 i;
    if (with_players != 0) {
        PL_WORK *players = (PL_WORK *)D_800B51B0;
        Memory_range_zero(D_800B51B0, D_800B51B0 + 0xBE4 /* PS1-layout: inclusive last word of two complete player records */);
        for (i = 0; i < 0x2; i++) {
            /* Byte +1 is the player slot index, within PL_WORK.pad01. */
            players[i].pad01[0] = i;
        }
    }
    Memory_range_zero(D_800BFB20, D_800BFB20 + 0x10BC);
    D_800989F0[0] = 0;
    D_80098A60 = 0;
    for (i = 0; i < 0x10; i++) {
        ((PoolSlot10C *)D_800BFB20)[i].slot = 0x10 | i;
    }
    Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
    D_800987E8[0] = 0;
    D_8009880C = 0;
    for (i = 0; i < 0x10; i++) {
        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
    }
    Memory_range_zero(D_800C3580, D_800C3580 + 0x168C);
    D_80098B20[0] = 0;
    D_80098B64 = 0;
    for (i = 0; i < 0x4; i++) {
        ((PoolSlot5A4 *)D_800C3580)[i].slot = 0x40 | i;
    }
    Memory_range_zero(D_8009CF88, D_8009CF88 + 0x217C);
    D_800987CC[0] = 0;
    D_80098808 = 0;
    for (i = 0; i < 0x20; i++) {
        ((PoolSlot10C *)D_8009CF88)[i].slot = 0x60 | i;
    }
    Memory_range_zero(D_800A3B40, D_800A3B40 + 0x11FC);
    D_80098838[0] = 0;
    D_8009883C = 0;
    D_800988C8[0] = 0;
    D_800988CC = 0;
    for (i = 0; i < 0x40; i++) {
        ((PoolSlot48 *)D_800A3B40)[i].slot = 0x80 | i;
    }
    Memory_range_zero(D_800A2D08, D_800A2D08 + 0x23C);
    D_800987EC[0] = 0;
    D_80098818 = 0;
    for (i = 0; i < 0x10; i++) {
        ((PoolSlot24 *)D_800A2D08)[i].slot = 0xC0 | i;
    }
    Memory_range_zero(D_800BF118, D_800BF118 + 0x9FC);
    D_800989CC[0] = 0;
    D_80098A4C = 0;
    for (i = 0; i < 0x20; i++) {
        ((PoolSlot50 *)D_800BF118)[i].slot = 0xE0 | i;
    }
    Memory_range_zero(D_800BBA90, D_800BBA90 + 0x264);
    Memory_range_zero(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
}

#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Pool_reset_actor_pools);
#endif

extern u32 D_8009888C[]; /* bit 31 - n: the player n has been placed */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/func_8002EA50.c). m7-lane6big7 brought func_8002EA50 from 230 differing
 * lines, score 19,489, 712 B to 92 lines, score 5,700, 964 B against 1,088 (tools/diff.py --nonmatching): the helpers inline (the asm has their bodies at each
 * use), each kind with its own fill (cc1 cross-jumps the identical ones, as in the asm), the selector and the player index read as the bytes +2 and +3.
 * m7-maintwentyfirst1: the 16.16 words as chained stores (one shift, two stores) and the player's record addressed from its +0x58 (D_800B51B0 + 0x5F4, less
 * a record for player 0), 68 lines, score 2,245, 1,096 B. Residue: register choice around that base and the pool kinds' shared tail. */
extern u8 D_800C1B88[]; /* a byte, and the word it starts (PS1-layout) */
extern s8 Game_stage[]; /* read here as a halfword */
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *func_80031518(void);
u8 *func_80031618(void);
u8 *Pool_take_classC0_object(void);
u8 *Pool_take_classE0_object(void);

/* One 0x14-byte entry of a stage's spawn list: the first byte (-1 ends the list), the kind (0x00 a player, 0x20..0xE0 an object pool), a
 * halfword whose low byte is the entry's selector and high byte the player index, a halfword, a byte, a word and a position (x, y, z, pad). */
typedef struct {
    s8 flag;
    u8 type;
    union {
        u16 h;
        u8 b[2]; /* the selector, the player index */
    } h2;
    u16 h4;
    u8 pad6;
    u8 b7;
    u32 w8;
    SVECTOR v;
} SpawnRec;
PS1_LAYOUT(SpawnRec, 0x14);

/* The common head of every spawned record: the flag byte, the two halfwords and the word. */
static inline void Spawn_head(u8 *s, SpawnRec *r) {
    s[0] = r->flag;
    *(u16 *)(s + 2) = r->h2.h; /* PS1-layout */
    *(u16 *)(s + 4) = r->h4;
    *(u32 *)(s + 0xC) = r->w8;
}

/* The fill of a pool-0x20/0x40/0x60 record and of a player's record: the position as 16.16 words (twice) and as the 8-byte vector
 * (twice, the second copy made from the first), the four counters cleared and the byte +7 scaled by 16 into both halves of the pair. */
static inline void Spawn_pose(u8 *s, SpawnRec *r) {
    /* PS1-layout: +0x1C..+0x24 and +0x34..+0x3C the 16.16 words, +0x14 and +0x2C the vector, +0x54..+0x60 the halfwords */
    *(s32 *)(s + 0x1C) = *(s32 *)(s + 0x34) = (u32)r->v.vx << 16;
    *(s32 *)(s + 0x20) = *(s32 *)(s + 0x38) = (u32)r->v.vy << 16;
    *(s32 *)(s + 0x24) = *(s32 *)(s + 0x3C) = (u32)r->v.vz << 16;
    *(SVECTOR *)(s + 0x2C) = r->v;
    *(SVECTOR *)(s + 0x14) = *(SVECTOR *)(s + 0x2C);
    *(s16 *)(s + 0x5C) = 0;
    *(s16 *)(s + 0x54) = 0;
    *(s16 *)(s + 0x60) = 0;
    *(s16 *)(s + 0x58) = 0;
    *(s16 *)(s + 0x56) = *(s16 *)(s + 0x5E) = r->b7 << 4;
}

/* Walks the spawn list `list` (entries until a flag byte of -1) and creates each entry's record: kind 0x00 (only when `place` is set) fills the
 * player's record (D_800B51B0, or the second record 0x5F4 on for player index 1), clears its word +8 and sets the player's bit in D_8009888C; kinds 0x20, 0x40
 * and 0x60 take a record from their pool (kind 0x60 with selector 0x11 only while the word at D_800C1B88 names the current stage) and fill it
 * like a player's; kinds 0x80 and 0xE0 fill the position into +0x38 and the three halfwords +0x1C..+0x20; kind 0xC0 only the vector at +0x14;
 * any other kind is skipped. A full pool skips the entry. */
void func_8002EA50(u8 *list, s32 place) {
    SpawnRec *r = (SpawnRec *)list;
    u8 *s;
    u8 *pl;
    u8 *q;

    while (r->flag != -1) {
        switch (r->type) {
        case 0x00:
            if (place != 0) {
                D_8009888C[0] |= (1u << 31) >> r->h2.b[1];
                pl = D_800B51B0 + 0x5F4; /* PS1-layout: the second player record */
                if (r->h2.b[1] == 0) {
                    pl -= 0x5F4;
                }
                q = pl + 0x58; /* PS1-layout: the asm addresses the record from its +0x58 on */
                pl[0] = r->flag; /* PS1-layout */
                *(u16 *)(q - 0x56) = r->h2.h;
                *(u16 *)(q - 0x54) = r->h4;
                *(u32 *)(q - 0x50) = 0;
                *(u32 *)(q - 0x4C) = r->w8;
                *(s32 *)(q - 0x3C) = *(s32 *)(q - 0x24) = (u32)r->v.vx << 16;
                *(s32 *)(q - 0x38) = *(s32 *)(q - 0x20) = (u32)r->v.vy << 16;
                *(s32 *)(q - 0x34) = *(s32 *)(q - 0x1C) = (u32)r->v.vz << 16;
                *(SVECTOR *)(q - 0x2C) = r->v;
                *(SVECTOR *)(q - 0x44) = *(SVECTOR *)(q - 0x2C);
                *(s16 *)(q + 4) = 0;
                *(s16 *)(q - 4) = 0;
                *(s16 *)(q + 8) = 0;
                *(s16 *)q = 0;
                *(s16 *)(q + 6) = *(s16 *)(q - 2) = r->b7 << 4;
            }
            break;
        case 0x20:
            s = Pool_take_class20_actor();
            if (s != 0) {
                Spawn_head(s, r);
                Spawn_pose(s, r);
            }
            break;
        case 0x40:
            s = Pool_take_class40_actor();
            if (s != 0) {
                Spawn_head(s, r);
                Spawn_pose(s, r);
            }
            break;
        case 0x60:
            if (r->h2.b[0] == 0x11 && (D_800C1B88[0] == 0 || ((s32)(*(u32 *)D_800C1B88 << 8) >> 16) != *(s16 *)Game_stage)) {
                break;
            }
            s = func_80031518();
            if (s != 0) {
                Spawn_head(s, r);
                Spawn_pose(s, r);
            }
            break;
        case 0x80:
            s = func_80031618();
            if (s != 0) {
                Spawn_head(s, r);
                /* PS1-layout: +0x38 the vector, +0x1C..+0x20 its halfwords */
                *(SVECTOR *)(s + 0x38) = r->v;
                *(s16 *)(s + 0x1C) = r->v.vx;
                *(s16 *)(s + 0x1E) = r->v.vy;
                *(s16 *)(s + 0x20) = r->v.vz;
            }
            break;
        case 0xC0:
            s = Pool_take_classC0_object();
            if (s != 0) {
                Spawn_head(s, r);
                *(SVECTOR *)(s + 0x14) = r->v; /* PS1-layout */
            }
            break;
        case 0xE0:
            s = Pool_take_classE0_object();
            if (s != 0) {
                Spawn_head(s, r);
                /* PS1-layout: +0x38 the vector, +0x1C..+0x20 its halfwords */
                *(SVECTOR *)(s + 0x38) = r->v;
                *(s16 *)(s + 0x1C) = r->v.vx;
                *(s16 *)(s + 0x1E) = r->v.vy;
                *(s16 *)(s + 0x20) = r->v.vz;
            }
            break;
        }
        r++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", func_8002EA50);
#endif

void Pool_defer_class40_free(u8 *rec);
void func_800318D8(u8 *rec);
void func_80031988(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_8002EE90.c (pc_functest: every pool block, the kill and the hand-over, the holders' reference clear, six windows of literal images, 41 mutations of this C caught); the title-rung RAM compare (M7) is pending. */
void Pool_apply_hold_flags(u8 *slot, s32 flags);
void Contact_clear_carry_links(s32 arg0); /* the address of the freed record, as its PS1 address (the callee compares it with the words stored in the records) */
void func_800319F4(u8 *rec);

/* One pool of `count` records of `stride` bytes at base (PS1-layout, each pool is its own RAM array): a record is live when bit 31 - n of the
 * pool's bit word is set; KILL runs on a live record when flags has bit 7, else Pool_apply_hold_flags does (the hold/release flags). */
#define POOL_STEP(base, count, stride, bits, KILL)                  \
    do {                                                            \
        u8 *rec = (base);                                           \
        u32 b = (bits);                                             \
        s32 i;                                                      \
        for (i = 0; i < (count); i++, rec += (stride)) {            \
            if ((s32)(b << i) < 0) {                           \
                if (flags & 0x80) {                                  \
                    KILL                                            \
                } else {                                            \
                    Pool_apply_hold_flags(rec, flags);                       \
                }                                                   \
            }                                                       \
        }                                                           \
    } while (0)

/* Applies flags to the actor pools picked by pool_mask (bit 0 players, 1 the 16 of D_8009F108, 2 the 4 of D_800C3580, 3 D_800BFB20, 4 D_8009CF88
 * (whose records are also live while their byte 0 has bit 0 or 1 set), 5 and 6 the two 32-record halves of D_800A3B40 whose byte +2 is >= 0x80
 * or below, 7 D_800A2D08, 8 D_800BF118, 9 the title records D_800BBA90). With flags bit 7 the live records are removed, else they are handed to
 * Pool_apply_hold_flags; the title records instead get their two flag bits cleared (bit 7) or toggled / set by flags bits 0, 2 and 1, 3. */
void func_8002EE90(s32 pool_mask, s32 flags) {
    if (pool_mask & 1) {
        POOL_STEP(D_800B51B0, 2, 0x5F4, D_8009888C[0], {
            D_8009888C[0] &= ~((1u << 31) >> i);
            rec[0] = 0;
        });
    }
    if (pool_mask & 2) {
        POOL_STEP(D_8009F108, 0x10, 0x3C0, D_800987E8[0], {
            Contact_clear_carry_links(PS1_A(rec));
            func_80031824(rec);
        });
    }
    if (pool_mask & 4) {
        POOL_STEP(D_800C3580, 4, 0x5A4, D_80098B20[0], {
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_class40_free(rec);
        });
    }
    if (pool_mask & 8) {
        POOL_STEP(D_800BFB20, 0x10, 0x10C, D_800989F0[0], {
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_child_effect_free(rec);
        });
    }
    if (pool_mask & 0x10) {
        u8 *rec = D_8009CF88;
        u32 b = D_800987CC[0];
        s32 i;

        for (i = 0; i < 0x20; i++, rec += 0x10C) {
            if (((s32)(b << i) < 0) || (rec[0] & 3)) {
                if (flags & 0x80) {
                    Contact_clear_carry_links(PS1_A(rec));
                    func_800318D8(rec);
                } else {
                    Pool_apply_hold_flags(rec, flags);
                }
            }
        }
    }
    if (pool_mask & 0x20) {
        u8 *rec = D_800A3B40;
        s32 g, i;

        for (g = 0; g < 2; g++) {
            u32 b = D_80098838[g]; /* one occupancy word per bank of 32 records */

            for (i = 0; i < 0x20; i++, rec += 0x48) {
                if (((s32)(b << i) < 0) && rec[2] >= 0x80) {
                    if (flags & 0x80) {
                        func_80031988(rec);
                    } else {
                        Pool_apply_hold_flags(rec, flags);
                    }
                }
            }
        }
    }
    if (pool_mask & 0x40) {
        u8 *rec = D_800A3B40;
        s32 g, i;

        for (g = 0; g < 2; g++) {
            u32 b = D_80098838[g];

            for (i = 0; i < 0x20; i++, rec += 0x48) {
                if (((s32)(b << i) < 0) && rec[2] < 0x80) {
                    if (flags & 0x80) {
                        func_80031988(rec);
                    } else {
                        Pool_apply_hold_flags(rec, flags);
                    }
                }
            }
        }
    }
    if (pool_mask & 0x80) {
        POOL_STEP(D_800A2D08, 0x10, 0x24, D_800987EC[0], { func_800319F4(rec); });
    }
    if (pool_mask & 0x100) {
        POOL_STEP(D_800BF118, 0x20, 0x50, D_800989CC[0], {
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_classE0_free(rec);
        });
    }
    if (pool_mask & 0x200) {
        u8 *rec = D_800BBA90;
        s32 i;

        for (i = 0; i < 0xB; i++, rec += 0x38) {
            if (rec[0] & 3) {
                if (flags & 0x80) {
                    rec[0] = 0;
                } else {
                    if (flags & 1) {
                        rec[0] ^= 1;
                    }
                    if (flags & 4) {
                        rec[0] ^= 2;
                    }
                    if (flags & 2) {
                        rec[0] |= 1;
                    }
                    if (flags & 8) {
                        rec[0] |= 2;
                    }
                }
            }
        }
    }
}
#undef POOL_STEP
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", func_8002EE90);
#endif

/* Applies the hold flags to a live pool slot. Flags 0x01 and 0x04
 * toggle the two hold bits at +6. Flags 0x02 and 0x08 can set
 * the same bits after the toggles. */
void Pool_apply_hold_flags(u8 *slot, s32 flags) {
    if (flags & 1) {
        slot[6] ^= 1; /* PS1-layout: hold flags at +6. */
    }
    if (flags & 4) {
        slot[6] ^= 2; /* PS1-layout: hold flags at +6. */
    }
    if (flags & 2) {
        slot[6] |= 1; /* PS1-layout: hold flags at +6. */
    }
    if (flags & 8) {
        slot[6] |= 2; /* PS1-layout: hold flags at +6. */
    }
}

void Pool_shift_dual_positions(u8 *slot, s16 *offset);
void Pool_shift_selected_position(u8 *slot, s16 *offset);
void Pool_shift_short_position(u8 *slot, s16 *offset);
void func_800319F4(u8 *rec);

/* Frees or shifts the live slots of the pools set in `pools` (0x2 D_8009F108, 0x4 D_800C3580, 0x8 D_800BFB20, 0x10 D_8009CF88, 0x20 / 0x40
 * the 64 records of D_800A3B40 with byte +2 >= 0x80 / below it, 0x80 D_800A2D08, 0x100 D_800BF118): a slot with mask 0x20 of byte +6 goes to
 * the pool's shift handler with `offset` (skipped when NULL), any other to the pool's free function. Game_play_state calls it with the camera
 * move or NULL. MATCHING (m7-regperm1): one record pointer per pool, the bank word read as `D_80098838[i]` on each outer pass. */
void Pool_free_or_shift(s32 pools, s16 *offset) {
    s32 i;
    s32 j;
    u8 *rec02;
    u8 *rec04;
    u8 *rec08;
    u8 *rec10;
    u8 *rec64;
    u8 *rec80;
    u8 *rec100;
    u32 bits;

    if (pools & 2) {
        rec02 = D_8009F108;
        bits = D_800987E8[0];
        for (i = 0; i < 0x10; i++, rec02 += 0x3C0) { /* PS1-layout */
            if ((s32)(bits << i) < 0) {
                if (rec02[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec02, offset);
                    }
                } else {
                    func_80031824(rec02);
                }
            }
        }
    }
    if (pools & 4) {
        rec04 = D_800C3580;
        bits = D_80098B20[0];
        for (i = 0; i < 4; i++, rec04 += 0x5A4) {
            if ((s32)(bits << i) < 0) {
                if (rec04[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec04, offset);
                    }
                } else {
                    Pool_defer_class40_free(rec04);
                }
            }
        }
    }
    if (pools & 8) {
        rec08 = D_800BFB20;
        bits = D_800989F0[0];
        for (i = 0; i < 0x10; i++, rec08 += 0x10C) {
            if ((s32)(bits << i) < 0) {
                if (rec08[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec08, offset);
                    }
                } else {
                    Pool_defer_child_effect_free(rec08);
                }
            }
        }
    }
    if (pools & 0x10) {
        rec10 = D_8009CF88;
        bits = D_800987CC[0];
        for (i = 0; i < 0x20; i++, rec10 += 0x10C) {
            if ((s32)(bits << i) < 0) {
                if (rec10[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec10, offset);
                    }
                } else {
                    func_800318D8(rec10);
                }
            }
        }
    }
    if (pools & 0x20) {
        rec64 = D_800A3B40;
        for (i = 0; i < 2; i++) {
            bits = D_80098838[i];
            for (j = 0; j < 0x20; j++, rec64 += 0x48) {
                if ((s32)(bits << j) < 0 && rec64[2] >= 0x80) {
                    if (rec64[6] & 0x20) {
                        if (offset != NULL) {
                            Pool_shift_selected_position(rec64, offset);
                        }
                    } else {
                        func_80031988(rec64);
                    }
                }
            }
        }
    }
    if (pools & 0x40) {
        rec64 = D_800A3B40;
        for (i = 0; i < 2; i++) {
            bits = D_80098838[i];
            for (j = 0; j < 0x20; j++, rec64 += 0x48) {
                if ((s32)(bits << j) < 0 && rec64[2] < 0x80) {
                    if (rec64[6] & 0x20) {
                        if (offset != NULL) {
                            Pool_shift_selected_position(rec64, offset);
                        }
                    } else {
                        func_80031988(rec64);
                    }
                }
            }
        }
    }
    if (pools & 0x80) {
        rec80 = D_800A2D08;
        bits = D_800987EC[0];
        for (i = 0; i < 0x10; i++, rec80 += 0x24) {
            if ((s32)(bits << i) < 0) {
                if (rec80[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_short_position(rec80, offset);
                    }
                } else {
                    func_800319F4(rec80);
                }
            }
        }
    }
    if (pools & 0x100) {
        rec100 = D_800BF118;
        bits = D_800989CC[0];
        for (i = 0; i < 0x20; i++, rec100 += 0x50) {
            if ((s32)(bits << i) < 0) {
                if (rec100[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_selected_position(rec100, offset);
                    }
                } else {
                    Pool_defer_classE0_free(rec100);
                }
            }
        }
    }
}


/* Moves both X/Z positions of a retained slot in the pools selected by masks
 * 0x02 through 0x10. Applies the same offset to the short coordinates and
 * to their 16.16 counterparts. */
void Pool_shift_dual_positions(u8 *slot, s16 *offset) {
    *(u16 *)(slot + 0x14) += offset[0]; /* PS1-layout */
    *(u16 *)(slot + 0x18) += offset[2]; /* PS1-layout */
    *(s32 *)(slot + 0x1C) += (u32)(s32)offset[0] << 16; /* PS1-layout */
    *(s32 *)(slot + 0x24) += (u32)(s32)offset[2] << 16; /* PS1-layout */
    *(u16 *)(slot + 0x2C) += offset[0]; /* PS1-layout */
    *(u16 *)(slot + 0x30) += offset[2]; /* PS1-layout */
    *(s32 *)(slot + 0x34) += (u32)(s32)offset[0] << 16; /* PS1-layout */
    *(s32 *)(slot + 0x3C) += (u32)(s32)offset[2] << 16; /* PS1-layout */
}

/* Moves a retained slot's selected short X/Z position. Flag mask 0x04 in
 * its first byte selects +0x38/+0x3C instead of +0x1C/+0x20. */
void Pool_shift_selected_position(u8 *slot, s16 *offset) {
    if (slot[0] & 4) { /* PS1-layout: the pool record's flag byte (+0) and the halfword pairs at +0x1C and +0x38 */
        *(u16 *)(slot + 0x38) += offset[0]; /* PS1-layout */
        *(u16 *)(slot + 0x3C) += offset[2]; /* PS1-layout */
    } else {
        *(u16 *)(slot + 0x1C) += offset[0]; /* PS1-layout */
        *(u16 *)(slot + 0x20) += offset[2]; /* PS1-layout */
    }
}

/* Moves the X/Z position at +0x14/+0x18 of a retained 0x24-byte slot
 * from the pool selected by mask 0x80. */
void Pool_shift_short_position(u8 *slot, s16 *offset) {
    *(u16 *)(slot + 0x14) += offset[0]; /* PS1-layout */
    *(u16 *)(slot + 0x18) += offset[2]; /* PS1-layout */
}

s32 Table_lookup_entry(u8 *rec, u32 table, u8 *key);

/* One-call wrapper: calls Table_lookup_entry(rec, ENTRY_TABLE_STAGE, key). */
void func_8002F9C4(u8 *rec, u8 *key) {
    Table_lookup_entry(rec, ENTRY_TABLE_STAGE, key);
}

/* The entry lookup Table_lookup_entry over the table at ENTRY_TABLE_ALT (the wrapper st05's St05_init_landing_actor uses for a stage object whose byte +3 is 1). */
void Table_lookup_entry_alt(u8 *rec, u8 *key) {
    Table_lookup_entry(rec, ENTRY_TABLE_ALT, key);
}

/* The entry lookup Table_lookup_entry over the table at ENTRY_TABLE_SUPPORT (the wrapper the SUPPORT screen's weapon list uses, one call for each of its forty records). */
void Table_lookup_entry_support(void *rec, void *key) {
    Table_lookup_entry(rec, ENTRY_TABLE_SUPPORT, key);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: native test src/pc/functest/Table_lookup_entry.c. This C matches, but two of its forms wait for a ruling: `table += 4;` advanced before the call and used after it, and the store through MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP). */
void Memory_copy_words(s32 *src, s32 *dst, s32 count);

typedef struct {
    u8 cls;
    u8 b1;
    u8 b2;
    u8 pad3;
    u32 p4; /* PS1 addresses */
    u32 p8;
    u32 pC;
} EntryRec;
PS1_LAYOUT(EntryRec, 16);

/* Looks the record rec up in the table at the PS1 address `table` (a count word, then 16-byte entries): the entry whose class byte is
 * the class Pool_class_of_id gives for rec's byte +1 (0x60 becomes 0x10 when rec's byte +2 is 0x80 or more), whose byte +1 is rec's byte +2 and,
 * when key is not null, whose byte +2 is *key. A hit copies from the entry into rec: classes 0x20 and 0x40 copy 0x18 words from the entry's
 * +4 (+0x10) to rec +0xF8 and set rec +0x88 (the entry's +4), +0x90 (its +0xC), +0x9C (the word the entry's +8 points to) and +0xA0 (that
 * address + 4); 0x10 and 0x60 set +0x88; 0x80 and 0xE0 set +0x14; any other class only counts as found. Returns 1 for a hit; no hit
 * stores 0 to the trap address (the PS1 faults there) and returns 0. */
s32 Table_lookup_entry(u8 *rec, u32 table, u8 *key) {
    s32 n = *PS1_P(u32, table);
    EntryRec *e;
    s32 cls;
    s32 i;

    table += 4;
    /* PS1-layout: rec's bytes +1 (kind) and +2 (sub-key), its words +0x14, +0x88, +0x90, +0x9C, +0xA0 and the 0x18 words at +0xF8 */
    cls = Pool_class_of_id(rec[1]);
    if (cls == 0x60 && rec[2] >= 0x80) {
        cls = 0x10;
    }
    for (e = PS1_P(EntryRec, table), i = 0; i < n; i++, e++) {
        if (cls != e->cls || rec[2] != e->b1 || (key != 0 && *key != e->b2)) {
            continue;
        }
        switch (cls) {
        case 0x20:
        case 0x40:
            /* e->p4 and e->p8 are reread: cached in locals they miss (42 and 14 lines, 444 -> 424 / 432 B; formlint) */
            Memory_copy_words(PS1_P(s32, e->p4 + 0x10), (s32 *)(rec + 0xF8), 0x18); /* PS1-layout */
            *(u32 *)(rec + 0x9C) = *PS1_P(u32, e->p8); /* PS1-layout */
            *(u32 *)(rec + 0xA0) = e->p8 + 4;
            *(u32 *)(rec + 0x88) = e->p4;
            *(u32 *)(rec + 0x90) = e->pC;
            break;
        case 0x10:
        case 0x60:
            *(u32 *)(rec + 0x88) = e->p4;
            break;
        case 0x80:
        case 0xE0:
            *(u32 *)(rec + 0x14) = e->p4;
            break;
        }
        return 1;
    }
    *(s32 *)MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP) = 0;
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002D004", Table_lookup_entry);
#endif

void Contact_clear_carry_links(s32 arg0);
void func_80031824(u8 *rec);
void Pool_defer_child_effect_free(u8 *rec);

/* Frees the live records of the actor pools whose pointer word (+0x88 in the four big pools, +0x14 in the two small ones) does not lie in the entry area
 * (above ENTRY_AREA_BELOW): the pools D_8009F108, D_800C3580, D_800BFB20, D_8009CF88 and D_800BF118 first call Contact_clear_carry_links with the record's address, then
 * every one calls its pool's release function; the 64 records of D_800A3B40 (two banks of 32, the bank's in-use word D_80098838[bank]) are only released.
 * Each in-use word is read once, before its loop. Equivalence test (kept from the FUNCTIONAL stage): src/pc/functest/Pool_free_below_entry_area.c. */
void Pool_free_below_entry_area(u8 *unused) { /* the asm takes no argument; st05 passes the player's record, which is ignored */
    u8 *rec;
    u8 *bank_rec; /* the 64-record pool's own pointer (sharing `rec` gives it another register: 49 differing lines) */
    u32 bits;
    s32 i;
    s32 j;

    rec = D_8009F108;
    bits = D_800987E8[0];
    for (i = 0; i < 0x10; i++, rec += 0x3C0) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            func_80031824(rec);
        }
    }
    rec = D_800C3580;
    bits = D_80098B20[0];
    for (i = 0; i < 4; i++, rec += 0x5A4) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_class40_free(rec);
        }
    }
    rec = D_800BFB20;
    bits = D_800989F0[0];
    for (i = 0; i < 0x10; i++, rec += 0x10C) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_child_effect_free(rec);
        }
    }
    rec = D_8009CF88;
    bits = D_800987CC[0];
    for (i = 0; i < 0x20; i++, rec += 0x10C) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            func_800318D8(rec);
        }
    }
    bank_rec = D_800A3B40;
    for (i = 0; i < 2; i++) {
        bits = D_80098838[i];
        for (j = 0; j < 0x20; j++, bank_rec += 0x48) {
            if ((s32)(bits << j) < 0 && *(u32 *)(bank_rec + 0x14) <= ENTRY_AREA_BELOW) { /* PS1-layout */
                func_80031988(bank_rec);
            }
        }
    }
    rec = D_800BF118;
    bits = D_800989CC[0];
    for (i = 0; i < 0x20; i++, rec += 0x50) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x14) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_classE0_free(rec);
        }
    }
}

/* The pool class of an object id (a record's byte +1): id & 0x10 below 0x20, else id & 0xE0 with 0xA0
 * folded into 0x80. func_80036294 switches on exactly these classes (0, 0x10, 0x20, 0x40, 0x60, 0x80,
 * 0xC0, 0xE0) to pick the pool and its stride; the contact, shadow and stage callers test them too. */
s32 Pool_class_of_id(u32 id) {
    s32 pool_class;

    if (id < 0x20) {
        pool_class = id & 0x10;
    } else {
        pool_class = id & 0xE0;
        if (pool_class == 0xA0) {
            pool_class = 0x80;
        }
    }
    return pool_class;
}

s32 *Offset_rotate_y(s32 *out, s32 yaw, s16 forward, s16 up, s16 side);

/* Moves the actor record by a rotated offset: Offset_rotate_y turns (forward, up, side) by the angle at +0x56 into a 4-word vector (the fourth
 * word is a pad it still writes); the first three are added to the fixed-point position at +0x1C; func_80030150 then refreshes the
 * 16-bit position at +0x14 from it. */
void func_8002FEA4(u8 *actor, s32 forward, s32 up, s32 side) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words */

    Offset_rotate_y(offset, *(s16 *)(actor + 0x56),  forward,  up,  side); /* PS1-layout */
    /* PS1-layout: fixed-point position words at +0x1C, +0x20 and +0x24. */
    *(s32 *)(actor + 0x1C) += offset[0];
    *(s32 *)(actor + 0x20) += offset[1];
    *(s32 *)(actor + 0x24) += offset[2];
    func_80030150(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
}

/* Scripted moves in st03 and st05 pass 0x50 or 0x200 along the player's heading.
 * Add the rotated offset to savedFix (+0x428) and derive savedPos (+0x438)
 * from the result. Player_step_input copies both back into the live pose
 * on scripted or cleared input when bit 0x10 of fBD requests the restore. */
void Player_move_saved_position(PL_WORK *player, s32 forward, s32 up, s32 side) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words */

    Offset_rotate_y(offset, player->rot.y,  forward,  up,  side);
    player->savedFix.x += offset[0];
    player->savedFix.y += offset[1];
    player->savedFix.z += offset[2];
    func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
}

/* Rotate a local offset by heading and add it to the fixed-point
 * position. Refresh the 16-bit position from the updated coordinates. */
void Position_add_rotated_offset(s16 *pos, s32 *fixed_pos, s32 heading, s32 forward, s32 up, s32 side) {
    s32 offset[4]; /* A VECTOR: Offset_rotate_y writes all four words */

    Offset_rotate_y(offset, heading, (s16)forward, (s16)up, (s16)side);
    fixed_pos[0] += offset[0];
    fixed_pos[1] += offset[1];
    fixed_pos[2] += offset[2];
    func_80030150(fixed_pos, pos);
}

/* MATCHING (m7-swfix20) */
/* Turns a local offset by a heading about the Y axis and stores the result as a VECTOR (four words, the pad word included); returns `out`.
 * The offset is `side` (x), `up` (y) and `forward` (z, negated: forward is -z), each a halfword taken as 20.12 fixed point (shifted down
 * to 16.4 on the way in); `yaw` is the heading in 4096ths of a turn. A negative `forward` flips `forward` and `side` and adds half a turn
 * (0x800) to the heading first. The actor and player movement steps (func_8002FEA4 and the overlays) call it and add the result to a
 * fixed-point position. */
s32 *Offset_rotate_y(s32 *out, s32 yaw, s16 forward, s16 up, s16 side) {
    VECTOR local, rotated;
    MATRIX turn;

    if (forward < 0) {
        forward = -forward;
        side = -side;
        yaw += 0x800;
    }
    /* PS1-layout: the identity, a word at a time */
    ((s32 *)&turn)[0] = 0x1000;
    ((s32 *)&turn)[1] = 0;
    ((s32 *)&turn)[2] = 0x1000;
    ((s32 *)&turn)[3] = 0;
    ((s32 *)&turn)[4] = 0x1000;
    ((s32 *)&turn)[5] = 0;
    ((s32 *)&turn)[6] = 0;
    ((s32 *)&turn)[7] = 0;
    RotMatrixY(yaw, &turn);
    local.vx = (s32)((u32)(s32)side << 16) >> 4;
    local.vy = (s32)((u32)(s32)up << 16) >> 4;
    local.vz = -((s32)((u32)(s32)forward << 16) >> 4);
    ApplyMatrixLV(&turn, &local, &rotated);
    *(VECTOR *)out = rotated;
    return out;
}

/* For each of the three words of fix, stores into the matching halfword of pos the word >> 16
 * (arithmetic) plus 1 if the word has mask 0x8000 set (a rounded high halfword). */
void func_80030150(s32 *fix, s16 *pos) {
    s32 v;

    v = fix[0];
    pos[0] = (v >> 16) + ((v >> 15) & 1);
    v = fix[1];
    pos[1] = (v >> 16) + ((v >> 15) & 1);
    v = fix[2];
    pos[2] = (v >> 16) + ((v >> 15) & 1);
}

/* Rotates a world point about a pivot using the matrix's rotation.
 * ApplyMatrixLV takes the 32-bit displacement from the pivot. Adding
 * the pivot back places the rotated point in world coordinates. */
void Math_rotate_point_about_pivot(MATRIX *rotation, VECTOR *point, VECTOR *pivot) {
    VECTOR relative;
    VECTOR rotated;

    relative.vx = point->vx - pivot->vx;
    relative.vy = point->vy - pivot->vy;
    relative.vz = point->vz - pivot->vz;
    ApplyMatrixLV(rotation, &relative, &rotated);
    point->vx = pivot->vx + rotated.vx;
    point->vy = pivot->vy + rotated.vy;
    point->vz = pivot->vz + rotated.vz;
}

/* The distance between the positions of two actor records: SquareRoot0 of the sum of the squared per-axis differences (kept as halfwords on the stack, as the asm does). */
s32 Actor_position_distance(Pos14 *a, Pos14 *b) {
    SVECTOR d;
    s32 dx, dy, dz;

    dx = d.vx = b->x - a->x;
    dy = d.vy = b->y - a->y;
    dz = d.vz = b->z - a->z;
    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

/* The distance in 3D between the points a and b (three halfwords each): SquareRoot0 of the sum of the squares of the differences. */
s32 func_800302E4(u8 *a, u8 *b) {
    SVECTOR d;

    d.vx = ((s16 *)b)[0] - ((s16 *)a)[0]; /* PS1-layout: the callers pass byte pointers into records and tables */
    d.vy = ((s16 *)b)[1] - ((s16 *)a)[1];
    d.vz = ((s16 *)b)[2] - ((s16 *)a)[2];
    return SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
}

/* The distance in the horizontal plane (x and z, halfwords) between the points a and b: SquareRoot0 of the sum of the squares. */
s32 Math_horizontal_distance(s16 *a, s16 *b) {
    VECTOR d;
    s32 dx, dz;

    d.vx = b[0] - a[0];
    d.vz = b[2] - a[2];
    dx = d.vx;
    dz = d.vz;
    return SquareRoot0(dx * dx + dz * dz);
}

/* The squared distance in the horizontal plane (x and z) between the positions a and b: Math_horizontal_distance without the square root. */
s32 Math_horizontal_distance_squared(StgPos *a, StgPos *b) {
    VECTOR d;
    s32 dx, dz;

    d.vx = b->x - a->x;
    d.vz = b->z - a->z;
    dx = d.vx;
    dz = d.vz;
    return dx * dx + dz * dz;
}

void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
s32 RotTrans(SVECTOR *v0, VECTOR *v1, s32 *flag);

/* Rotate the target's offset into the stage object's local axes using its heading.
 * Store the rotated offset and return its component signs and relative magnitude tests.
 * Each halfword in scales controls one magnitude test, as in Actor_probe_player_direction. */
s32 Actor_probe_target_direction(u8 *object, u8 *target, s16 *scales, s32 *offset) {
    MATRIX rotation;
    SVECTOR delta;
    s32 flag;
    s32 direction_flags;
    s32 x;
    s32 dy;

    ((s32 *)&rotation)[1] = 0;
    ((s32 *)&rotation)[2] = 0x1000;
    ((s32 *)&rotation)[3] = 0;
    ((s32 *)&rotation)[4] = 0x1000;
    ((s32 *)&rotation)[5] = 0;
    ((s32 *)&rotation)[6] = 0;
    ((s32 *)&rotation)[7] = 0;
    delta.vx = *(u16 *)(target + 0xC4) - *(u16 *)(object + 0xC4); /* PS1-layout */
    dy = *(u16 *)(target + 0xC6) - *(u16 *)(object + 0xC6); /* PS1-layout */
    delta.vy = dy;
    delta.vz = *(u16 *)(target + 0xC8) - *(u16 *)(object + 0xC8); /* PS1-layout */
    ((s32 *)&rotation)[0] = 0x1000;
    RotMatrixY(0x800 - *(s16 *)(object + 0x56), &rotation); /* PS1-layout */
    SetRotMatrix(&rotation);
    SetTransMatrix(&rotation);
    RotTrans(&delta, (VECTOR *)offset, &flag);
    x = offset[0];
    direction_flags = (u32)x >> 31;
    if (offset[1] < 0) {
        direction_flags |= 4;
    }
    if (offset[2] < 0) {
        direction_flags |= 0x10;
    } else {
        s32 shift = 9 - scales[0];

        if (x >= 0 ? (s32)((u32)x << shift) < offset[2] : (s32)((u32)(-x) << shift) < offset[2]) {
            direction_flags |= 2;
        }
    }
    {
        s32 magnitude, shift = 9 - scales[1];

        if (offset[1] >= 0) {
            magnitude = (u32)offset[1] << shift;
        } else {
            magnitude = (u32)(-offset[1]) << shift;
        }
        if (offset[2] >= 0 ? magnitude < offset[2] : magnitude < -offset[2]) {
            direction_flags |= 8;
        }
    }
    {
        s32 magnitude, shift = 9 - scales[2];

        if (offset[2] >= 0) {
            magnitude = (u32)offset[2] << shift;
        } else {
            magnitude = (u32)(-offset[2]) << shift;
        }
        if (offset[0] >= 0 ? magnitude < offset[0] : magnitude < -offset[0]) {
            direction_flags |= 0x20;
        }
    }
    return direction_flags;
}

/* Probes from the actor toward the player using the actor's yaw
 * halfword at +0x56. The caller supplies the axis scales and receives
 * the rotated offset and the probe flags from Actor_probe_player_direction. */
s32 Actor_probe_player_from_heading(u8 *actor, u8 *player, SVECTOR *scales, VECTOR *offset) {
    return Actor_probe_player_direction(actor, player, scales, offset, *(s16 *)(actor + 0x56)); /* PS1-layout */
}

/* Writes the player offset in the actor's view at 0x800 - yaw.
 * Bits 0, 2 and 4 report negative X, Y and Z. Bits 1, 3 and 5 compare
 * the magnitude of each axis, scaled by 9 minus its scale halfword,
 * against forward Z, absolute Z and absolute X, respectively.
 * The K&R definition narrows the word yaw argument in the callee. */
s32 Actor_probe_player_direction(actor, player, scales, offset, yaw)
u8 *actor;
u8 *player;
SVECTOR *scales;
VECTOR *offset;
s16 yaw;
{
    MATRIX view;
    SVECTOR relative;
    s32 transform_flags;
    s32 direction_flags;
    s32 x;
    s32 delta_y;

    ((s32 *)&view)[1] = 0;
    ((s32 *)&view)[2] = 0x1000;
    ((s32 *)&view)[3] = 0;
    ((s32 *)&view)[4] = 0x1000;
    ((s32 *)&view)[5] = 0;
    ((s32 *)&view)[6] = 0;
    ((s32 *)&view)[7] = 0;
    relative.vx = *(u16 *)(player + 0x14) - *(u16 *)(actor + 0x14);
    delta_y = *(u16 *)(player + 0x16) - *(u16 *)(actor + 0x16);
    ((s32 *)&view)[0] = 0x1000;
    relative.vy = delta_y;
    relative.vz = *(u16 *)(player + 0x18) - *(u16 *)(actor + 0x18);
    RotMatrixY(0x800 - yaw, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    RotTrans(&relative, offset, &transform_flags);
    x = offset->vx;
    direction_flags = (u32)x >> 31;
    if (offset->vy < 0) {
        direction_flags |= 4;
    }
    if (offset->vz < 0) {
        direction_flags |= 0x10;
    } else {
        s32 shift = 9 - scales->vx;

        if (x >= 0 ? (x << shift) < offset->vz : (-x << shift) < offset->vz) {
            direction_flags |= 2;
        }
    }
    {
        s32 scaled_magnitude, shift = 9 - scales->vy;

        if (offset->vy >= 0) {
            scaled_magnitude = offset->vy << shift;
        } else {
            scaled_magnitude = -offset->vy << shift;
        }
        if (offset->vz >= 0 ? scaled_magnitude < offset->vz : scaled_magnitude < -offset->vz) {
            direction_flags |= 8;
        }
    }
    {
        s32 scaled_magnitude, shift = 9 - scales->vz;

        if (offset->vz >= 0) {
            scaled_magnitude = offset->vz << shift;
        } else {
            scaled_magnitude = -offset->vz << shift;
        }
        if (offset->vx >= 0 ? scaled_magnitude < offset->vx : scaled_magnitude < -offset->vx) {
            direction_flags |= 0x20;
        }
    }
    return direction_flags;
}

/* Rotates the displacement from origin to point into the supplied view.
 * Mask 0x10 marks a point behind the origin. For a point ahead, 0x02
 * marks the horizontal window used to admit the chase. The X halfword
 * of limits controls the X scaling before comparison with local Z. */
s32 Math_test_horizontal_view(SVECTOR *a, SVECTOR *b, SVECTOR *c, s16 angle) {
    MATRIX m;
    SVECTOR d;
    VECTOR o;
    s32 flag;
    s32 r;
    s32 x;
    s32 sh;
    s32 depth;

    ((s32 *)&m)[1] = 0;
    ((s32 *)&m)[2] = 0x1000;
    ((s32 *)&m)[3] = 0;
    ((s32 *)&m)[4] = 0x1000;
    ((s32 *)&m)[5] = 0;
    ((s32 *)&m)[6] = 0;
    ((s32 *)&m)[7] = 0;
    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    ((s32 *)&m)[0] = 0x1000;
    RotMatrixY(0x800 - angle, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&d, &o, &flag);
    r = 0;
    depth = o.vz;
    if (depth < 0) {
        r = 0x10;
    } else {
        sh = 9 - c->vx;
        x = o.vx;
        if (x >= 0 ? (s32)((u32)x << sh) < depth : (s32)((u32)(-x) << sh) < depth) {
            r |= 2;
        }
    }
    return r;
}

void Math_aim_at_target_with_lead(u8 *obj, PL_WORK *tgt, s32 speed, s32 cap, s32 lead);

/* Aims the record `obj` at the record `tgt` (the player's PL_WORK or a stage record; its halfword position copy at +0xC4): Math_aim_at_target_with_lead with the lead 0x100.
 * speed and cap are narrowed to halfwords here (the callers pass full words: the narrowing sits in the original's prologue). */
void Math_aim_at_target(u8 *obj, u8 *tgt, s32 speed_, s32 cap_) {
    /* Keep both halfword copies: widening speed or cap alone changes 4 linked lines and 52 B to 44 B each. */
    s16 speed = speed_;
    s16 cap = cap_;
    Math_aim_at_target_with_lead(obj, (PL_WORK *)tgt, speed, cap, 0x100);
}

void Math_compute_launch_velocity(s16 *origin, s16 *target_pos, s16 *velocity_out, s16 *steps_out, s32 speed, s32 cap, s32 lead);

/* Aim from the record position at +0x14 to the target position copy at +0xC4.
 * Store velocity at record +0x44 and step count at target +0xCA. Clear the
 * record's +0x4C and +0x50 halfwords and copy lead to +0x4E. */
void Math_aim_at_target_with_lead(u8 *obj, PL_WORK *tgt, s32 speed_, s32 cap_, s32 lead_) {
    s16 speed = speed_;
    /* Keep the halfword copies of the word arguments. Widening speed, cap
     * or lead alone changes 5, 3 or 7 linked lines and 120 B to 112 B each. */
    s16 cap = cap_;
    s16 lead = lead_;
    Math_compute_launch_velocity((s16 *)(obj + 0x14) /* PS1-layout */, (s16 *)((u8 *)tgt + 0xC4) /* PS1-layout */, (s16 *)(obj + 0x44) /* PS1-layout */, (s16 *)((u8 *)tgt + 0xCA) /* PS1-layout */, speed, cap, lead);
    *(s16 *)(obj + 0x50) = 0; /* PS1-layout */
    *(s16 *)(obj + 0x4C) = 0; /* PS1-layout */
    *(s16 *)(obj + 0x4E) = lead; /* PS1-layout */
}

/* Computes 8.8 launch velocity and a step count between two halfword positions for Math_aim_at_target_with_lead.
 * cap limits the horizontal distance in the vertical calculation, and lead reduces vertical
 * velocity in proportion to flight time. A zero distance or speed clears both outputs. The
 * original narrows the three word arguments to halfwords in the prologue. */
void Math_compute_launch_velocity(s16 *origin, s16 *target_pos, s16 *velocity_out, s16 *steps_out, s32 speed_, s32 cap_, s32 lead_) {
    /* Widening speed, cap or lead changes 36, 25 or 25 linked lines,
     * and reduces the 728 B body to 720, 720 or 724 B respectively. */
    s16 speed = speed_;
    s16 cap = cap_;
    s16 lead = lead_;
    VECTOR delta;    /* target position minus origin */
    VECTOR velocity;    /* the velocity, 8.8 fixed point */
    s32 distance;    /* 3D distance */
    s32 horizontal_distance;    /* horizontal distance, limited to cap */

    delta.vx = target_pos[0] - origin[0];
    delta.vy = target_pos[1] - origin[1];
    delta.vz = target_pos[2] - origin[2];
    distance = SquareRoot0(delta.vx * delta.vx + delta.vy * delta.vy + delta.vz * delta.vz);
    horizontal_distance = SquareRoot0(delta.vx * delta.vx + delta.vz * delta.vz);
    if (cap != 0 && !(horizontal_distance < cap)) {
        horizontal_distance = cap;
    }
    if (distance != 0 && speed != 0) {
        velocity.vx = (s32)((u32)(speed * delta.vx) << 8) / distance;
        if (horizontal_distance != 0) {
            velocity.vy = (speed * (s32)((u32)delta.vy << 8)) / horizontal_distance - (lead * (horizontal_distance >> 1)) / speed;
        } else {
            velocity.vy = speed * (s32)((u32)delta.vy << 8);
        }
        velocity.vz = (s32)((u32)(speed * delta.vz) << 8) / distance;
        velocity_out[0] = velocity.vx;
        velocity_out[1] = velocity.vy;
        velocity_out[2] = velocity.vz;
        *steps_out = distance / speed;
    } else {
        velocity_out[0] = 0;
        velocity_out[1] = 0;
        velocity_out[2] = 0;
        *steps_out = 0;
    }
}

s16 Math_compute_target_launch_pitch(u8 *source, u8 *target, s16 speed, s16 cap, s16 gravity);
s16 Math_compute_launch_pitch(s16 *from, s16 *to, s16 c, s16 d, s16 e); /* pitch between position triples `from` and `to` (halfwords x, y, z); inputs are read only */

/* Use gravity 0x100 for the launch pitch between two records. */
s16 Math_compute_target_launch_pitch_default(u8 *source, u8 *target, s16 speed, s16 cap) {
    return Math_compute_target_launch_pitch(source, target, speed, cap, 0x100);
}

/* Solve the launch pitch using the source position and the target's
 * aim position. The signed halfword triples start at +0x14 and +0xC4. */
s16 Math_compute_target_launch_pitch(u8 *source, u8 *target, s16 speed, s16 cap, s16 gravity) {
    return Math_compute_launch_pitch((s16 *)(source + 0x14) /* PS1-layout */, (s16 *)(target + 0xC4) /* PS1-layout */, speed, cap, gravity);
}

/* Equivalence test: src/pc/functest/Math_compute_launch_pitch.c (kept). */
/* Computes launch pitch for Math_compute_target_launch_pitch and stage aiming.
 * Uses the capped horizontal separation and an 8.8 vertical delta in the angle
 * calculation. Zero speed returns 0. With zero horizontal separation the pitch
 * is a quarter turn, with its sign selected by the vertical comparison. */
/* FAKEMATCH(frame-pad, edited body): frame_gap[2] pads sp+0x1C..0x27, covered only by the sibling Actor_action_aim_target in another file, game_8003BE40.c (refused 2026-11-07) */
s16 Math_compute_launch_pitch(s16 *from, s16 *to, s16 speed, s16 cap, s16 gravity) {
    s32 work[3];
    s32 frame_gap[2]; /* never used (the marker above names the device) */
    s32 distance, result;
    work[0] = to[0] - from[0];
    work[1] = to[1] - from[1];
    work[2] = to[2] - from[2];
    distance = SquareRoot0((s32)((u32)work[0] * (u32)work[0] + (u32)work[2] * (u32)work[2]));
    if (cap != 0 && distance >= cap) distance = cap;
    if (speed != 0) {
        if (distance != 0) {
            /* Low-word products, as in the asm; callers avoid its divide trap. */
            work[1] = (s32)((u32)work[1] << 8);
            work[1] = (s32)((u32)((s32)((u32)speed * (u32)work[1]) / distance) -
                         (u32)((s32)((u32)gravity * (u32)(distance >> 1)) / speed));
            result = 0x400 - ratan2(speed * 256, work[1]);
        } else {
            result = to[1] > from[1] ? 0x400 : -0x400;
        }
    } else {
        result = 0;
    }
    return result;
}

/* Aim an effect record at a point. Store the scaled 8.8 velocity and the number of steps.
 * A zero distance clears both outputs. A nonzero distance requires a nonzero speed.
 * The three other movement halfwords are cleared in either case. */
void Effect_set_velocity_toward_point(u8 *effect, StgPos *target, s32 speed) {
    VECTOR delta;
    VECTOR velocity;
    s32 distance;

    delta.vx = target->x - *(s16 *)(effect + 0x14); /* PS1-layout */
    delta.vy = target->y - *(s16 *)(effect + 0x16); /* PS1-layout */
    delta.vz = target->z - *(s16 *)(effect + 0x18); /* PS1-layout */
    distance = SquareRoot0(delta.vx * delta.vx + delta.vy * delta.vy + delta.vz * delta.vz); /* Caching x/y/z alone changes 14/17/15 lines, 484 B to 488/492/492 B. */
    if (distance != 0) {
        velocity.vx = (s32)((u32)((s16)speed * delta.vx) << 8) / distance;
        velocity.vy = (s32)((u32)((s16)speed * delta.vy) << 8) / distance;
        velocity.vz = (s32)((u32)((s16)speed * delta.vz) << 8) / distance;
        *(s16 *)(effect + 0x44) = velocity.vx; /* PS1-layout */
        *(s16 *)(effect + 0x46) = velocity.vy; /* PS1-layout */
        *(s16 *)(effect + 0x48) = velocity.vz; /* PS1-layout */
        *(s16 *)(effect + 0x4A) = distance / (s16)speed; /* PS1-layout */
    } else {
        *(s16 *)(effect + 0x44) = 0; /* PS1-layout */
        *(s16 *)(effect + 0x46) = 0; /* PS1-layout */
        *(s16 *)(effect + 0x48) = 0; /* PS1-layout */
        *(s16 *)(effect + 0x4A) = 0; /* PS1-layout */
    }
    *(s16 *)(effect + 0x4C) = 0; /* PS1-layout */
    *(s16 *)(effect + 0x4E) = 0; /* PS1-layout */
    *(s16 *)(effect + 0x50) = 0; /* PS1-layout */
}

/* The bearing from the position `a` to `b`, each a VECTOR of 16.16 words (x +0, z +8), 0..0xFFF: Bearing_between_svec's twin on words (catan of dx / (dz >> 12), +0x800; the dz == 0 case
 * is 0xC00 for dx >= 0, else 0x400). */
s32 Bearing_between_vec(VECTOR *a, VECTOR *b) {
    s32 dz = (b->vz - a->vz) >> 12;
    s32 dx = b->vx - a->vx;
    s32 result;

    if (dz > 0) {
        result = catan(dx / dz) + 0x800;
    } else if (dz < 0) {
        result = (0x1000 - catan(-dx / dz)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}

/* From the differences of a and b (dz = (vz difference) << 4, dx = (vx difference) << 16): dz > 0
 * returns catan(dx / dz) + 0x800; dz < 0 returns (0x1000 - catan(-dx / dz)) & 0xFFF; dz == 0
 * returns 0xC00 if dx >= 0, else 0x400. */
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b) {
    s32 dz = (s32)((u32)(b->vz - a->vz) << 4);
    s32 dx = (s32)((u32)(b->vx - a->vx) << 16);
    s32 result;

    if (dz > 0) {
        result = catan(dx / dz) + 0x800;
    } else if (dz < 0) {
        result = (0x1000 - catan((s32)(0u - (u32)dx) / dz)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}

/* Returns the XZ bearing from origin to target plus half a turn.
 * The actor lock-on update masks the result to its 12-bit heading. */
s32 Math_bearing_between_positions(void *origin, void *target) {
    SVECTOR *from = origin;
    SVECTOR *to = target;

    return ratan2(to->vx - from->vx, to->vz - from->vz) + 0x800;
}

/* The elevation from `a` to `b`: (0x1000 - ratan2(horizontal distance, dy)) & 0xFFF, the distance SquareRoot0(dx * dx + dz * dz). */
s32 Math_pitch_between_positions(void *a, void *b) {
    SVECTOR *from = a;
    SVECTOR *to = b;
    s32 dist = SquareRoot0((to->vx - from->vx) * (to->vx - from->vx) + (to->vz - from->vz) * (to->vz - from->vz));

    return (0x1000 - ratan2(dist, to->vy - from->vy)) & 0xFFF;
}

/* The part of the record Model_init_joint_record fills (`dst`): a position (x, y, z halfwords at +0x14, copied at +0xAC and as 16.16 words at +0x1C), two 16-byte table rows, a word from the owner's
 * +0x88 record, a colour word and the owner pointer. */
typedef struct {
    u8 pad0[0xB];
    u8 f0B;
    u8 padC[8];
    s16 x, y, z; /* 0x14 */
    u8 pad1A[2];
    s32 sx, sy, sz; /* 0x1C */
    u8 pad28[0x88 - 0x28];
    u32 f88;
    Row16x4 a, b; /* 0x8C, 0x9C */
    s16 x2, y2, z2; /* 0xAC */
    u8 padB2[2];
    u32 fB4;
    u32 objB8; /* a PS1 address */
} Dst31324;
PS1_LAYOUT(Dst31324, 0xBC);
typedef struct { s16 x, y, z, pad; } Pos8;
typedef struct { Row16x4 a, b; } Row32;
/* The part of the owner record Model_init_joint_record reads: the byte at +0xF9 + 4 * i (set to -1 here), 8-byte positions from +0x180 and 32-byte rows from +0x240. */
typedef struct {
    u8 pad0[0x88];
    u32 p88; /* a PS1 address */
    u8 pad8C[0xF9 - 0x8C];
    s8 fl[0x180 - 0xF9];
    Pos8 pos[8]; /* 0x180 */
} Obj31324;
PS1_LAYOUT(Obj31324, 0x1C0);
/* Initializes a destination record from one joint of a model owner.
 * Copies the joint matrix and position, including a 16.16 position copy.
 * Points at model row joint + 1 and takes the owner's joint byte, leaving -1.
 * The consumer of the destination record is unknown. */
void Model_init_joint_record(Obj31324 *owner, Dst31324 *destination, s16 joint) {
    destination->a = ((Row32 *)((u8 *)owner + joint * 32 + 0x240))->a; /* PS1-layout: the rows start at +0x240; a local row pointer costs the order of the index add (1 line) */
    destination->b = ((Row32 *)((u8 *)owner + joint * 32 + 0x240))->b;
    destination->f88 = *(u32 *)(PS1_P(u8, owner->p88) + 0x70) + (joint + 1) * 20;
    destination->fB4 = 0x808080;
    destination->objB8 = PS1_A(owner);
    destination->x2 = destination->x = owner->pos[joint].x;
    destination->y2 = destination->y = owner->pos[joint].y;
    destination->z2 = destination->z = owner->pos[joint].z;
    destination->sx = (u32)(s32)destination->x << 16;
    destination->sy = (u32)(s32)destination->y << 16;
    destination->sz = (u32)(s32)destination->z << 16;
    owner = (Obj31324 *)((u8 *)owner + joint * 4);
    destination->f0B = owner->fl[0];
    owner->fl[0] = -1;
}
