#ifndef STGREQ_IDS_H
#define STGREQ_IDS_H

#include "common.h"

/* The two request bytes of the record at D_800C3558 (Stg_req b16 / b17 in game_800485E4.c): the stage index (the music area) and the entry point, declared once for
 * every main unit as objects of their own: unsigned bytes (the stage index indexes tables and the entry point is a table index; one signed read of the entry point is
 * written as an (s8) view at its site), unsized arrays (outside the gp window, `[]` keeps absolute addressing at -G32). */
extern u8 D_800C356E[]; /* the stage index of the request */
extern u8 D_800C356F[]; /* its entry index */

#endif
