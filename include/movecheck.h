#ifndef MOVECHECK_H
#define MOVECHECK_H

#include "common.h"

/* The collision probe of the actors' moves (src/main/game_800485E4.c): the point pos (three halfwords) moved to pos2, against the cells under it; vec is the three-word
 * vector the cell list is taken for, arg3 the class mask. Returns 0 when clear, else the blocking tile's low 16 bits with the part's flags above. The callers hold the
 * vectors as SVECTORs or byte arrays and cast at the call. */
s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);

/* The probe for an actor record (src/main/game_800485E4.c): its position (+0x14) moved to the saved one (+0x2C), the vector the pointer at +0x78 names and the class byte +1. The
 * overlays declare it `void` (no argument), the original takes the record in a0. */
s32 func_80049C24(u8 *rec);

#endif
