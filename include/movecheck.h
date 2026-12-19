#ifndef MOVECHECK_H
#define MOVECHECK_H

#include "common.h"

/* The collision probe of the actors' moves (src/main/game_800485E4.c): the point pos (three halfwords) moved to pos2, against the cells under it; vec is the three-word
 * vector the cell list is taken for, arg3 the class mask. Returns 0 when clear, else the blocking tile's low 16 bits with the part's flags above. The callers hold the
 * vectors as SVECTORs or byte arrays and cast at the call. */
s32 Map_probe_move_blocked(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);

/* The probe for an actor record (src/main/game_800485E4.c): its position (+0x14) moved to the saved one (+0x2C), the vector the pointer at +0x78 names and the class byte +1. The
 * overlays call it with the actor they hold, which the original passes in a0. */
s32 Contact_probe_actor(u8 *rec);

/* Main's hit-word reader (src/main/game_80037534.c, asm): the low 16 bits of the word Map_probe_move_blocked returned index the 12-byte tile rows, the 0xF0000 bits select the part;
 * it returns -1, 0 or the row's value & 0xFFF. The overlays' stage-object wrappers call it with the record in a0 (PS1_A) and drop the result. */
s32 Stage_idx_hit_mask_hp(s32 hit);

#endif
