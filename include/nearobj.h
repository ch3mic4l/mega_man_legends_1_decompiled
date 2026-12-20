#ifndef NEAROBJ_H
#define NEAROBJ_H

#include "common.h"
#include "ps1ptr.h"

/* A record of the near-object table (PS1-layout, 12 bytes): the position, the flags (class in bits 13..15; bits 10..9 join it with the next
 * record) and the link word (object id in the top byte, the object's address, KUSEG-masked, in the low 23 bits). */
typedef struct {
    s16 x, y, z;
    u16 flags;
    u32 link;
} NearRec;
PS1_LAYOUT(NearRec, 12);
extern NearRec Nearobj_table[]; /* the table Nearobj_collide_pairs pairs up (Nearobj_pair_records is its first flags halfword) */
extern u32 Nearobj_entry_value[];     /* per record: the word the caller passes as its seventh argument */
extern u32 Nearobj_slot_records[];     /* 24 stored addresses of objects (C1) */
extern s32 Nearobj_list_count, Nearobj_selected_id, Nearobj_switch_cooldown; /* three words that Nearobj_state_clear clears with the near-object state */
extern u8 Nearobj_list_id0[], Nearobj_list_id1[], Nearobj_list_id2[], Nearobj_list_id3[]; /* the first bytes of four 0x14-byte entries */

/* The object of a near-object id (src/main/game_800358F0.c; a host pointer on the PC), 0 for none. The parameter is an s32 for the callers' sake: the stage
 * handlers pass a signed byte id as loaded (a u8 or s8 parameter would narrow it again with an andi/sll-sra at the call); the definition narrows it to u8 itself. */
u8 *Nearobj_lookup_id(s32 id);

/* An unaligned-capable 8-byte copy unit (the source and the object records are copied 8 bytes at a time with lwl/lwr and swl/swr). */
typedef struct {
    u8 b[8];
} NearSrc8;

/* The near-object table's appenders (src/main/nearobj_table.c, MATCHING at -G0; the callers are main and the overlays): one declaration, included by the definitions
 * and every caller. The types are the asm's call sites'. Nearobj_append_single appends one record (`a` the 8-byte source, `f` the object's record); Nearobj_append_pair the
 * two-record variant (the 11-argument call). */
s32 Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
s32 Nearobj_append_pair(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

#endif
