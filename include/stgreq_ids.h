#ifndef STGREQ_IDS_H
#define STGREQ_IDS_H

#include "common.h"

/* The two request bytes of the record at D_800C3558 (Stg_req b16 / b17 in game_800485E4.c): the stage index (the music area) and the entry point, declared once for
 * every main unit and, as the overlays move onto this header, for them: signed bytes, as all 30-odd overlay units already declare them (the entry point is -1-able, and
 * the stage index is below 0x80, so a signed read of either is right); the reads that need the unsigned byte (a table index, `lbu`) are written as a `(u8 *)` view at
 * their site. Unsized arrays (outside the gp window, `[]` keeps absolute addressing at -G32; the -G0 overlays address a scalar the same way). */
extern s8 D_800C356E[]; /* the stage index of the request */
extern s8 D_800C356F[]; /* its entry index */

#endif
