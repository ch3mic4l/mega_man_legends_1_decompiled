#ifndef MOVECHECK_H
#define MOVECHECK_H

#include "common.h"

/* The collision probe of the actors' moves (src/main/game_800485E4.c): the point pos (three halfwords) moved to pos2, against the cells under it; vec is the three-word
 * vector the cell list is taken for, arg3 the class mask. Returns 0 when clear, else the blocking tile's low 16 bits with the part's flags above. The callers hold the
 * vectors as SVECTORs or byte arrays and cast at the call. */
s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);

#endif
